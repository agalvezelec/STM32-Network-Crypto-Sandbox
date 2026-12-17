#include "netconn_bio.h"
#include "mbedtls/ssl.h"

#include "lwip/priv/api_msg.h"

#include "ModbusConfig.h"

/*
 * Debug traces, controlled by MODBUS_DEBUG_LEVEL (see ModbusConfig.h).
 * BIO_LOG_TRACE: low level errors. BIO_LOG_IO: byte level traffic.
 */
#if MODBUS_DEBUG_LEVEL >= 1
#define BIO_LOG_TRACE(...) printf(__VA_ARGS__)
#else
#define BIO_LOG_TRACE(...) ((void)0)
#endif

#if MODBUS_DEBUG_LEVEL >= 2
#define BIO_LOG_IO(...) printf(__VA_ARGS__)
#else
#define BIO_LOG_IO(...) ((void)0)
#endif

int tls_netconn_send(void *ctx,
                     const unsigned char *buf,
                     size_t len)
{
    tls_netconn_context_t *tls_ctx = (tls_netconn_context_t *)ctx;
    err_t err;
    size_t written = 0;

    err = netconn_write_partly(tls_ctx->conn,
                               buf,
                               len,
                               NETCONN_COPY,
                               &written);

    if (err == ERR_OK)
    {
        if (written > 0)
            return (int)written;

        return MBEDTLS_ERR_SSL_WANT_WRITE;
    }

    if (err == ERR_MEM || err == ERR_WOULDBLOCK)
        return MBEDTLS_ERR_SSL_WANT_WRITE;

    if (err == ERR_TIMEOUT)
        return MBEDTLS_ERR_SSL_TIMEOUT;

    /* Peer closed the connection: tell mbedTLS instead of an opaque -1 */
    if (err == ERR_CLSD)
        return MBEDTLS_ERR_SSL_CONN_EOF;

    BIO_LOG_TRACE("BIO send error: %d\r\n", (int)err);

    return -1;
}

int tls_netconn_recv(void *ctx,
                     unsigned char *buf,
                     size_t len)
{
    tls_netconn_context_t *tls_ctx = (tls_netconn_context_t *)ctx;
    u16_t available;
    u16_t to_copy;
    u16_t copied;

    BIO_LOG_IO("BIO recv: len=%u, netbuf=%p\r\n",
               (unsigned int)len, (void *)tls_ctx->rx_netbuf);

    /* Obtener un netbuf si no tenemos datos pendientes */
    if (tls_ctx->rx_netbuf == NULL)
    {
        err_t err = netconn_recv(tls_ctx->conn, &tls_ctx->rx_netbuf);

        if (err == ERR_WOULDBLOCK)
            return MBEDTLS_ERR_SSL_WANT_READ;
        
        if (err == ERR_TIMEOUT)
            return MBEDTLS_ERR_SSL_TIMEOUT;

        /* Peer closed the connection (TCP FIN without close_notify).
         * Returning zero makes mbedTLS treat it as a plain EOF, so a normal
         * disconnection is not confused with a protocol error. */
        if (err == ERR_CLSD)
            return 0;

        if (err != ERR_OK)
        {
            BIO_LOG_TRACE("BIO recv netconn error: %d\r\n", (int)err);
            return -1;
        }

        tls_ctx->rx_offset = 0;
    }

    /* Calcular los bytes que quedan por consumir */
    available = netbuf_len(tls_ctx->rx_netbuf) - tls_ctx->rx_offset;

    to_copy = (len < available) ? (u16_t)len : available;

    /* Copiar desde el netbuf al buffer de mbedTLS */
    copied = netbuf_copy_partial(tls_ctx->rx_netbuf,
                                 buf,
                                 to_copy,
                                 tls_ctx->rx_offset);

    if (copied == 0)
        return -1;

    tls_ctx->rx_offset += copied;

    /* Liberar el netbuf cuando se hayan consumido todos sus datos */
    if (tls_ctx->rx_offset >= netbuf_len(tls_ctx->rx_netbuf))
    {
        netbuf_delete(tls_ctx->rx_netbuf);
        tls_ctx->rx_netbuf = NULL;
        tls_ctx->rx_offset = 0;
    }

    return (int)copied;
}

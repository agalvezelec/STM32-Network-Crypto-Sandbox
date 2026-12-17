#include "tls_client.h"
#include "mbedtls.h"
#include "mbedtls/ssl.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "netconn_bio.h"
#include "Modbus.h"

#include "server_cert.h"
#include "mbedtls/pk.h"
#include <stdio.h>

#include "cmsis_os2.h"

#include "ModbusConfig.h"

/* Verbose traces, controlled by MODBUS_DEBUG_LEVEL (see ModbusConfig.h) */
#if MODBUS_DEBUG_LEVEL >= 1
#define TLS_LOG_TRACE(...) printf(__VA_ARGS__)
#else
#define TLS_LOG_TRACE(...) ((void)0)
#endif

int TLS_ClientInit(void)
{
    int ret;

    mbedtls_ssl_init(&ssl);

    ret = mbedtls_ssl_setup(&ssl, &conf);

    if (ret != 0)
    {
        printf("SSL setup error: -0x%04X\r\n",
               (unsigned int)(-ret));
        return ret;
    }

    return 0;
}

int TLS_ClientHandshake(void)
{
    int ret;

    TLS_LOG_TRACE("TLS: entering handshake\r\n");

    do
    {
        ret = mbedtls_ssl_handshake(&ssl);

        TLS_LOG_TRACE("TLS handshake ret = %d (0x%04X)\r\n",
                      ret, (unsigned int)(-ret));

        if (ret == MBEDTLS_ERR_SSL_WANT_READ ||
            ret == MBEDTLS_ERR_SSL_WANT_WRITE)
        {
            osDelay(1);
        }

    } while (ret == MBEDTLS_ERR_SSL_WANT_READ ||
             ret == MBEDTLS_ERR_SSL_WANT_WRITE);

    if (ret == 0)
        TLS_LOG_TRACE("TLS handshake successful\r\n");
    else
        printf("TLS handshake failed: -0x%04X\r\n",
               (unsigned int)(-ret));

    return ret;
}



int TLS_ConfigInit(void)
{
    static const unsigned char pers[] = "Modbus_TLS_Server";
    int ret;

    ret = mbedtls_ctr_drbg_seed(&ctr_drbg,
                                mbedtls_entropy_func,
                                &entropy,
                                pers,
                                sizeof(pers) - 1);

    if (ret != 0)
        return ret;

    ret = mbedtls_x509_crt_parse(&cert,
                                 scripts_server_crt,
                                 scripts_server_crt_len);

    if (ret != 0)
    {
        printf("Certificate parse error: -0x%04X\r\n",
               (unsigned int)(-ret));
        return ret;
    }

    ret = mbedtls_pk_parse_key(&pkey,
                               scripts_server_key,
                               scripts_server_key_len,
                               NULL,
                               0);

    if (ret != 0)
    {
        printf("Private key parse error: -0x%04X\r\n",
               (unsigned int)(-ret));
        return ret;
    }

    ret = mbedtls_ssl_config_defaults(&conf,
                                      MBEDTLS_SSL_IS_SERVER,
                                      MBEDTLS_SSL_TRANSPORT_STREAM,
                                      MBEDTLS_SSL_PRESET_DEFAULT);

    if (ret != 0)
        return ret;

    mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_NONE);
    mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &ctr_drbg);

    ret = mbedtls_ssl_conf_own_cert(&conf, &cert, &pkey);

    if (ret != 0)
    {
        printf("Own certificate error: -0x%04X\r\n",
               (unsigned int)(-ret));
        return ret;
    }

    return 0;
}

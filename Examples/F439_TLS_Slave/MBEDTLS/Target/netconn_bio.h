#ifndef NETCONN_BIO_H
#define NETCONN_BIO_H

#include "lwip/api.h"
#include <stddef.h>

typedef struct
{
    struct netconn *conn;
    struct netbuf *rx_netbuf;
    u16_t rx_offset;
} tls_netconn_context_t;

int tls_netconn_send(void *ctx,
                     const unsigned char *buf,
                     size_t len);

int tls_netconn_recv(void *ctx,
                     unsigned char *buf,
                     size_t len);

#endif

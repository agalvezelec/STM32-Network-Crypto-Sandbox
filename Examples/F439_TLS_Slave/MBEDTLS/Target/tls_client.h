#ifndef TLS_CLIENT_H
#define TLS_CLIENT_H

#include "Modbus.h"

int TLS_ConfigInit(void);
int TLS_ClientInit(void);
int TLS_ClientHandshake(void);

#endif

#!/usr/bin/env bash
#
# Generates a self-signed certificate for the TLS test server and converts the
# public certificate into a C header for the firmware.
#
#   server.key  -> stays on the PC, never copy it to the STM32
#   server.crt  -> served by the Python TLS server
#   ../Core/Inc/server_cert.h -> embedded in the firmware as the trust anchor
#
set -euo pipefail

cd "$(dirname "$0")"

HDR="../Core/Inc/server_cert.h"

rm -f server.key server.crt

openssl req -x509 -new \
    -newkey ec \
    -pkeyopt ec_paramgen_curve:prime256v1 \
    -sha256 \
    -days 3650 \
    -nodes \
    -keyout server.key \
    -out server.crt \
    -subj "/CN=RTOS_TLS_Server" \
    -addext "subjectAltName=DNS:RTOS_TLS_Server,IP:192.168.7.1" \
    -addext "basicConstraints=critical,CA:TRUE"

if ! command -v xxd >/dev/null 2>&1; then
    echo "error: xxd not found (install vim-common or xxd)" >&2
    exit 1
fi

# server.crt -> C header.
#  - 'static const' so it lives in flash and stays private to the translation unit
#  - the trailing 0x00 is required: mbedTLS' PEM parser expects a NUL-terminated buffer
#  - server_crt_len uses sizeof(), so it includes that NUL on purpose
{
    echo '#ifndef SERVER_CERT_H'
    echo '#define SERVER_CERT_H'
    echo
    echo '#include <stddef.h>'
    echo
    xxd -i server.crt |
        sed -E \
            -e 's/^unsigned char /static const unsigned char /' \
            -e '/^unsigned int server_crt_len/d' \
            -e 's/(0x[0-9a-fA-F]{2})$/&,/' \
            -e 's/^};$/  0x00\n};/'
    echo
    echo 'static const size_t server_crt_len = sizeof(server_crt);'
    echo
    echo '#endif /* SERVER_CERT_H */'
} > "$HDR"

echo "wrote $HDR ($(wc -c < "$HDR") bytes)"

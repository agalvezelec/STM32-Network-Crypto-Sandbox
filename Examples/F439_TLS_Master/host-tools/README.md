- Certificate: (contains public key, indentity and signature)

openssl -> private.key -> server.crt -> server_certificate.h

- Master MCU (client): needs the server's certificate in array format (server_certificate.h)
- Slave PC (server): needs its own certificate and private key ( private.key, server.crt)


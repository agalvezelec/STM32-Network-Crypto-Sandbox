import socket
import ssl

HOST = "192.168.7.1"
PORT = 4433

context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
context.load_cert_chain(
    certfile="server.crt",
    keyfile="server.key"
)

# AÑADE ESTO: Baja el nivel de seguridad de OpenSSL para aceptar cifrados embebidos
context.set_ciphers('ALL:@SECLEVEL=0')

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((HOST, PORT))
    sock.listen(5)

    print(f"TLS server listening on {HOST}:{PORT}")

    with context.wrap_socket(sock, server_side=True) as tls_socket:
        while True:
            conn, addr = tls_socket.accept()

            print(f"Client connected: {addr}")

            try:
                print("TLS version:", conn.version())
                print("Cipher:", conn.cipher())

                while True:
                    data = conn.recv(4096)

                    if not data:
                        break

                    print("RX:", data)

                    response = b"Hello from Python TLS server\n"
                    conn.sendall(response)

            except Exception as e:
                print("Connection error:", e)

            finally:
                conn.close()
                print("Client disconnected")

import socket
import ssl

HOST = "0.0.0.0"
PORT = 5000

context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
context.load_cert_chain(certfile="server.crt", keyfile="server.key")
context.set_ciphers('ALL:@SECLEVEL=0')

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((HOST, PORT))
    server.listen(1)

    print(f"Listening on {HOST}:{PORT}")

    conn, addr = server.accept()
    print("TCP connected:", addr)

    try:
        with context.wrap_socket(conn, server_side=True) as tls_conn:
            print("TLS established:", tls_conn.version())
            while True:
                data = tls_conn.recv(1024)
                if not data:
                    break

                print("Received:", data)
                tls_conn.sendall(b"ACK: " + data)

    except ssl.SSLError as e:
        print("TLS error:", e)
        print("TLS error:", repr(e))

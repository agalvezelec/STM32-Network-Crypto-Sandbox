import socket

HOST = "0.0.0.0"
PORT = 5000

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind((HOST, PORT))
    server.listen(1)

    print(f"Listening on {HOST}:{PORT}")

    conn, addr = server.accept()
    with conn:
        print("Connected:", addr)

        while True:
            data = conn.recv(1024)
            if not data:
                break

            print("Received:", data)
            conn.sendall(b"ACK: " + data)

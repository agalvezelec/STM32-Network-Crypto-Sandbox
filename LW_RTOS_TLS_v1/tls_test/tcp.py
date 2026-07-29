import socket

HOST = "192.168.7.1"
PORT = 4433

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as s:
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    s.bind((HOST, PORT))
    s.listen(5)

    print(f"TCP server listening on {HOST}:{PORT}")

    while True:
        conn, addr = s.accept()
        print("Client connected:", addr)

        with conn:
            while True:
                data = conn.recv(4096)

                if not data:
                    break

                print("RX:", data)
                conn.sendall(b"Hello from Python\n")

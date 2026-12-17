
import os
import socket
import ssl
import struct

# With DHCP, pass the address shown in the router/SWO log:
#   MB_HOST=192.168.1.113 python3 modbus_tls_masterPC.py
HOST = os.environ.get("MB_HOST") or os.environ.get("HOST") or "192.168.7.2"
PORT = 502

context = ssl.create_default_context(cafile="server.crt")
context.minimum_version = ssl.TLSVersion.TLSv1_2
context.maximum_version = ssl.TLSVersion.TLSv1_2

print(f"Connecting to {HOST}:{PORT} ...")

try:
    conn = socket.create_connection((HOST, PORT), timeout=5)
except OSError as exc:
    raise SystemExit(f"Cannot reach {HOST}:{PORT}: {exc}")

with conn as conn:
    print("TCP connected")

    with context.wrap_socket(
        conn, server_hostname="modbus-slave.local"
    ) as tls_conn:

        print("TLS established:", tls_conn.version())

        # Modbus TCP: FC03, Unit ID 1, dirección 0, cantidad 4
        request = struct.pack(
            ">HHHBBHH",
            1, 0, 6, 1, 3, 0, 4
        )

        tls_conn.sendall(request)
        print("Sent:", request.hex(" "))

        response = tls_conn.recv(1024)
        print("Received:", response.hex(" "))

        if len(response) >= 13 and response[7] == 3:
            registers = struct.unpack(">4H", response[9:17])
            print("Registers:", registers)

        # Graceful TLS shutdown: send close_notify and wait for the peer alert
        try:
            tls_conn.settimeout(5.0)
            tls_conn.unwrap()
        except (ssl.SSLError, OSError, ValueError):
            # Peer closed the transport without a close_notify alert
            pass

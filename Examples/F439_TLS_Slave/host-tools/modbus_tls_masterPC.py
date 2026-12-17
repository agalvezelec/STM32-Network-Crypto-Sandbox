import os
import socket
import ssl
import struct

# With DHCP, pass the address shown in the router/SWO log:
#   MB_HOST=192.168.1.113 python3 modbus_tls_masterPC.py
HOST = os.environ.get("MB_HOST") or os.environ.get("HOST") or "192.168.7.2"
PORT = os.environ.get("MB_PORT") or os.environ.get("PORT") or "502"
#PORT = 502
UNIT_ID = 1

context = ssl.create_default_context(cafile="server.crt")
context.minimum_version = ssl.TLSVersion.TLSv1_2
context.maximum_version = ssl.TLSVersion.TLSv1_2


def recv_exact(sock, size):
    data = b""
    while len(data) < size:
        chunk = sock.recv(size - len(data))
        if not chunk:
            raise ConnectionError("connection closed by peer")
        data += chunk
    return data


def modbus_request(tls_conn, txid, function, address, value):
    """Send one FC01/FC03/FC05 request and return the full MBAP response."""
    request = struct.pack(
        ">HHHBBHH", txid, 0, 6, UNIT_ID, function, address, value
    )
    tls_conn.sendall(request)
    header = recv_exact(tls_conn, 7)
    length = struct.unpack(">H", header[4:6])[0]
    response = header + recv_exact(tls_conn, length - 1)
    print(f"TX {request.hex(' ')}")
    print(f"RX {response.hex(' ')}")
    return response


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

        # FC03: read 4 holding registers at address 0
        response = modbus_request(tls_conn, 1, 3, 0, 4)
        if len(response) >= 17 and response[7] == 3:
            registers = struct.unpack(">4H", response[9:17])
            print("Holding registers:", registers)

        # FC15: write 3 coils (0..2) ON in one request
        request = struct.pack(
            ">HHHBBHHBB", 2, 0, 8, UNIT_ID, 15, 0, 3, 1, 0x07
        )
        tls_conn.sendall(request)
        header = recv_exact(tls_conn, 7)
        length = struct.unpack(">H", header[4:6])[0]
        response = header + recv_exact(tls_conn, length - 1)
        print(f"TX {request.hex(' ')}")
        print(f"RX {response.hex(' ')}")

        # FC01: read back coils 0..2
        response = modbus_request(tls_conn, 3, 1, 0, 3)
        if len(response) >= 10 and response[7] == 1:
            coils = response[9]
            print("Coils:", [bool(coils & (1 << i)) for i in range(3)])

        # Graceful TLS shutdown: send close_notify and wait for the peer alert
        try:
            tls_conn.settimeout(5.0)
            tls_conn.unwrap()
        except (ssl.SSLError, OSError, ValueError):
            # Peer closed the transport without a close_notify alert
            pass

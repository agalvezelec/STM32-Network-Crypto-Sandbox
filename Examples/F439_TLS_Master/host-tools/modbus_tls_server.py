import asyncio
import logging
import ssl
from pathlib import Path

from pymodbus.server import ModbusTlsServer
from pymodbus.simulator import DataType, SimData, SimDevice


HOST = "0.0.0.0"
PORT = 5000

BASE_DIR = Path(__file__).resolve().parent
CERT_FILE = BASE_DIR / "server.crt"
KEY_FILE = BASE_DIR / "server.key"


async def main():

    # TLS configuration
    tls_context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    tls_context.minimum_version = ssl.TLSVersion.TLSv1_2

    tls_context.load_cert_chain(
        certfile=CERT_FILE,
        keyfile=KEY_FILE
    )

    # Modbus holding registers
    holding_registers = SimData(
        address=0,
        count=16,
        values=[
            100, 200, 300, 400,
            500, 600, 700, 800,
            900, 1000, 1100, 1200,
            1300, 1400, 1500, 1600
        ],
        datatype=DataType.REGISTERS
    )

    # Modbus device, Unit ID = 1
    device = SimDevice(
        id=1,
        simdata=[holding_registers]
    )

    # TLS server
    server = ModbusTlsServer(
        device,
        address=(HOST, PORT),
        sslctx=tls_context
    )

    print(f"Modbus TLS server listening on {HOST}:{PORT}", flush=True)
    print("Unit ID: 1", flush=True)
    print("Holding registers: 0-15", flush=True)

    await server.serve_forever()


if __name__ == "__main__":

    logging.basicConfig(
        level=logging.DEBUG,
        format="%(asctime)s %(levelname)s %(name)s: %(message)s",
        datefmt="%H:%M:%S",
        force=True
    )

    try:
        asyncio.run(main())
    except KeyboardInterrupt:
        print("\nServer stopped")

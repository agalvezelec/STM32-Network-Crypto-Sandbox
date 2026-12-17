# Implementation: Modbus TCP slave over TLS 1.2 with mbedTLS and LwIP Netconn
- Integrate Modbus-STM32-HAL-FreeRTOS library
- Adapt RTOS objects to CMSIS-RTOS v2 and FreeRTOS APIs
- Implement TLS server connections using per-client mbedTLS contexts
- Add Netconn BIO send and receive callbacks. DHCP by default, static IP optional.
- Support Modbus TCP request and response framing over TLS
- Configure ECDSA cipher suites and hardware RNG
- Reuse the MODBUS-LIB shared with the master example
- Add a Python TLS master client test
- Verify FC03 reads over TLS with correct register values


# Configuration
- Start a new STM32CubeMX project. Select STM32F439
- Enable SWO, TIM11 as Timebase source, RMII, Hardware RNG
- FreeRTOS API: CMSIS v2
- LWIP: 2.1.2
- MBEDTLS: 2.16.2
    - TLS 1.2
    - Added sources to `MBEDTLS/Target` for the TLS server session (CMSIS v2, session setup, netconn BIO)
- Verbose traces: `MODBUS_DEBUG_LEVEL` in `MODBUS-LIB/Config/ModbusConfig.h` (0 = essentials only)
- Network configuration (CMake cache variables, defaults in `Core/Inc/main.h`):
    - `MB_USE_DHCP` (default `ON`): get the address from DHCP; `OFF` uses `MB_STATIC_IP` (default 192.168.7.2), `MB_STATIC_NETMASK` and `MB_STATIC_GATEWAY`
    - Override from the build: `cmake --preset Debug -DMB_USE_DHCP=OFF -DMB_STATIC_IP=10.0.0.7`
- The assigned address is printed on the SWO log as `IPv4 address: x.x.x.x`. Reserve a fixed address for the board MAC in the router.

# Compile
Add sources to `CMakeLists.txt` and run: 

```bash
cmake --build --preset Debug
```

# Debug
Launch the command for OpenOCD:

```bash
# ST-Link with SWO (ITM)
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
  -c "init" \
  -c "tpiu config internal /tmp/swo.log uart off 168000000" \
  -c "itm port 0 on" \
  -c "reset run"


# SWO logs (`printf`)
tail -f /tmp/swo.log | tr -cd '\11\12\15\40-\176'
```


## GDB

The compiled binary needs to be flashed with `load`:

```bash
arm-none-eabi-gdb-17.2 -q \
-ex 'target extended-remote localhost:3333' \
-ex 'monitor reset halt' \
-ex 'load' \
-ex 'break main' \
build/Debug/*elf
```

From `main` we can add breakpoints and execute `continue` until it hits them. To let the program running and perform a clean exit from GDB:

```gdb
monitor reset run
```

# Python TLS Client
The PC host runs a master client with TLS: `modbus_tls_masterPC.py`.

- SSL public certificate: `server.crt`
- SSL private key: `server.key`

The flashed ELF in the Slave (STM32F4) includes its own certificate and private key as a C array in `Core/Inc/server_cert.h`. See `gen_cert.sh`. The header is ignored by git, so it has to be generated before building:

```bash
./host-tools/gen_cert.sh
```

The client connects to the address reserved for the board in the router (`192.168.7.2` by default, the static build address). Use the address shown in the SWO log (`IPv4 address: x.x.x.x`) if it differs:

```bash
MB_HOST=192.168.x.y python3 modbus_tls_masterPC.py
```

The slave serves the holding registers defined in the firmware:

```c
uint16_t ModbusDATA[16] = {
    100, 200, 300, 400,
    500, 600, 700, 800,
    900, 1000, 1100, 1200,
    1300, 1400, 1500, 1600
};
```

With the MCU connected to the Ethernet port of the PC we request the Modbus registers from the terminal. The slave answers the read request:

```log
TCP connected
TLS established: TLSv1.2
Sent: 00 01 00 00 00 06 01 03 00 00 00 04
Received: 00 01 00 00 00 0b 01 03 08 00 64 00 c8 01 2c 01 90
Registers: (100, 200, 300, 400)
```

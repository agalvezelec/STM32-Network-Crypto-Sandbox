# Implementation: Modbus TCP master over TLS 1.2 with mbedTLS and LwIP Netconn
- Integrate Modbus-STM32-HAL-FreeRTOS library
- Adapt RTOS objects to CMSIS-RTOS v2 and FreeRTOS APIs
- Implement TLS connections using per-client mbedTLS contexts
- Add Netconn BIO send and receive callbacks. DHCP by default, static IP optional.
- Support Modbus TCP request and response framing over TLS
- Configure RSA/ECDSA cipher suites and hardware RNG
- Add PyModbus TLS server test
- Verify FC03 reads over TLS with correct register values
- Fix the lwIP `EthIf` task stack and report stack/heap faults on SWO


# Configuration
- Start a new STM32CubeMX project. Select STM32F439
- Enable SWO, TIM11 as Timebase source, RMII, Hardware RNG
- FreeRTOS API: CMSIS v2
- LWIP: 2.1.2
- MBEDTLS: 2.16.2
    - TLS 1.2
    - Added sources to `MBEDTLS/Target` for compatibility with MODBUS-LIB (CMSIS v2, handshake, timeouts, netconn basic I/O)
- Verbose traces: `MODBUS_DEBUG_LEVEL` in `MODBUS-LIB/Config/ModbusConfig.h` (0 = essentials only)
- Network configuration (CMake cache variables, defaults in `Core/Inc/main.h`):
    - `MB_USE_DHCP` (default `ON`): get the address from DHCP; `OFF` uses `MB_STATIC_IP` (default 192.168.7.2), `MB_STATIC_NETMASK` and `MB_STATIC_GATEWAY`
    - `MB_SERVER_IP` (default `192.168.7.1`) and `MB_SERVER_PORT` (default `5000`): PC TLS server
    - Override from the build: `cmake --preset Debug -DMB_USE_DHCP=OFF -DMB_SERVER_IP=10.0.0.5`
- On boot the SWO log prints IP, gateway, netmask, port and MAC, for example `Network DHCP: IP=192.168.7.2 GW=192.168.7.1 MASK=255.255.255.0 PORT=5000 MAC=00:80:E1:00:00:00` (`PORT` is `MB_SERVER_PORT`). Reserve a fixed address for each board MAC in the router.

# Memory footprint

Measured from the Debug build (`arm-none-eabi-size`). RAM is 192 KB (the 64 KB
CCM is unused), FLASH 2 MB. The mbedTLS session buffers are allocated at run time
on the newlib heap, so they are not part of the static figure.

| Build | RAM (`.data` + `.bss`) | FLASH |
|---|---|---|
| `F439_TLS_Master` | 79 384 B / 192 KB (40.4%) | 304 448 B / 2 MB (14.5%) |

| Item | Size | Set in |
|---|---|---|
| FreeRTOS heap, `configTOTAL_HEAP_SIZE` (`ucHeap`) | 32 768 B | `Core/Inc/FreeRTOSConfig.h` |
| lwIP zero-copy RX pool (`RX_POOL`) | 18 819 B | `LWIP/Target/ethernetif.c` (`ETH_RX_BUFFER_CNT` = 12) |
| lwIP pbuf pool (`PBUF_POOL_SIZE`) | 16 elements | lwIP default, `LWIP/Target/lwipopts.h` |
| lwIP `MEMP_NUM_NETCONN` / `NETBUF` / `TCP_PCB` | 4 / 2 / 5 | lwIP defaults, `LWIP/Target/lwipopts.h` |
| EthIf / EthLink / tcpip_thread stacks | 1 024 B each | `LWIP/Target/ethernetif.c`, `LWIP/App/lwip.c`, `lwipopts.h` |
| TaskModbusMaster (TCP) stack | 4 096 B | `MODBUS-LIB/Src/Modbus.c` |
| mbedTLS session buffers | ~16 KB in + ~16 KB out per session | `MBEDTLS/App/mbedtls_config.h` (`MBEDTLS_SSL_MAX_CONTENT_LEN`) |

The master runs a single client session, so it keeps the lwIP pool defaults.
`configCHECK_FOR_STACK_OVERFLOW 2` and `configUSE_MALLOC_FAILED_HOOK 1` are enabled
(`Core/Inc/FreeRTOSConfig.h`), so a stack overflow, heap exhaustion or failed
assertion prints to SWO instead of hanging silently. Note that `EthIf` (the lwIP
Ethernet input task) defaults to a 350-byte stack in `LWIP/Target/ethernetif.c`
and runs at `osPriorityRealtime`; it is set to 1 024 B here.

# Compile
Add sources to `CMakeLists.txt` and run: 

```bash
cmake --build --preset Debug
```

# Debug
Launch one of the two commands for OpenOCD:

```bash
# ST-Link with SWO (ITM)
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
  -c "init" \
  -c "tpiu config internal /tmp/swo.log uart off 168000000" \
  -c "itm port 0 on" \
  -c "reset run"

# ST-Link with SWO (ITM @ 168MHz + FreeRTOS support)
## [!] Needs adicional sources
openocd -f interface/stlink.cfg -f target/stm32f4x.cfg \
  -c "stm32f4x.cpu configure -rtos FreeRTOS" \ 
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

# Python SSL Server
The PC host runs a slave server with TLS: `modbus_tls_server.py`.

- SSL public certificate: `server.crt`
- SSL private key: `server.key`


The flashed ELF in the Master (STM32F4) includes the public certificate of the server as a C array in `Core/Inc/server_cert.h`. See `gen_cert.sh`

The server IPv4 address and port are set with `MB_SERVER_IP` (default `192.168.7.1`) and `MB_SERVER_PORT` (default `5000`), for example `cmake --preset Debug -DMB_SERVER_IP=10.0.0.5 -DMB_SERVER_PORT=502`. The defaults are in `Core/Inc/main.h`.

Pymodbus allows us to simulate the holding registers in the slave. In the example the values are hardcoded as:


```python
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
```

With the MCU connected to the Ethernet port of the PC we capture the Modbus requests in the terminal. The master MCU sends read requests to the slave PC:

```log
10:07:09 DEBUG pymodbus.logging: Connected to server
10:07:09 DEBUG pymodbus.logging: recv: 0x0 0x0 0x0 0x0 0x0 0x6 0x1 0x3 0x0 0x0 0x0 0x4 extra data:
10:07:09 DEBUG pymodbus.logging: Processing: 0x0 0x0 0x0 0x0 0x0 0x6 0x1 0x3 0x0 0x0 0x0 0x4
10:07:09 DEBUG pymodbus.logging: decoded PDU function_code(3 sub -1) -> ReadHoldingRegistersRequest(dev_id=0, transaction_id=0, address=0, count=4, bits=[], registers=[], status=1, retries=0)
10:07:09 DEBUG pymodbus.logging: send: 0x0 0x0 0x0 0x0 0x0 0xb 0x1 0x3 0x8 0x0 0x64 0x0 0xc8 0x1 0x2c 0x1 0x90
```

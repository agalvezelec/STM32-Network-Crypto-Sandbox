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
- Map Modbus coils 0..2 to the on-board LEDs (LD1 green, LD2 blue, LD3 red) in a dedicated FreeRTOS task; the Python master writes them with FC05/FC01
- Add an interactive curses TUI (`host-tools/modbus_tls_tui.py`) to read registers and toggle coils
- Size the lwIP pools for concurrent TLS sessions, fix the lwIP `EthIf` task stack and report stack/heap faults on SWO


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
- On boot the SWO log prints IP, gateway, netmask, port and MAC, for example `Network DHCP: IP=192.168.7.2 GW=192.168.7.1 MASK=255.255.255.0 PORT=502 MAC=00:80:E1:00:00:00` (`PORT` is the Modbus slave port). Reserve a fixed address for each board MAC in the router.

# Memory footprint

Measured from the Debug build (`arm-none-eabi-size` plus the linker map). RAM is
192 KB (the 64 KB CCM is unused), FLASH 2 MB. The mbedTLS session buffers are
allocated at run time on the newlib heap, so they are not part of the static
figure.

| Build | RAM (`.data` + `.bss`) | FLASH |
|---|---|---|
| `F439_TLS_Slave` | 85 016 B / 192 KB (43%) | 308 560 B / 2 MB (14.7%) |

## FreeRTOS

| Item | Size | Set in |
|---|---|---|
| Heap, `configTOTAL_HEAP_SIZE` (`ucHeap`) | 32 768 B | `Core/Inc/FreeRTOSConfig.h` |
| `main`/ISR stack, `_Min_Stack_Size` | 1 024 B | `STM32F439xx_FLASH.ld` |
| newlib heap (`_sbrk`) | up to ~109 KB | `Core/Src/sysmem.c`, bounded by `_sstack` |

Task stacks (allocated from the FreeRTOS heap):

| Task | Stack | Set in |
|---|---|---|
| Idle | 1 024 B | `configMINIMAL_STACK_SIZE` |
| Tmr Svc | 2 048 B | `configTIMER_TASK_STACK_DEPTH` |
| defaultTask | 1 024 B | `Core/Src/freertos.c` |
| ledTask | 2 048 B | `Core/Src/freertos.c` |
| EthLink | 1 024 B | `LWIP/App/lwip.c` |
| EthIf | 1 024 B | `LWIP/Target/ethernetif.c` |
| tcpip_thread | 1 024 B | `LWIP/Target/lwipopts.h` (`TCPIP_THREAD_STACKSIZE`) |
| TaskModbusSlave (TCP) | 8 192 B | `MODBUS-LIB/Src/Modbus.c` |

`configCHECK_FOR_STACK_OVERFLOW 2` and `configUSE_MALLOC_FAILED_HOOK 1` are enabled,
so a stack overflow or an exhausted heap prints to SWO instead of hanging silently
(`STACK OVERFLOW in task: ...`, `MALLOC FAILED: ...`, `ASSERT FAILED: file:line`).
With `MODBUS_DEBUG_LEVEL >= 1` the LED task also logs a health line every 10 s:

```log
health: heap free 25000 B, modbusTask stack free 1400 words, EthIf stack free 210 words
```

Note: `EthIf` (the lwIP Ethernet input task) defaults to a 350-byte stack in
`LWIP/Target/ethernetif.c`; that size overflows under a receive burst and, since
the task runs at `osPriorityRealtime`, takes the whole network down. It is set to
1 024 B here.

## lwIP

Pool sizing is in `LWIP/Target/lwipopts.h`. The slave keeps up to
`NUMBERTCPCONN` (4) TLS sessions plus the listening netconn, which needs
`MEMP_NUM_NETCONN >= 5` and one netbuf per active session, so the counts below
are raised above the lwIP defaults (`NETCONN` 4, `NETBUF` 2, `TCP_PCB` 5,
`PBUF_POOL_SIZE` 16).

| Pool | Size | Count |
|---|---|---|
| `RX_POOL` (zero-copy RX) | 18 819 B | 12 × ~1 568 B (`ETH_RX_BUFFER_CNT`) |
| `PBUF_POOL` | 14 595 B | 24 |
| `TCP_PCB` / `TCP_PCB_LISTEN` | 1 251 B / 227 B | 8 / 1 |
| `NETCONN` | 387 B | 8 |
| `NETBUF` | 131 B | 8 |
| other memp pools | ~3 KB | `PBUF`, `TCP_SEG`, `NETDB`, `FRAG_PBUF`, `REASSDATA`, `TCPIP_MSG_*`, `UDP_PCB`, `SYS_TIMEOUT` |
| lwIP heap, `MEM_SIZE` (`ram_heap`) | 1 619 B | lwIP default 1 600 |

## mbedTLS

`MBEDTLS_SSL_MAX_CONTENT_LEN` is left at its 16 384 B default
(`MBEDTLS/App/mbedtls_config.h`), so each TLS session allocates roughly
16 KB in + 16 KB out (~33 KB) on the newlib heap at `mbedtls_ssl_setup()`. Four
concurrent sessions would need ~132 KB, more than the ~109 KB usable heap: if many
clients connect at once, lower `MBEDTLS_SSL_IN_CONTENT_LEN` /
`MBEDTLS_SSL_OUT_CONTENT_LEN` (e.g. to 4 096) since Modbus TCP frames are far
smaller than that.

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

The client connects to the address reserved for the board in the router (`192.168.7.2` by default, the static build address). Use the address shown in the SWO log (`Network ...: IP=...`) if it differs:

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

Run the client from the terminal; the slave answers the read request:

```log
TCP connected
TLS established: TLSv1.2
Sent: 00 01 00 00 00 06 01 03 00 00 00 04
Received: 00 01 00 00 00 0b 01 03 08 00 64 00 c8 01 2c 01 90
Registers: (100, 200, 300, 400)
```

## Coil-controlled LEDs

The slave exposes a coil image in `ModbusCoils[0]`. A dedicated `ledTask` mirrors
its bits to the on-board LEDs; the firmware never writes the coils, only the
master does:

| Coil address | Bit | LED | Pin |
|---|---|---|---|
| 0 | bit 0 | LD1 (green) | PB0 |
| 1 | bit 1 | LD2 (blue) | PB7 |
| 2 | bit 2 | LD3 (red) | PB14 |

`modbus_tls_masterPC.py` tests it after the FC03 read: FC15 writes coils 0..2 ON
in one request and FC01 reads them back. Use FC05 (`0xFF00` = ON, `0x0000` = OFF)
for a single coil, or FC15 with a data byte (`0x07` = all three ON, `0x00` = all
three OFF).
LED polarity is set by `MB_LED_ON` / `MB_LED_OFF` in `Core/Src/freertos.c`;
swap them if the board's LEDs are active low.

## Interactive TUI

`modbus_tls_tui.py` is an interactive console (standard library only) to read
registers and drive the coils:

```bash
MB_HOST=192.168.7.203 python3 modbus_tls_tui.py
# or: python3 modbus_tls_tui.py -H 192.168.7.203 -p 502
```

```text
┌ Modbus TLS console ────────────────────────────── 192.168.7.203:502 unit 1 TLS TLSv1.2 auto ┐
├ Coils  FC01 / FC05 / FC15 ────┬ Holding registers  FC03 ────┐
│   0  LD1 green   [off]        │   0: 100                    │
│ > 1  LD2 blue    [ON ]        │   1: 200                    │
│   2  LD3 red     [off]        │   2: 300                    │
├ Log ────────────────────────────────────────────────────────┤
│ FC15 write coils 0..15 = 0x0005                             │
│ FC15 TX 00 06 00 00 00 09 01 0f 00 00 00 10 02 05 00        │
└─────────────────────────────────────────────────────────────┘
```

| Key | Action |
|---|---|
| `up`/`down`, `k`/`j` | move the coil cursor |
| `space` | toggle the selected coil (local, until written) |
| `enter`, `x` | write the selected coil (FC05) |
| `w` | write all coils to the slave (FC15) |
| `r` | read coils + holding registers (FC01 + FC03) |
| `a` / `n` | all coils on / off (local) |
| `l` | clear the log |
| `t` | toggle auto-refresh |
| `c` | reconnect |
| `q` | quit |

Edits are marked with `*` and only sent when you press `w`, so auto-refresh
never fights your local changes. Every coil/register request is written to the
log with its TX/RX frame, for example:

```text
FC05 write coil 1 (ON)
FC05 TX 00 05 00 00 00 06 01 05 00 01 ff 00
FC05 RX 00 05 00 00 00 06 01 05 00 01 ff 00
FC15 write coils 0..15 = 0x0005
FC15 TX 00 06 00 00 00 09 01 0f 00 00 00 10 02 05 00
FC15 RX 00 06 00 00 00 06 01 0f 00 00 00 10
```

Auto-refresh stays quiet so the log only shows the requests you send. If the
link or the slave drops, the console reconnects on its own every few seconds
and keeps the log, so a flaky link will not end the session.

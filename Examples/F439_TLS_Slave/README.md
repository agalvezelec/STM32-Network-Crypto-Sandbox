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

Auto-refresh stays quiet so the log only shows the requests you send.

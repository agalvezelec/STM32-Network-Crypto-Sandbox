# Slave in LAN (OpenWRT). DHCP Mode Test:

- Connect STM32F439 directly to the OpenWRT router via Ethernet
- Check The MAC address of the MCU in the router, compare it with source code


```bash
cat /tmp/dhcp.leases
1797541746 00:80:e1:00:00:00 192.168.1.113 * *
```

```C
LWIP/Target/ethernetif.c:  MACAddr[0] = 0x00
LWIP/Target/ethernetif.c:  MACAddr[1] = 0x80
(...)
```


Simple CLI test:

```bash
nc -vz -w 3 192.168.1.113 502

# You should see:
Connection to 192.168.1.113 502 port [tcp/mbap] succeeded!
```

Pymodbus client:

- Override client's `MB_HOST` to query the slave in LAN from pymodbus


```bash
MB_HOST=192.168.1.113 python modbus_tls_masterPC.py                                                 

# Output
Connecting to 192.168.1.113:502 ...
TCP connected
TLS established: TLSv1.2
Sent: 00 01 00 00 00 06 01 03 00 00 00 04
Received: 00 01 00 00 00 0b 01 03 08 00 64 00 c8 01 2c 01 90
Registers: (100, 200, 300, 400)
```

Interactive TUI (read registers, toggle LED coils):

```bash
MB_HOST=192.168.1.113 python modbus_tls_tui.py
```


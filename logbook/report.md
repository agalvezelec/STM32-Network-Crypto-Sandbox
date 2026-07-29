---
title: Implementation Report
---

This report is actively modified as a logbook for various tests and experiments related to the project. Most of the content is appended sequentially, although some parts may have been edited retrospectively. 

The following graph shows -diachronically from left to right- the components that were tested individually. As of 25th June, the network stack is working both in bare-metal and within a FreeRTOS scheduler, as well as the CRYPT module for AES. **The next step is to implement the standard TLS encryption for TCP**. The goal is to securely transfer data between STM32 and the local network via an Ethernet connection. The content will be further distilled and structured in the final document.


![Development roadmap](development_roadmap.svg)




# Tue Dec 30 12:06:01 CET 2025


![STM32F407](img/STM32F407.jpg){width=50%}

![PHY. DP83848.](img/DP83848_2.jpg){width=50%}

![Network card: TP-Link UE300](img/tp-link-ue300.jpg){height=50%}

![Debugger ST-Link V2](img/STLINKClone.jpg){width=50%}


Hardware:

- ST-Link V2
- TP-Link UE300.
- STM32F407
- DP83848.


![First experiment](img/F407_PHY_20260225.jpg){width=50%}

![STM32CubeIDE Debugging LWIP](img/F407_PHY_DEBUG_2026-02-04_13-21-14.png)


- MAC, CRC, LLC
- [STM32 Ethernet #1 | Port Initialization + Ping Test | Beginner-Friendly Guide](https://www.youtube.com/watch?v=8r8w6mgSn1A)


# Wed Jan  7 20:14:11 CET 2026
## DP83848. STM32CubeMX. STM32F407ZET6
- Swapping pins: it works
- NVIC should be active in MAC RX
- Static IP (no DHCP):  192.168.7.2
- single call in main while:  MX_LWIP_Process();

## Linux
- Connect USB Ethernet interface and PHY

Assign IP, check link speed and ping

```bash
sudo ip addr add 192.168.7.1/24 dev enp0s20u1u4
sudo ethtool enp0s20u1u4
ping 192.168.7.2
```

Success: 

```bash
PING 192.168.7.2 (192.168.7.2) 56(84) bytes of data.
64 bytes from 192.168.7.2: icmp_seq=10 ttl=255 time=738 ms
64 bytes from 192.168.7.2: icmp_seq=11 ttl=255 time=0.532 ms
64 bytes from 192.168.7.2: icmp_seq=12 ttl=255 time=0.508 ms
```


# Wed Feb  4 11:18:16 CET 2026
We attempt to repeat the last ping command.

In the `ip` command `enp0s20u1u4` now becomes `enp0s20u2` when I insert the USB Ethernet interface:


```bash
ip -c a
sudo ip addr add 192.168.7.1/24 dev enp0s20u2
```


```bash
4: enp0s20u2: <BROADCAST,MULTICAST,UP,LOWER_UP> mtu 1500 qdisc fq_codel state UP group default qlen 1000
    link/ether ac:15:a2:af:c7:2e brd ff:ff:ff:ff:ff:ff
    altname enxac15a2afc72e
    inet 192.168.7.1/24 scope global enp0s20u2
       valid_lft forever preferred_lft forever
```

When the board is disconnected the link goes `DOWN`.




At first ping only worked after reset, but I am not sure if that was caused by a disconnected GND. Now after a while it responds to `ping 192.168.7.2`, but the timing seems to be erratic. The assigned IP address can be found in the root folder of the project using `grep -rE "\b([0-9]{1,3}\.){3}[0-9]{1,3}\b" $PWD`

```bash
ETH_test_DP83848.ioc:LWIP.GATEWAY_ADDRESS=192.168.007.001
ETH_test_DP83848.ioc:LWIP.IP_ADDRESS=192.168.007.002
ETH_test_DP83848.ioc:LWIP.NETMASK_ADDRESS=255.255.255.000
```

Waiting a while after powering the board gives:


```bash
$ ping 192.168.7.2
PING 192.168.7.2 (192.168.7.2) 56(84) bytes of data.
64 bytes from 192.168.7.2: icmp_seq=2 ttl=255 time=0.635 ms
64 bytes from 192.168.7.2: icmp_seq=6 ttl=255 time=0.623 ms
64 bytes from 192.168.7.2: icmp_seq=8 ttl=255 time=0.659 ms
64 bytes from 192.168.7.2: icmp_seq=30 ttl=255 time=0.747 ms
64 bytes from 192.168.7.2: icmp_seq=44 ttl=255 time=0.650 ms
64 bytes from 192.168.7.2: icmp_seq=56 ttl=255 time=0.738 ms
64 bytes from 192.168.7.2: icmp_seq=61 ttl=255 time=0.742 ms
64 bytes from 192.168.7.2: icmp_seq=67 ttl=255 time=255 ms
64 bytes from 192.168.7.2: icmp_seq=86 ttl=255 time=133 ms
64 bytes from 192.168.7.2: icmp_seq=90 ttl=255 time=0.698 ms
64 bytes from 192.168.7.2: icmp_seq=96 ttl=255 time=650 ms
64 bytes from 192.168.7.2: icmp_seq=102 ttl=255 time=0.671 ms
From 192.168.7.1 icmp_seq=105 Destination Host Unreachable
From 192.168.7.1 icmp_seq=106 Destination Host Unreachable
From 192.168.7.1 icmp_seq=107 Destination Host Unreachable
64 bytes from 192.168.7.2: icmp_seq=110 ttl=255 time=757 ms
64 bytes from 192.168.7.2: icmp_seq=111 ttl=255 time=0.365 ms
64 bytes from 192.168.7.2: icmp_seq=113 ttl=255 time=0.688 ms
```

In case we do not wait the output will be more erratic:

```bash
PING 192.168.7.2 (192.168.7.2) 56(84) bytes of data.
From 192.168.7.1 icmp_seq=1 Destination Host Unreachable
From 192.168.7.1 icmp_seq=25 Destination Host Unreachable
From 192.168.7.1 icmp_seq=26 Destination Host Unreachable
From 192.168.7.1 icmp_seq=27 Destination Host Unreachable
From 192.168.7.1 icmp_seq=29 Destination Host Unreachable
From 192.168.7.1 icmp_seq=30 Destination Host Unreachable
64 bytes from 192.168.7.2: icmp_seq=32 ttl=255 time=496 ms
64 bytes from 192.168.7.2: icmp_seq=38 ttl=255 time=0.700 ms
64 bytes from 192.168.7.2: icmp_seq=41 ttl=255 time=61.4 ms
From 192.168.7.1 icmp_seq=50 Destination Host Unreachable
From 192.168.7.1 icmp_seq=51 Destination Host Unreachable
From 192.168.7.1 icmp_seq=52 Destination Host Unreachable
64 bytes from 192.168.7.2: icmp_seq=55 ttl=255 time=190 ms
From 192.168.7.1 icmp_seq=64 Destination Host Unreachable
--- 192.168.7.2 ping statistics ---
140 packets transmitted, 9 received, +65 errors, 93.5714% packet loss, time 142321ms
rtt min/avg/max/mdev = 0.426/313.915/846.058/274.933 ms, pipe 4
```

Another try:

```bash
--- 192.168.7.2 ping statistics ---
58 packets transmitted, 3 received, +27 errors, 94.8276% packet loss, time 58380ms
rtt min/avg/max/mdev = 0.375/354.850/869.029/372.172 ms, pipe 4
```

Reducing packet size with `ping -s 4 192.168.7.2`

```bash
--- 192.168.7.2 ping statistics ---
69 packets transmitted, 3 received, +24 errors, 95.6522% packet loss, time 69642ms
pipe 4
```

A packet loss of 95%  is unacceptable. Something is not working properly.


I check the struct `heth` in LiveExpressions:

- `gState switches between: 16 and 64  
- `MMCRFCECR=0`
- `MMCRGUFCR=34`, slowly increasing  
- `ErrorCode=4`, slowly increasing 


Reducing ping frequency to 3 seconds with `ping -i 3 192.168.7.2`:

```bash
--- 192.168.7.2 ping statistics ---
41 packets transmitted, 5 received, +20 errors, 87.8049% packet loss, time 120334ms
rtt min/avg/max/mdev = 0.335/1438.609/2965.225/1195.108 ms, pipe 2
```

Reducing ping frequency to 5 seconds with `ping -i 3 192.168.7.2`:

```bash
--- 192.168.7.2 ping statistics ---
44 packets transmitted, 2 received, +33 errors, 95.4545% packet loss, time 216129ms
rtt min/avg/max/mdev = 387.171/513.092/639.013/125.921 ms

```


Increasing heap memory from 1600 to 10240 bytes in LwIP (`MEM_SIZE`) :

```bash
--- 192.168.7.2 ping statistics ---
81 packets transmitted, 8 received, +26 errors, 90.1235% packet loss, time 81946ms
rtt min/avg/max/mdev = 0.353/277.807/918.389/350.156 ms, pipe 4


--- 192.168.7.2 ping statistics ---
30 packets transmitted, 3 received, +11 errors, 90% packet loss, time 87285ms
rtt min/avg/max/mdev = 0.645/492.644/925.028/379.724 ms, pipe 2
```

Lowering link speed to 10M:

```bash
sudo ethtool -s enp0s20u2 speed 10 duplex full autoneg off
ping -i 3 192.168.7.2                                     
PING 192.168.7.2 (192.168.7.2) 56(84) bytes of data.
64 bytes from 192.168.7.2: icmp_seq=9 ttl=255 time=1.01 ms
64 bytes from 192.168.7.2: icmp_seq=10 ttl=255 time=1.09 ms
64 bytes from 192.168.7.2: icmp_seq=19 ttl=255 time=1.02 ms
--- 192.168.7.2 ping statistics ---
91 packets transmitted, 13 received, 85.7143% packet loss, time 270781ms
rtt min/avg/max/mdev = 0.980/1.065/1.188/0.053 ms
```

Powering the STLink V2 with external voltage source :

```bash
--- 192.168.7.2 ping statistics ---
72 packets transmitted, 10 received, 86.1111% packet loss, time 72676ms
rtt min/avg/max/mdev = 1.007/1.059/1.112/0.035 ms
```

Powering the modules with external power, to make STLink only work with data:


# Wed Feb 25 12:18:57 CET 2026
- Ping doesn't work today. Modifying  memory settings in `lwipopts.h` (higher PBUF size to reach MTU ) does nothing
- `#define MEM_SIZE 10240`
- `#define PBUF_POOL_SIZE 20`
- `#define PBUF_POOL_BUFSIZE 1528`
- `#define CHECKSUM_BY_HARDWARE 0`

- No errors detected in Live Expressions
- Debug mode with breaking point in `low_level_input`: pointer to pbuf `p` is always zero

tcpdump reveals some new info:

```bash
sudo tcpdump -i enp0s20u1 -n -e

tcpdump: verbose output suppressed, use -v[v]... for full protocol decode
listening on enp0s20u1, link-type EN10MB (Ethernet), snapshot length 262144 bytes
12:17:18.290074 00:80:e1:00:00:00 > ff:ff:ff:ff:ff:ff, ethertype ARP (0x0806), length 60: Request who-has 192.168.7.2 tell 192.168.7.2, length 46
12:17:18.536272 ac:15:a2:af:c7:2e > 33:33:00:00:00:02, ethertype IPv6 (0x86dd), length 62: fe80::4612:e4cc:dc79:654a > ff02::2: ICMP6, router solicitation, length 8
12:17:18.986378 00:80:e1:00:00:00 > ff:ff:ff:ff:ff:ff, ethertype ARP (0x0806), length 60: Request who-has 192.168.7.2 tell 192.168.7.2, length 46
12:17:19.483812 00:80:e1:00:00:00 > ff:ff:ff:ff:ff:ff, ethertype ARP (0x0806), length 60: Request who-has 192.168.7.2 tell 192.168.7.2, length 46
12:17:20.080776 00:80:e1:00:00:00 > ff:ff:ff:ff:ff:ff, ethertype ARP (0x0806), length 60: Request who-has 192.168.7.2 tell 192.168.7.2, length 46
12:17:20.578113 00:80:e1:00:00:00 > ff:ff:ff:ff:ff:ff, ethertype ARP (0x0806), length 60: Request who-has 192.168.7.2 tell 192.168.7.2, length 46
12:17:20.876298 00:80:e1:00:00:00 > ff:ff:ff:ff:ff:ff, ethertype ARP (0x0806), length 60: Request who-has 192.168.7.2 tell 192.168.7.2, length 46
12:17:21.023329 ac:15:a2:af:c7:2e > ff:ff:ff:ff:ff:ff, ethertype IPv4 (0x0800), length 323: 0.0.0.0.68 > 255.255.255.255.67: BOOTP/DHCP, Request from ac:15:a2:af:c7:2e, length 281
```

```bash
sudo ip addr flush dev enp0s20u1
sudo ip addr add 192.168.7.1/24 dev enp0s20u1
sudo ip link set enp0s20u1 up
```

```bash
61 packets transmitted, 6 received, 90.1639% packet loss, time 61355ms
rtt min/avg/max/mdev = 1.361/1.445/1.676/0.106 ms
```


Adding some blinking LED for debug at the end of `MX_LWIP_Process(void)`

```C
/* USER CODE BEGIN 4_3 */
  if (gnetif.flags & NETIF_FLAG_LINK_UP) {
	  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9, GPIO_PIN_SET);   // ON fijo si hay link
  } else {
	  HAL_GPIO_WritePin(GPIOF, GPIO_PIN_9, GPIO_PIN_RESET); // OFF si se cae
  }
  ```

  It blinks at the same rate of the green LED of the PHY.  

I asumme the high rate of packet drop is due to noise or bad connections. 


# Tue Mar 17 19:06:12 CET 2026

![Nucleo board STM32F439ZI](img/nucleo_board.jpg)


## Ping test on STM32F4ZI

Project: pingtest_01


```bash
sudo ip addr flush dev enp0s20u1
sudo ip addr add 192.168.7.1/24 dev enp0s20u1
sudo ip link set enp0s20u1 up
```

CubeMX:

- ETH: LAN8742, Polling mode
- MAC: 00:80:E1:00:00:01
- LWIP: DHCP Disabled
- IP Address: 192.168.007.009
- Submask: 255.255.255.000
- Gateway: 192.168.007.1

`main.c`:
```C
  while (1)
  {
	     MX_LWIP_Process();

  }
```


```bash
ping 192.168.7.9
PING 192.168.7.9 (192.168.7.9) 56(84) bytes of data.
64 bytes from 192.168.7.9: icmp_seq=1 ttl=255 time=0.708 ms
64 bytes from 192.168.7.9: icmp_seq=2 ttl=255 time=0.419 ms
64 bytes from 192.168.7.9: icmp_seq=3 ttl=255 time=0.356 ms
64 bytes from 192.168.7.9: icmp_seq=4 ttl=255 time=0.429 ms
64 bytes from 192.168.7.9: icmp_seq=5 ttl=255 time=0.436 ms
64 bytes from 192.168.7.9: icmp_seq=6 ttl=255 time=0.366 ms
64 bytes from 192.168.7.9: icmp_seq=7 ttl=255 time=0.418 ms
64 bytes from 192.168.7.9: icmp_seq=8 ttl=255 time=0.370 ms
^C
--- 192.168.7.9 ping statistics ---
8 packets transmitted, 8 received, 0% packet loss, time 7195ms
rtt min/avg/max/mdev = 0.356/0.437/0.708/0.106 ms
```


```bash
sudo tcpdump -i enp0s20u1
tcpdump: verbose output suppressed, use -v[v]... for full protocol decode
listening on enp0s20u1, link-type EN10MB (Ethernet), snapshot length 262144 bytes
19:17:53.844906 IP msi > 192.168.7.9: ICMP echo request, id 39024, seq 83, length 64
19:17:53.845260 IP 192.168.7.9 > msi: ICMP echo reply, id 39024, seq 83, length 64
19:17:54.868879 IP msi > 192.168.7.9: ICMP echo request, id 39024, seq 84, length 64
19:17:54.869287 IP 192.168.7.9 > msi: ICMP echo reply, id 39024, seq 84, length 64
19:17:55.892879 IP msi > 192.168.7.9: ICMP echo request, id 39024, seq 85, length 64
19:17:55.893277 IP 192.168.7.9 > msi: ICMP echo reply, id 39024, seq 85, length 64
19:17:56.916907 IP msi > 192.168.7.9: ICMP echo request, id 39024, seq 86, length 64
19:17:56.917255 IP 192.168.7.9 > msi: ICMP echo reply, id 39024, seq 86, length 64
19:17:57.941007 IP msi > 192.168.7.9: ICMP echo request, id 39024, seq 87, length 64
19:17:57.941451 IP 192.168.7.9 > msi: ICMP echo reply, id 39024, seq 87, length 64
19:17:58.964867 IP msi > 192.168.7.9: ICMP echo request, id 39024, seq 88, length 64
19:17:58.965264 IP 192.168.7.9 > msi: ICMP echo reply, id 39024, seq 88, length 64
19:17:59.988913 IP msi > 192.168.7.9: ICMP echo request, id 39024, seq 89, length 64
19:17:59.989320 IP 192.168.7.9 > msi: ICMP echo reply, id 39024, seq 89, length 64
19:18:01.012920 IP msi > 192.168.7.9: ICMP echo request, id 39024, seq 90, length 64
19:18:01.013263 IP 192.168.7.9 > msi: ICMP echo reply, id 39024, seq 90, length 64
^C
16 packets captured
16 packets received by filter
0 packets dropped by kernel
```

## UDP Message test (RAW API)
[LwIP: Raw/UDP](https://lwip.fandom.com/wiki/Raw/UDP)

RAW API does not require OS, but memory should be manually allocated

In this example we declare the apropiate pointers to structs and define `ip_addr_t` struct. After declarations a PCB (Protocol Control Block) is generated with `udp_new()`. We set the destination IP, allocate memory for the buffer, copy data to this buffer and send it. Then we free the buffer memory and remove the PCB. 


LwIP uses packet buffers (`pbuf`) to send data. `PBUF_TRANSPORT` allocates headers and `PBUF_RAM` indicates that this data structure will be created on RAM.

`udp_sendto` packs the `pbuf`, adds the destiny port to the head and calls the IP layer to handle it.

includes: `udp.h`, `string.h`

```C
void Send_UDP_Message(void) {
    struct udp_pcb *upcb;
    struct pbuf *p;
    char msg[] = "Hello from Nucleo F439ZI!\n";
    ip_addr_t DestIP; // Definition: reserves stack memory (few bytes), no need to use a pointer for dynamic memory allocation

    /* 1. Create a new UDP control block */
    upcb = udp_new();

    if (upcb != NULL) {
        /* 2. Set the Destination IP (Your PC's IP) */
        IP4_ADDR(&DestIP, 192, 168, 7, 1); //Initialization: Macro that initializes the  DestIP struct

        /* 3. Allocate a buffer for the message */
        p = pbuf_alloc(PBUF_TRANSPORT, strlen(msg), PBUF_RAM);

        if (p != NULL) {
            /* 4. Copy data into the buffer and send */
            memcpy(p->payload, msg, strlen(msg));
            udp_sendto(upcb, p, &DestIP, 12345); // Port 12345

            /* 5. Free the buffer (CRITICAL to avoid memory leaks) */
            pbuf_free(p);
        }
        udp_remove(upcb); // Remove the PCB if you aren't reusing it
    }
}
```


Main loop:

```C
  while (1)
  {

	     MX_LWIP_Process();
	     /* Send data once every 1000ms (1 second) */
	         if (HAL_GetTick() - last_send_time >= 1000)
	         {
	             Send_UDP_Message();
	             last_send_time = HAL_GetTick();
	         }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
```

Using `nc` (netcat) we verify the  message reception in the host machine.


```bash
nc -u -k -l  12345
```

- `-u`: UDP mode
- `-k`: keep open (receiving multiple messages)
- `-l 12345`: listen in an arbitrary unprivileged port (checked  with `ss -ulpn | grep 12345`)

We receive every second: `Hello from Nucleo F439ZI!`



# Wed Apr 22 13:35:11 CEST 2026
## SWO
Modify `syscalls.c`:

-  `_write()` : calls custom `SWO_SendChar()`
- `SWO_SendChar()`:  writes iteratively chars to the ITM register
- The ITM register is available after including: `#include "main.h"`


```C
void SWO_SendChar(uint8_t ch) {
    /* Verify  ITM and port 0 */
    if (((ITM->TCR & ITM_TCR_ITMENA_Msk) != 0UL) &&
        ((ITM->TER & 1UL) != 0UL))
    {
        /* Wait for the port */
        while (ITM->PORT[0].u32 == 0UL) {
            __NOP();
        }
        /* Send data */
        ITM->PORT[0].u8 = (uint8_t)ch;
    }
}


__attribute__((weak)) int _write(int file, char *ptr, int len)
{
  int DataIdx;
  for (DataIdx = 0; DataIdx < len; DataIdx++)
  {
    // __io_putchar(*ptr++); 
	  SWO_SendChar(*ptr++);    
  }
  return len;
}





```


This is also valid:

```C
__attribute__((weak)) int _write(int file, char *ptr, int len)
{
    int DataIdx;

    for (DataIdx = 0; DataIdx < len; DataIdx++)
    {
        // Enviar cada carácter por el puerto SWO/ITM
        ITM_SendChar(*ptr++);
    }
    return len;
}
```







`main.c`: 

- `#include <stdio.h>`
- `printf()` now calls internally our modified `_write()` in `syscalls.c`

How to import the appropiate headers? Show the dependency tree:

- Use `-H` flag in `gcc`  
- `cinclude2dot --include Core/Inc,Drivers/STM32F4xx_HAL_Driver/Inc,Drivers/CMSIS/Device/ST/STM32F4xx/Include,Drivers/CMSIS/Include --exclude Debug  --quotetypes quote > dependency_graph.dot`


## CRYPT
After setting up SWO debugging and the CRYPT peripheral:



![STM32CubeMX. Configuring CRYPT peripheral](img/CRYPT_CUBEMX.png)





- AES block size: 128 bits
- Our text buffer: `uint8_t` for every character
- Buffer array size: 16 (8-bit x 16 = 128-bit)


```C

// Buffers of 128 bits (AES)
// 8*16=128  -> 128/32 = 4 words of 32-bit per buffer
uint8_t plaintext[16]  = "Hello AES World!"; //Size is exactly 16 characters
uint8_t ciphertext[16] = {0};
uint8_t decrypted[16]  = {0};

if (HAL_CRYP_Encrypt(&hcryp, (uint32_t *)plaintext, 4, (uint32_t *)ciphertext, 1000) != HAL_OK)
    {
        Error_Handler();
    }

    //  Decrypt
    // Result should be "Hello AES World!"
    if (HAL_CRYP_Decrypt(&hcryp, (uint32_t *)ciphertext, 4, (uint32_t *)decrypted, 1000) != HAL_OK)
    {
        Error_Handler();
    }
    printf("Plaintext: %s\n",plaintext);
    printf("Ciphertext: %s\n",ciphertext);
    printf("Decrypted text: %s\n",decrypted);

```

`stm32f4xx_hal_cryp.c`:

```C
/**
  * @brief  Encryption mode.
  * @param  hcryp: pointer to a CRYP_HandleTypeDef structure that contains
  *         the configuration information for CRYP module
  * @param  Input: Pointer to the input buffer (plaintext)
  * @param  Size: Length of the plaintext buffer in word.
  * @param  Output: Pointer to the output buffer(ciphertext)
  * @param  Timeout: Specify Timeout value
  * @retval HAL status
  */
HAL_StatusTypeDef HAL_CRYP_Encrypt(CRYP_HandleTypeDef *hcryp, uint32_t *Input, uint16_t Size, uint32_t *Output,
                                   uint32_t Timeout)
```

The SWV ITM Data Console outputs:

```bash
SWV ITM Data Console - ITM Port: 0
Plaintext: Hello AES World!
Ciphertext: J¢W$èüîIíóY&Hello AES World!~jÒO
g
Decrypted text: Hello AES World!~jÒOg
```

The plaintext can be identified in the ciphertext and there are encoding issues in the output (non-ASCII). Solution: force buffer alignment in memory and print hexadecimal values.


```C
__ALIGN_BEGIN uint8_t plaintext[16] __ALIGN_END  = "Hello AES World!";
__ALIGN_BEGIN uint8_t ciphertext[16] __ALIGN_END = {0};
__ALIGN_BEGIN uint8_t decrypted[16] __ALIGN_END  = {0};

    printf("Plaintext (HEX) : ");
    for(int i = 0; i < 16; i++) {
        printf("%02X ", plaintext[i]);
    }
    printf("\n");

    printf("Ciphertext (HEX): ");
    for(int i = 0; i < 16; i++) {
        printf("%02X ", ciphertext[i]);
    }
    printf("\n");

    printf("Decrypted (HEX) : ");
    for(int i = 0; i < 16; i++) {
        printf("%02X ", decrypted[i]);
    }
    printf("\n");

```


```bash
SWV ITM Data Console - ITM Port: 0
Plaintext (HEX) : 48 65 6C 6C 6F 20 41 45 53 20 57 6F 72 6C 64 21 
Ciphertext (HEX): 4A A2 88 57 24 E8 FC EE 49 ED 90 03 F3 03 59 26 
Decrypted (HEX) : 48 65 6C 6C 6F 20 41 45 53 20 57 6F 72 6C 64 21 
```

Check the ciphertext generation with `openssl`. The ciphertext is not the same as the one generated by the MCU:


```bash
echo "48656C6C6F2041455320576F726C6421" | xxd -r -p | openssl enc  -aes-128-ecb -K 00000000000000000000000000000000 -nopad |xxd        
```

`00000000: f7c8 e4ae c4c4 ef8e 1a62 2806 463b 9f30  .........b(.F;.0`


There is a problem of memory aligment (Little Endian). Modify `hcryp.Init.DataType = CRYP_DATATYPE_32B;` to `8B`. The ciphertext will change in the MCU:

```bash
SWV ITM Data Console - ITM Port: 0
laintext (HEX) : 48 65 6C 6C 6F 20 41 45 53 20 57 6F 72 6C 64 21 
Ciphertext (HEX): F7 C8 E4 AE C4 C4 EF 8E 1A 62 28 06 46 3B 9F 30 
Decrypted (HEX) : 48 65 6C 6C 6F 20 41 45 53 20 57 6F 72 6C 64 21 
```


After modifying the datatype in HAL, the MCU outputs the same ciphertext as `openssl` :

```bash
echo -n 'Hello AES World!' | openssl enc -aes-128-ecb -K 00000000000000000000000000000000 -nopad | xxd -g 1
```

`00000000: f7 c8 e4 ae c4 c4 ef 8e 1a 62 28 06 46 3b 9f 30  .........b(.F;.0`

The plaintext size is exactly 16 characters, so qe can use `-nopad`. Otherwise it would throw this error: 

```bash
bad encrypt
80EB80EAD07F0000:error:1C80006B:Provider routines:ossl_cipher_generic_block_final:wrong final block length:providers/implementations/ciphers/ciphercommon.c:945:
```



Decryption with `openssl`:

```bash
  echo -n 'Hello AES World!' | \  
  openssl enc -aes-128-ecb -K 00000000000000000000000000000000 -nopad | \
  openssl enc -d -aes-128-ecb -K 00000000000000000000000000000000 -nopad | \
  xxd

# echo -n omits the linebreak character '\n'
```

`00000000: 4865 6c6c 6f20 4145 5320 576f 726c 6421  Hello AES World!`



- The CRYPT module of STM32F439ZI is properly working
- Encryption in the MCU can be debbuged with the ITM console (SWO is required)
- The Endianess of the data can be dealt with HAL options
- The results for AES-ECB have been checked with `openssl` 


# Mon Apr 27 12:49:32 CEST 2026
## TCP Raw API in Polling Mode.
[LwIP Application Developers Manual Raw/TCP](https://lwip.fandom.com/wiki/Raw/TCP)


CubeMX:

    - ETH: RX Mode in Polling Mode 
    - PHY: A node indicates that this should be configured in LwIP
    - HClock: 180 MHz
    - LwIP: static IP (no DHCP), ICMP enabled

![ETH configuration. STM32CubeMX.](img/ETH_PHY_0.jpg)





PHY should be specified in LwIP. Even though we get a build error:


```
../LWIP/Target/ethernetif.c:31:10: fatal error: lan8742.h: No such file or directory
```
Fix:

- Go to `Properties -> C/C++ Build -> Settings -> Include paths.`
- Add line:  `"${workspace_loc:/${ProjName}/Drivers/BSP/Components/lan8742}"`

The following code snippet in C declares a pointer to the Protocol Control Block for the TCP stack, initializes counter variables and a array of chars for the message that will be periodically sent over TCP. The function prototypes of `tcp_client_connected`, `tcp_client_recv`, `tcp_client_connect` are also included out of the main function. To add a counter to the string we use `sprintf` or `snprintf`.


`main.c`:

```C
/* USER CODE BEGIN Includes */
#include "lwip/tcp.h"
#include <string.h> // Required to modify the message string with a numeric counter.
/* USER CODE END Includes */
/* USER CODE BEGIN PV */
struct tcp_pcb *client_pcb;
uint32_t last_tcp_send = 0;
char msg_periodic[50];
int cnt=0;
/* USER CODE END PV */
/* USER CODE BEGIN PFP */
err_t tcp_client_connected(void *arg, struct tcp_pcb *tpcb, err_t err);
err_t tcp_client_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err);
void tcp_client_connect(void);
/* USER CODE END PFP */
  /* USER CODE BEGIN 2 */
  tcp_client_connect(); // Try to connect after all peripherals are initialized
  /* USER CODE END 2 */
/* USER CODE BEGIN WHILE */
  while (1)
  {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  MX_LWIP_Process(); // Keep the network stack alive

	  if (HAL_GetTick() - last_tcp_send >= 2000) { // Wait 2000 ms
	  	      last_tcp_send = HAL_GetTick();

	  	      // Check if PCB is NULL or CLOSED
	  	      if (client_pcb == NULL || client_pcb->state == CLOSED) {
	  	          // Try to reconnect
	  	          tcp_client_connect();
	  	      }
	  	      // Check if PCB connection is  ESTABLISHED
	  	      else if (client_pcb->state == ESTABLISHED) {
                  // This message will be sent every 2000 ms showing an incremental counter.
	  	          int len = snprintf(msg_periodic, sizeof(msg_periodic), "STM32F439ZI. Message:%d\n", cnt);
                    // Write periodic message to the pool
	  	          err_t err = tcp_write(client_pcb, msg_periodic, len, TCP_WRITE_FLAG_COPY);

	  	          if (err == ERR_OK) {
                        // Process the PCB 
	  	              tcp_output(client_pcb);
	  	              cnt++;
	  	          }
	  	      }
	  	  }

  }
  /* USER CODE END 3 */




```

The `main()` function calls these custom functions:

```C
void tcp_client_connect(void) {
    client_pcb = tcp_new(); // struct tcp_pcb *client_pcb
    if (client_pcb != NULL) {
        ip_addr_t DestIP;
        IP4_ADDR(&DestIP, 192, 168, 7, 1); // Destination IP 
        tcp_connect(client_pcb, &DestIP, 12345, tcp_client_connected); // 12345 is the destination TCP port
    }
}

// After connecting to the host this will be executed
err_t tcp_client_connected(void *arg, struct tcp_pcb *tpcb, err_t err) {
    if (err == ERR_OK) {
        // Configure callback to receive data
        tcp_recv(tpcb, tcp_client_recv);

        char *msg = "Conectado desde STM32!\n";
        tcp_write(tpcb, msg, strlen(msg), TCP_WRITE_FLAG_COPY);
        tcp_output(tpcb); // tcp_output is part of LwIP lib
    }
    return ERR_OK;
}

// Receiving data from host
err_t tcp_client_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    if (p != NULL) {
        tcp_recved(tpcb, p->tot_len); 
        pbuf_free(p); 
    } else {
        // if p is NULL, the host closed the connection
        tcp_close(tpcb);
    }
    return ERR_OK;
}
```

LwIP built-in functions are: 

- tcp_connect
- tcp_write
- tcp_close
- tcp_output
- tcp_recved
- pbuf_free











Successful build. Before flashing to the MCU a basic Python server is deployed:

`tcp_server_v1.py`:

```python
import socket
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.bind(('0.0.0.0', 12345))
s.listen(1)
print("Esperando al STM32...")
conn, addr = s.accept()
print(f"¡Conectado por {addr}!")
while True:
    data = conn.recv(1024)
    if not data: break
    print(f"Recibido: {data.decode()}")
```


Now it compiles and reponds to ping. TCP only sends the first message. `tcpdump` logs show: `[S] [S.] [P.]`. The presence of SYN, SYN-ACK and ACK confirms the Three-way handshake. Problem: recurrent ACK requests from the MCU. The periodic messages after the first connection were in one session received, but as the server was killed the data pipeline was not fully restablished.

The problem was the Python server. It was not reseting the connection properly.


`tcp_server_v2.py`:

```python
import socket
from datetime import datetime

def start_server():
    host = '0.0.0.0'  # Listen on all interfaces
    port = 12345      # Create the TCP/IP socket
    
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    # Reuse the port if closed unexpectedly
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    
    try:
        s.bind((host, port))
        s.listen(5)
        print(f"[{datetime.now().strftime('%H:%M:%S')}] Server started on port {port}")
        print("Waiting for STM32 connection...")
        
        while True:
            try:
                conn, addr = s.accept()
                print(f"\n[{datetime.now().strftime('%H:%M:%S')}] Connected by {addr}!")
                
                with conn:
                    while True:
                        data = conn.recv(1024)
                        if not data:
                            print(f"[{datetime.now().strftime('%H:%M:%S')}] Client closed the connection.")
                            break
                        
                        timestamp = datetime.now().strftime('%H:%M:%S.%f')[:-3]
                        # Try to decode, if it fails, display raw bytes
                        try:
                            msg = data.decode('utf-8').strip()
                        except UnicodeDecodeError:
                            msg = f"Bytes: {data.hex()}"
                        
                        print(f"[{timestamp}] Received: {msg}")
            
            except ConnectionResetError:
                print(f"[{datetime.now().strftime('%H:%M:%S')}] Error: Connection reset (the STM32 has reset).")
            except Exception as e:
                print(f"[{datetime.now().strftime('%H:%M:%S')}] Unexpected error: {e}")
                
            print("Waiting for new connection...")
            
    except Exception as e:
        print(f"Could not start the server: {e}")
    finally:
        s.close()

if __name__ == "__main__":
    start_server()
```





tcpdump flags:

- [S]: Start connection
- [S.]: SYN-ACK Packet
- [R]: reset connection
- [P]: push data
- [F]: Finish Connection
- [.]: no flag set






```bash
listening on enp0s20u1, link-type EN10MB (Ethernet), snapshot length 262144 bytes
14:26:30.765917 IP 192.168.7.10.52502 > msi.italk: Flags [P.], seq 8316:8339, ack 2722426373, win 2144, length 23
14:26:30.765948 IP msi.italk > 192.168.7.10.52502: Flags [.], ack 23, win 64056, length 0
14:26:32.732745 IP 192.168.7.10.52502 > msi.italk: Flags [P.], seq 23:46, ack 1, win 2144, length 23
14:26:32.732787 IP msi.italk > 192.168.7.10.52502: Flags [.], ack 46, win 64056, length 0
14:26:34.699539 IP 192.168.7.10.52502 > msi.italk: Flags [P.], seq 46:69, ack 1, win 2144, length 23
14:26:34.699577 IP msi.italk > 192.168.7.10.52502: Flags [.], ack 69, win 64056, length 0
14:26:36.665181 IP 192.168.7.10.52502 > msi.italk: Flags [P.], seq 69:92, ack 1, win 2144, length 23
14:26:36.665220 IP msi.italk > 192.168.7.10.52502: Flags [.], ack 92, win 64056, length 0
14:26:38.630721 IP 192.168.7.10.52502 > msi.italk: Flags [P.], seq 92:116, ack 1, win 2144, length 24
14:26:38.630755 IP msi.italk > 192.168.7.10.52502: Flags [.], ack 116, win 64056, length 0
14:26:40.596598 IP 192.168.7.10.52502 > msi.italk: Flags [P.], seq 116:140, ack 1, win 2144, length 24
14:26:40.596633 IP msi.italk > 192.168.7.10.52502: Flags [.], ack 140, win 64056, length 0
14:26:42.562950 IP 192.168.7.10.52502 > msi.italk: Flags [P.], seq 140:164, ack 1, win 2144, length 24
14:26:42.562985 IP msi.italk > 192.168.7.10.52502: Flags [.], ack 164, win 64056, length 0
14:26:43.442845 IP msi.italk > 192.168.7.10.52502: Flags [F.], seq 1, ack 164, win 64056, length 0
14:26:43.443172 IP 192.168.7.10.52502 > msi.italk: Flags [F.], seq 164, ack 2, win 2143, length 0
14:26:43.443211 IP msi.italk > 192.168.7.10.52502: Flags [.], ack 165, win 64056, length 0
14:26:44.529384 IP 192.168.7.10.52503 > msi.italk: Flags [S], seq 8249, win 2144, options [mss 536], length 0
14:26:44.529422 IP msi.italk > 192.168.7.10.52503: Flags [R.], seq 0, ack 8250, win 0, length 0
14:26:46.495689 IP 192.168.7.10.52504 > msi.italk: Flags [S], seq 8344, win 2144, options [mss 536], length 0
14:26:46.495728 IP msi.italk > 192.168.7.10.52504: Flags [R.], seq 0, ack 8345, win 0, length 0
```

# Tue Jun 16 12:39:10 CEST 2026
## LW_RTOS_v1
We set the peripherals in default mode in the dialog box of STM32CubeIDE (this activates GPIO)

After some research about good practices in network security, I concluded that the custom encryption should be only used at the application level, leaving the transport layer security to MbedTLS, a industry standard.

In the Nucleo board the handshake of the TLS protocol cannot be accelerated with hardware (it lacks RSA module). This initial stage would be blocking the CPU for a couple of seconds. After key exchange the messages are symmetrically encrypted (AES). An approach to solve this bottleneck during the asymmetric key exchange  is implementing an scheduler, or in other words: RTOS. 



![Some middleware combinations are grayed out](img/Middleware_greyedout.png)

- Grayed out: LwIP->RAW + MBEDTLS
- Available without network stack:  MBEDTLS+ FreeRTOS 
- Available: LwIP->Sockets/Netconn + MBEDTLS+ FreeRTOS

Bug:  `MX_LWIP_Init();` duplicated in defaultTask. This created a conflict in NVIC with the ETH IRQ


# Wed Jun 17 13:40:16 CEST 2026
## LW_RTOS_v1
When RTOS is enabled, `NO_SYS=0` is set automatically for LWIP. `LWIP_SOCKET`, `LWIP_NETCONN` are set to `1`: this make both APIs available. STM32CubeMX splits LWIP code into two directories: `LWIP` and `Middlewares/Third Party`. The latter should not be modified for maintanability reasons.

- We increase the heap memory size of LWIP to 16 KB (STM32F439ZI has at least 256 KB of SRAM): `MEM_SIZE: 16384 bytes`
- For debugging purposes the on-board LED at PB0 will be toggled.
- Let's try to modularize more the code with this option:

![Code Generator](img/Code_generator.jpg)


Now  `main.c` is smaller, the peripheral initialization functions are modularized into separate files and the FreeRTOS tasks are managed in `freertos.c`:

```c
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include <string.h>
#include <stdio.h>
/* USER CODE END Includes */
```

```c
void StartDefaultTask(void *argument)
{


  /* USER CODE BEGIN StartDefaultTask */
	MX_LWIP_Init();
	for(;;)
	  {
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
	osDelay(500);
	  }

  /* USER CODE END StartDefaultTask */
}
```
The `main` function initializes the system and delegates execution flow to the scheduler, leaving an empty `while` loop as a fallback:

```c
int main(void)
{
  HAL_Init();
  SystemClock_Config();
  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART3_UART_Init();
  MX_USB_OTG_FS_PCD_Init();
  /* Init scheduler */
  osKernelInitialize();  /* Call init function for freertos objects (in cmsis_os2.c) */
  MX_FREERTOS_Init();
  /* Start scheduler */
  osKernelStart();
  while (1)
  {

  }
}
```

Success. The LED at PB0 blinks and ping works:

```bash
ping 192.168.7.2
PING 192.168.7.2 (192.168.7.2) 56(84) bytes of data.
64 bytes from 192.168.7.2: icmp_seq=1 ttl=255 time=0.827 ms
64 bytes from 192.168.7.2: icmp_seq=2 ttl=255 time=0.454 ms
64 bytes from 192.168.7.2: icmp_seq=3 ttl=255 time=0.532 ms
^C
--- 192.168.7.2 ping statistics ---
3 packets transmitted, 3 received, 0% packet loss, time 2032ms
rtt min/avg/max/mdev = 0.454/0.604/0.827/0.160 ms
```

Note that the function `MX_LWIP_Init();` is called from within a FreeRTOS task. This initialization function spawns background tasks to handle the network stack. For this application, only the ICMP protocol is utilized, bypassing the need for network sockets. 



# Thu Jun 18 12:39:59 CEST 2026
## LW_RTOS_v1 (BSD sockets)

In this session a TCP client will be integrated in the previous configuration using BSD sockets. 

First the task is defined in `freertos.c`:

```c
void tcp_client_task(void *argument) {
    struct sockaddr_in server_addr;
    int sock;
    int send_result;

    printf("TCP client task started\n");

    for(;;) {
        // Create socket
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            printf("Error: socket()\n");
            osDelay(5000);
            continue;
        }

        // Configure server
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(12345);
        inet_pton(AF_INET, "192.168.7.1", &server_addr.sin_addr);

        // Attempt to connect
        if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == 0) {
            printf("Connected\n");

            // Send message
            const char *request = "Hello from STM32\nClient: 192.168.7.2\n";
            send_result = send(sock, request, strlen(request), 0);

            if (send_result > 0) {
                printf("Message sent (%d bytes)\n", send_result);
            }

            // IMPORTANT! Close the socket immediately after sending
            // Do not wait for response
            close(sock);
            printf("Socket closed\n");

        } else {
            printf("Error: connect()\n");
            close(sock);
        }

        // Blink LED while waiting
        for(int i = 0; i < 10; i++) {
            HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
            osDelay(1000);
        }
    }
}
```

This task should be initialized within `void MX_FREERTOS_Init(void)`. The stack size is increased to 4096:

```C
  /* USER CODE BEGIN Init */
	 const osThreadAttr_t tcp_client_task_attr = {
	        .name = "tcp_client_task",
	        .stack_size = 4096,
	        .priority = osPriorityNormal,
	    };
	    osThreadNew(tcp_client_task, NULL, &tcp_client_task_attr);
  /* USER CODE END Init */
  ```

Success: 

```bash
[12:38:11] Connected by ('192.168.7.2', 52432)!
[12:38:11.390] Received: Hello from STM32
Client: 192.168.7.2
[12:38:11] Client closed the connection.
Waiting for new connection...

[12:38:21] Connected by ('192.168.7.2', 52433)!
[12:38:21.391] Received: Hello from STM32
Client: 192.168.7.2
[12:38:21] Client closed the connection.
Waiting for new connection...
```

```bash
12:38:11.389845 ARP, Request who-has msi tell 192.168.7.2, length 46
12:38:11.389875 ARP, Reply msi is-at ac:15:a2:af:c7:2e (oui Unknown), length 28
12:38:11.390220 IP 192.168.7.2.52432 > msi.italk: Flags [S], seq 6509, win 2144, options [mss 536], length 0
12:38:11.390268 IP msi.italk > 192.168.7.2.52432: Flags [S.], seq 3442693502, ack 6510, win 64240, options [mss 1460], length 0
12:38:11.390668 IP 192.168.7.2.52432 > msi.italk: Flags [.], ack 1, win 2144, length 0
12:38:11.390900 IP 192.168.7.2.52432 > msi.italk: Flags [P.], seq 1:38, ack 1, win 2144, length 37
12:38:11.390900 IP 192.168.7.2.52432 > msi.italk: Flags [F.], seq 38, ack 1, win 2144, length 0
12:38:11.390946 IP msi.italk > 192.168.7.2.52432: Flags [.], ack 38, win 64203, length 0
12:38:11.391084 IP msi.italk > 192.168.7.2.52432: Flags [F.], seq 1, ack 39, win 64202, length 0
12:38:11.391494 IP 192.168.7.2.52432 > msi.italk: Flags [.], ack 2, win 2143, length 0
12:38:16.399754 ARP, Request who-has 192.168.7.2 tell msi, length 28
12:38:16.400168 ARP, Reply 192.168.7.2 is-at 00:80:e1:00:00:00 (oui Unknown), length 46
12:38:21.390975 IP 192.168.7.2.52433 > msi.italk: Flags [S], seq 6529, win 2144, options [mss 536], length 0
12:38:21.391038 IP msi.italk > 192.168.7.2.52433: Flags [S.], seq 38096514, ack 6530, win 64240, options [mss 1460], length 0
12:38:21.391455 IP 192.168.7.2.52433 > msi.italk: Flags [.], ack 1, win 2144, length 0
12:38:21.391456 IP 192.168.7.2.52433 > msi.italk: Flags [P.], seq 1:38, ack 1, win 2144, length 37
12:38:21.391522 IP msi.italk > 192.168.7.2.52433: Flags [.], ack 38, win 64203, length 0
12:38:21.391683 IP 192.168.7.2.52433 > msi.italk: Flags [F.], seq 38, ack 1, win 2144, length 0
12:38:21.391828 IP msi.italk > 192.168.7.2.52433: Flags [F.], seq 1, ack 39, win 64202, length 0
12:38:21.392301 IP 192.168.7.2.52433 > msi.italk: Flags [.], ack 2, win 2143, length 0
12:38:24.574598 IP msi.39607 > 239.255.255.250.ssdp: UDP, length 168
12:38:25.574857 IP msi.39607 > 239.255.255.250.ssdp: UDP, length 168
12:38:26.575956 IP msi.39607 > 239.255.255.250.ssdp: UDP, length 168
12:38:27.576531 IP msi.39607 > 239.255.255.250.ssdp: UDP, length 16
```

## Debuging FreeRTOS

![Debug options for FreeRTOS](img/rtos_debug_config.jpg)


The tasks can be shown after selecting this view in the window section:


![Debug options for FreeRTOS](img/rtos_debug_window_1.png)


Tutorial: [How to enable FreeRTOS™ Run Time and Stack Usage view](https://community.st.com/stm32-mcus-60/how-to-enable-freertos-run-time-and-stack-usage-view-126326)

- `Trace Asynchronous Sw` is set in `SYS`
- The queue and semaphore should be previously initialized from CubeMX with static memory allocation (buffers). 
- An additional timer `TIM11`, ticking faster than `SYSTICK` is configured to meassure runtime

We got this monitorization panel while pinging the board from the PC:

![FreeRTOS task list](img/rtos_debug_runtime_v2.jpg)

- The runtime of the idle task is greater than 99%, which indicates low overhead during the processing of the ICMP packets.
- The task asociated with the ethernet interface has low stack memory available (number of 32-bit words), which could lead to overflow.  




After incrementing the stack size from 350 to 512 words in `ethernetif.c` the monitor shows:

`#define INTERFACE_THREAD_STACK_SIZE ( 512 )`


![FreeRTOS task list](img/rtos_debug_runtime_v3.jpg)

The stack for the ethernet interface task has 132 words of allocated memory left before overflowing.


# Wed Jul 22 13:45:29 CEST 2026
## LW_RTOS_TLS_v1 (BSD sockets)
To avoid conflicts with SysTick, we set the timebase source to `TIM1`

The peripheral configuration in CubeMX is similar to the previous project but this time the middleware module `MBEDTLS` is enabled, which needs a source of entropy such as the `RNG` peripheral.

![CubeMX config](img/MBEDTS_cubemx.jpg)


- FreeRTOS `TOTAL_HEAP_SIZE`: 65536 bytes (64 KB)
    - defaultTask: normal priority , 1024 stack size
    - tlsTask: normal priority , 2048 stack size

- LWIP HEAP memory size: 16384 bytes (16 KB)


After generating the code, the compiler throws this error:

```bash
../MBEDTLS/Target/custom_rng.c: In function 'mbedtls_hardware_poll':
../MBEDTLS/Target/custom_rng.c:36:4: error: #error "please complete this function mbedtls_hardware_poll with your own code";
   36 |   #error "please complete this function mbedtls_hardware_poll with your own code";
      |    ^~~~~
make: *** [MBEDTLS/Target/subdir.mk:19: MBEDTLS/Target/custom_rng.o] Error 1
make: *** Waiting for unfinished jobs....
"make -j4 all" terminated with exit code 2. Build might be incomplete.

14:01:50 Build Failed. 3 errors, 0 warnings. (took 18s.600ms)
```


This function should be modified on `MBEDTS > Target > custom_rng.c` in order to enable hardware acceleration:

```C
int mbedtls_hardware_poll( void *Data, unsigned char *Output, size_t Len, size_t *oLen )
{
/* USER CODE BEGIN custom_rng */
  #error "please complete this function mbedtls_hardware_poll with your own code";
  return -1;
/* USER CODE END custom_rng */
}
```

```C

int mbedtls_hardware_poll( void *Data, unsigned char *Output, size_t Len, size_t *oLen )
{
/* USER CODE BEGIN custom_rng */
extern RNG_HandleTypeDef hrng;
	uint32_t random_number = 0;
	  size_t generated = 0;

	  // Fill the buffer iteratively with 32-bit (4 bytes)
	  while (generated < Len) {
	      if (HAL_RNG_GenerateRandomNumber(&hrng, &random_number) != HAL_OK) {
	          return -1; // Error  if condition fails
	      }

	      size_t copy_len = (Len - generated > 4) ? 4 : (Len - generated);
	      memcpy(Output + generated, &random_number, copy_len);
	      generated += copy_len;
	  }

	  *oLen = Len;
	  return 0;
/* USER CODE END custom_rng */
}
```

We get another error, but it compiled anyway:


```bash
(.text._gettimeofday_r+0xe): warning: _gettimeofday is not implemented and will always fail
/usr/local/STMicroelectronics/stm32cubeide_2.0.0/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.13.3.rel1.linux64_1.0.100.202509120712/tools/bin/../lib/gcc/arm-none-eabi/13.3.1/../../../../arm-none-eabi/bin/ld: /usr/local/STMicroelectronics/stm32cubeide_2.0.0/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.13.3.rel1.linux64_1.0.100.202509120712/tools/bin/../lib/gcc/arm-none-eabi/13.3.1/../../../../arm-none-eabi/lib/thumb/v7e-m+fp/hard/libc_nano.a(libc_a-gettimeofdayr.o): note: the message above does not take linker garbage collection into account
Finished building target: LW_RTOS_TLS_v1.elf
 
arm-none-eabi-size  LW_RTOS_TLS_v1.elf 
arm-none-eabi-objdump -h -S LW_RTOS_TLS_v1.elf  > "LW_RTOS_TLS_v1.list"
   text	   data	    bss	    dec	    hex	filename
  25268	     16	  37968	  63252	   f714	LW_RTOS_TLS_v1.elf
Finished building: default.size.stdout
 
Finished building: LW_RTOS_TLS_v1.list
 

14:09:31 Build Failed. 1 errors, 1 warnings. (took 3s.839ms)
```


During tests `MX_LWIP_Init()` was working fine in the default task: on-board LED was blinking and the board answered ICMP requests.  But the secondary task (creating a TCP socket) was failing due to a race condition. After adding a delay before the socket creation the problemm (malloc) disappeared. It was a conflict between the network stack and `MBEDTLS`



```C
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "mbedtls/ssl.h"
#include "mbedtls/ctr_drbg.h"
#include "mbedtls/entropy.h"
#include "mbedtls/error.h"

#include <stdio.h>
#include <string.h>

#include "lwip/sockets.h"
#include "lwip/inet.h"
#include "lwip/errno.h"
/* USER CODE END Includes */


void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
	MX_LWIP_Init();
  /* Infinite loop */
  for(;;)
  {
	  HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
	  osDelay(500);
  }
  /* USER CODE END StartDefaultTask */
}


/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */

    // Give a break to LwIP in StartDefaultTask
    osDelay(3000);

    int sock;
    struct sockaddr_in addr;

    mbedtls_ssl_context ssl;
    mbedtls_ssl_config conf;
    mbedtls_entropy_context entropy;
    mbedtls_ctr_drbg_context ctr_drbg;

    const char *pers = "stm32_tls";

    printf("TLS TCP TEST START\r\n");

    mbedtls_ssl_init(&ssl);
    mbedtls_ssl_config_init(&conf);
    mbedtls_entropy_init(&entropy);
    mbedtls_ctr_drbg_init(&ctr_drbg); //context for PRNG based on CTR_DRBG counter (NIST)

    if (mbedtls_ctr_drbg_seed(&ctr_drbg,
                              mbedtls_entropy_func,
                              &entropy,
                              (const unsigned char *)pers,
                              strlen(pers)) != 0)
    {
        printf("DRBG ERROR\r\n");
        goto cleanup;
    }

    if (mbedtls_ssl_config_defaults(&conf,
                                    MBEDTLS_SSL_IS_CLIENT,
                                    MBEDTLS_SSL_TRANSPORT_STREAM,
                                    MBEDTLS_SSL_PRESET_DEFAULT) != 0)
    {
        printf("SSL CONFIG ERROR\r\n");
        goto cleanup;
    }

    mbedtls_ssl_conf_authmode(&conf, MBEDTLS_SSL_VERIFY_NONE);
    mbedtls_ssl_conf_rng(&conf, mbedtls_ctr_drbg_random, &ctr_drbg);

    if (mbedtls_ssl_setup(&ssl, &conf) != 0)
    {
        printf("SSL SETUP ERROR\r\n");
        goto cleanup;
    }

    sock = lwip_socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);

    if (sock < 0)
    {
        printf("TCP SOCKET ERROR\r\n");
        goto cleanup;
    }

    printf("TCP SOCKET OK\r\n");

    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port = htons(4433);
    addr.sin_addr.s_addr = inet_addr("192.168.7.1");

    printf("TCP CONNECTING...\r\n");

    if (lwip_connect(sock,
                     (struct sockaddr *)&addr,
                     sizeof(addr)) < 0)
    {
        printf("TCP CONNECT ERROR\r\n");
        lwip_close(sock);
        goto cleanup;
    }

    printf("TCP CONNECT OK\r\n");

    if (mbedtls_ssl_set_hostname(&ssl, "192.168.7.1") != 0)
    {
        printf("HOSTNAME ERROR\r\n");
        goto close_socket;
    }
    // Basic I/O (bio) callback functions
    // Official tutorial from MBEDTLS: mbedtls_ssl_set_bio( &ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL );

    mbedtls_ssl_set_bio(&ssl,
                        &sock,
                        tls_send, //custom send function (lwip)
                        tls_recv, //custom receive function (lwip)
                        NULL);

    printf("TLS HANDSHAKE...\r\n");

    int ret;

    do {
        ret = mbedtls_ssl_handshake(&ssl);
        osDelay(10); //  give RTOS time during negotiation
    } while (ret == MBEDTLS_ERR_SSL_WANT_READ ||
             ret == MBEDTLS_ERR_SSL_WANT_WRITE);

    if (ret != 0)
    {
        printf("TLS HANDSHAKE ERROR: -0x%04X\r\n",
               (unsigned int)-ret);
        goto close_socket;
    }

    printf("TLS CONNECTED\r\n");

    const char msg[] = "Hello from STM32 TLS client\n";

    ret = mbedtls_ssl_write(&ssl,
                            (const unsigned char *)msg,
                            strlen(msg));

    printf("TLS SEND ret=%d\r\n", ret);

    unsigned char rx[128];

    ret = mbedtls_ssl_read(&ssl, rx, sizeof(rx) - 1);

    if (ret > 0)
    {
        rx[ret] = '\0';
        printf("TLS RX: %s\r\n", rx);
    }
    else
    {
        printf("TLS READ ERROR: -0x%04X\r\n",
               (unsigned int)-ret);
    }

    mbedtls_ssl_close_notify(&ssl);

close_socket:
    lwip_close(sock);

cleanup:
    mbedtls_ssl_free(&ssl);
    mbedtls_ssl_config_free(&conf);
    mbedtls_ctr_drbg_free(&ctr_drbg);
    mbedtls_entropy_free(&entropy);

    printf("TLS TEST END\r\n");
    for (;;)
    {
        osDelay(1000);
    }
  /* Infinite loop */

  /* USER CODE END StartTask02 */
}


```

For making MBEDTLS use the network stack, the Basic Input/Output (BIO) function must be filled with two callbacks as arguments (`mbedtls_ssl_set_bio(&ssl, &sock, tls_send, tls_recv, NULL)`). We define these callbacks as the following functions, which use `lwip_send` and `lwip_recv`, instead of `mbedtls_net_send` and `mbedtls_net_recv`. This avoids dependency conflicts with `mbedtls_net.c` (which relies on standard POSIX socket names) by mapping them directly to LwIP's high-level BSD socket API implementation, which implement similar calls within a diferent namespace.



```C

static int tls_send(void *ctx, const unsigned char *buf, size_t len)
{
    int sock = *(int *)ctx;
    int ret = lwip_send(sock, buf, len, 0); // instead of mbedtls_net_send

    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return MBEDTLS_ERR_SSL_WANT_WRITE;
        }
        return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
    }
    return ret;
}

static int tls_recv(void *ctx, unsigned char *buf, size_t len)
{
    int sock = *(int *)ctx;
    int ret = lwip_recv(sock, buf, len, 0);

    if (ret == 0) {
        return MBEDTLS_ERR_SSL_PEER_CLOSE_NOTIFY;
    }

    if (ret < 0) {
        if (errno == EAGAIN || errno == EWOULDBLOCK) {
            return MBEDTLS_ERR_SSL_WANT_READ;
        }
        return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
    }
    return ret;
}

```


The Python TCP server:

```python
import socket
import ssl

HOST = "192.168.7.1"
PORT = 4433

context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
context.load_cert_chain(
    certfile="server.crt", # Generate this files  with openssl
    keyfile="server.key"
)

# Lower openssl security to allow easier negotiation
context.set_ciphers('ALL:@SECLEVEL=0')

with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as sock:
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind((HOST, PORT))
    sock.listen(5)

    print(f"TLS server listening on {HOST}:{PORT}")

    with context.wrap_socket(sock, server_side=True) as tls_socket:
        while True:
            conn, addr = tls_socket.accept()

            print(f"Client connected: {addr}")

            try:
                print("TLS version:", conn.version())
                print("Cipher:", conn.cipher())

                while True:
                    data = conn.recv(4096)

                    if not data:
                        break

                    print("RX:", data)

                    response = b"Hello from Python TLS server\n"
                    conn.sendall(response)

            except Exception as e:
                print("Connection error:", e)

            finally:
                conn.close()
                print("Client disconnected")
```




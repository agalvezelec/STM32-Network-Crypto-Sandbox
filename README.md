# STM32 Secure Network & RTOS Sandbox

This repository serves as a technical logbook and proof-of-concept (PoC) repository for the development of secure communications using STM32. The modules developed here focus on deterministic task scheduling, low-level network stack integration, and hardware-accelerated cryptography for embedded systems.

The project iteratively builds up from bare-metal peripheral initialization to a fully integrated FreeRTOS environment running an LwIP network stack and MbedTLS for secure TCP communications.

##  Tech Stack & Hardware
* **Microcontrollers**: STM32F439ZI (Nucleo), STM32F407.
* **Network Interfaces**:  LAN8742 PHY, DP83848.
* **RTOS & Middleware**: FreeRTOS, LwIP (RAW API & BSD Sockets), MbedTLS.
* **Security**: Hardware-accelerated AES-128-ECB (CRYPT peripheral), TRNG (True Random Number Generator) for CTR_DRBG.
* **Testing & Validation**: Python (Custom TCP/TLS test servers), Wireshark/tcpdump, GDB, SWO (ITM Data Console).

##  Repository Structure
###  Archived experiments branch
This branch is divided into modular experiments, demonstrating a diachronic implementation approach:

* `pingtest_01/` : Bare-metal PHY initialization and MAC configuration to achieve stable ICMP echo replies, with an UDP client on top of it sending messages.
* `TCP_test/` : Implementation of the LwIP RAW API for polling-based TCP client transmission.
* `CRYPT_test/`: Validation of the STM32 hardware cryptographic co-processor (AES-128-ECB) with memory alignment corrections (Endianness). Output validated against OpenSSL.
* `LWIP_RTOS_v1/`: Integration of LwIP within a FreeRTOS scheduler. Features custom TCP client tasks using BSD Sockets and real-time stack usage monitoring to prevent overflow.
* `LW_RTOS_TLS_v1/`: Full implementation of Transport Layer Security (TLS) over TCP. Integrates MbedTLS with custom hardware entropy polling (RNG) and custom BIO callbacks mapped to LwIP BSD sockets to resolve namespace conflicts.

### Main branch
Functional communication experiments in  `Examples\`

* `F439_TLS_Master`: Modbus master requests FC3 (Read Registers) to host Slave with SSL authentication (Python Server). 
* `F439_TLS_Slave`: Modbus slave responds to FC3 (Read Registers) to Master with SSL authentication (Python Client). 



##  Methodology & Debugging 
A core focus of this project is the systematic validation and profiling of embedded software behavior:

* **Real-Time Profiling**: Utilized FreeRTOS Run Time and Stack Usage views via TIM11 asynchronous tracking to monitor task overhead during packet processing and optimize memory allocation. Added GDB support for thread tracking.
* **Network Packet Analysis**: Extensive use of `tcpdump` and ITM logs to analyze handshakes, ARP resolutions, and packet loss rates during hardware-in-the-loop tests.
* **Low-Level I/O Retargeting**: Modified `syscalls.c` to redirect standard output (`printf`) to the SWO ITM port, enabling non-blocking string formatting and hex dumping for cryptographic verification (instead of using UART). The printf logs through SWO/ITM allow a full CLI-based debug session.
* **Python HIL Validation**: Developed custom Python asynchronous TCP and TLS servers running on the host machine to automate connection resets, evaluate network jitter, and validate the MbedTLS handshakes coming from the STM32 client.


The codebase in this repository follows a hybrid development approach, combining automated vendor tools with manual low-level implementation:

* **Boilerplate & Initialization:** Peripheral configuration, clock tree setup, and initial Hardware Abstraction Layer (HAL) code were generated using **STM32CubeMX**. This ensures baseline stability and adherence to STMicroelectronics hardware guidelines.
* **Custom Implementation:** The core logic, including RTOS task scheduling, LwIP socket management, MbedTLS BIO callbacks, and hardware cryptographic integration, was implemented manually.
* **Documentation & AI Assistance:** The custom networking and security layers were developed by strictly cross-referencing the official LwIP and MbedTLS documentation. **Gemini** and **ChatGPT** were utilized as an AI pair-programming assistant to accelerate API exploration, troubleshoot complex build errors, and brainstorm architectural solutions during the integration of the middleware components. **Opencode** in agent mode and with filesystem access was used to analyse the repo and asist with git management, mainly using **Deepseek Flash v4.1**.


![Development Roadmap](development_roadmap.svg)

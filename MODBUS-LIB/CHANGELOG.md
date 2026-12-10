# Change Log for MODBUS-LIB after adding MBEDTLS

## Major Changes
1. **FreeRTOS to CMSIS-RTOS Transition**:
   - Replaced all FreeRTOS specific calls with their CMSIS-RTOS v2 counterparts to enhance compatibility and performance.

## Specific Functions Updates

1. **Modbus Initialization (`ModbusInit`)**:
   - Changed `osMessageQueueNew` to `xQueueCreate` for creating message queues.

2. **Modbus Query Version 2 (`ModbusQueryV2`)**:
   - Eliminated all `if` statements and conditional checks that previously returned errors directly.
   - Incorporated return values within conditionals to manage errors more cleanly.

3. **Send Query (`SendQuery`)**:
   - Replaced `osSemaphoreTake` with `osSemaphoreAcquire`.
   - Replaced `osSemaphoreGive` with `osSemaphoreRelease` to adhere to the new semaphore handling conventions.

4. **TCP Connect Server (`TCPconnectserver`)**:
   - After the `netconn_connect` function call, added a timeout for the connection to the netconn interface.
   - Implemented a new function call `TLS_InitModbusConnection` to initialize the TLS setup for secure communication.
   - Integrated the `mbedtls_ssl_handshake` function to perform the TLS handshake with an appropriate timeout using the CMSIS kernel.

5. **Send Transmission Buffer (`sendTxBuffer`)**:
   - Improved the function to include `mbedtls_ssl_write` to handle transmission securely over the TLS connection.

## Summary of Improvements
- Enhanced error handling through the introduction of conditional returns.
- Updated queue and semaphore management to CMSIS-RTOS standards.
- Integrated TLS for secure communication, enhancing the overall security model of MODBUS transactions.

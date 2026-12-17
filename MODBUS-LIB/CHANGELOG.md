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

6. **TCP Wait Connection Data (`TCPwaitConnData`)**:
   - Added TLS server support for the slave path: accepted connections are
     initialized with `TLS_InitServerSession` and perform an
     `mbedtls_ssl_handshake` with a 5-second timeout.
   - Added `TLS_ReadExact` to handle partial `mbedtls_ssl_read` results when
     reading the MBAP header and PDU.
   - The receive path now validates the MBAP Protocol ID and length before
     handing the request to the Modbus parser.

7. **TLS Session Shutdown**:
   - `ModbusCloseConnNull` sends a `close_notify` alert (bounded retries) before
     freeing the session, in both master and slave roles.
   - Peer-initiated closure (close_notify, transport EOF, `NULL` read) is now
     reported as `TLS connection closed by peer` instead of a raw error code.
   - The netconn BIO maps lwIP `ERR_CLSD` to an EOF so an abruptly closed
     connection is not confused with a protocol error.

8. **Debug Traces**:
   - Every verbose trace is controlled by `MODBUS_DEBUG_LEVEL` in
     `Config/ModbusConfig.h`: 0 = essentials only (TLS session established and
     closed, plus errors), 1 = library and handshake traces, 2 = byte level BIO
     traffic. It can also be set from the build with
     `-DMODBUS_DEBUG_LEVEL=<n>`.

## Summary of Improvements
- Enhanced error handling through the introduction of conditional returns.
- Updated queue and semaphore management to CMSIS-RTOS standards.
- Integrated TLS for secure communication, enhancing the overall security model of MODBUS transactions.

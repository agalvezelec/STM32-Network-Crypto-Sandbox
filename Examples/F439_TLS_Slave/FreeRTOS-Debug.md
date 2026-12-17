## **FreeRTOS RTOS Awareness with OpenOCD and GDB**

To enable FreeRTOS task awareness in any STM32 project:

### **1. Create the helper source file**

Create `FreeRTOS-openocd.c` inside `Core/Src/`:

```
#include "FreeRTOS.h"

#ifdef __GNUC__
#define USED __attribute__((used))
#else
#define USED
#endif

const int USED uxTopUsedPriority = configMAX_PRIORITIES - 1;
```

### **2. Add it to CMakeLists.txt**

In the main `CMakeLists.txt`:

```
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/Src/FreeRTOS-openocd.c
)

target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
    -Wl,--undefined=uxTopUsedPriority
)
```

### **3. Rebuild the firmware**

```
cmake --build build/Debug --parallel
```

### **4. Enable FreeRTOS support in OpenOCD**

Add `-rtos FreeRTOS` **before&#x20;**`init`:

```
openocd \
    -f interface/stlink.cfg \
    -f target/stm32f4x.cfg \
    -c "stm32f4x.cpu configure -rtos FreeRTOS" \
    -c "init"
```

### **5. Flash the firmware using GDB**

With OpenOCD running:

```
arm-none-eabi-gdb build/Debug/firmware.elf
```

Execute:

```
target extended-remote localhost:3333
monitor reset halt
load
monitor reset halt
```

**Important:** `load` is required to program the newly compiled ELF into the MCU's flash memory.

### **6. Verify**

```
p uxTopUsedPriority
info threads
```

If successful, `info threads` will display the FreeRTOS tasks and their names instead of showing only the current execution context.

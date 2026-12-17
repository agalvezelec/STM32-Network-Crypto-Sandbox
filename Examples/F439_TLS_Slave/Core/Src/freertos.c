/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * File Name          : freertos.c
  * Description        : Code for freertos applications
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "FreeRTOS.h"
#include "task.h"
#include "main.h"
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lwip/api.h"
#include "lwip/ip_addr.h"
#include <string.h>
#include "netconn_bio.h"
#include "tls_client.h"

#include "rng.h"
#include "mbedtls.h"
#include "Modbus.h"
#include "ModbusConfig.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */
extern modbusHandler_t modbusSlave;
extern uint16_t ModbusCoils[1];

/* App task: mirrors the Modbus coil image to the on-board LEDs */
osThreadId_t ledTaskHandle;
const osThreadAttr_t ledTask_attributes = {
  .name = "ledTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};


/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void StartLedTask(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

extern void MX_LWIP_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* creation of TcpTlsClientTas */
  //TcpTlsClientTasHandle = osThreadNew(StartTcpTlsClientTask, NULL, &TcpTlsClientTas_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  ledTaskHandle = osThreadNew(StartLedTask, NULL, &ledTask_attributes);
  /* USER CODE END RTOS_THREADS */

  /* USER CODE BEGIN RTOS_EVENTS */
  /* add events, ... */
  /* USER CODE END RTOS_EVENTS */

}

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the defaultTask thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void *argument)
{
  /* USER CODE BEGIN StartDefaultTask */
	  MX_LWIP_Init();
        if (modbusSlave.myTaskModbusAHandle != NULL)
        {
            xTaskNotifyGive(modbusSlave.myTaskModbusAHandle);
        }
  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}

/* USER CODE BEGIN Header_StartTcpTlsClientTask */
/**
* @brief Function implementing the TcpTlsClientTas thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTcpTlsClientTask */

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* ---------------------------------------------------------------------------
 * Failure hooks. Without these a stack overflow, an exhausted FreeRTOS heap or
 * a failed assertion kills the network silently (no SWO output, no ping).
 * ------------------------------------------------------------------------- */
void vAssertFailed(const char *file, int line)
{
  taskDISABLE_INTERRUPTS();
  printf("ASSERT FAILED: %s:%d\r\n", file, line);
  for (;;) { }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void)xTask;
  taskDISABLE_INTERRUPTS();
  printf("STACK OVERFLOW in task: %s\r\n", pcTaskName);
  for (;;) { }
}

void vApplicationMallocFailedHook(void)
{
  taskDISABLE_INTERRUPTS();
  printf("MALLOC FAILED: FreeRTOS heap exhausted\r\n");
  for (;;) { }
}

/* Set to GPIO_PIN_RESET/GPIO_PIN_SET if the LEDs are active low */
#define MB_LED_ON  GPIO_PIN_SET
#define MB_LED_OFF GPIO_PIN_RESET

/**
  * @brief  Mirrors Modbus coil bits to the on-board LEDs.
  * Coil 0 -> LD1 (green, PB0), coil 1 -> LD2 (blue, PB7),
  * coil 2 -> LD3 (red, PB14). Only the master writes the coils (FC05/FC15).
  * @param  argument: Not used
  * @retval None
  */
void StartLedTask(void *argument)
{
  (void)argument;

  for (;;)
  {
    uint16_t coils = ModbusCoils[0];

    HAL_GPIO_WritePin(LD1_GPIO_Port, LD1_Pin,
                      (coils & (1u << 0)) ? MB_LED_ON : MB_LED_OFF);
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin,
                      (coils & (1u << 1)) ? MB_LED_ON : MB_LED_OFF);
    HAL_GPIO_WritePin(LD3_GPIO_Port, LD3_Pin,
                      (coils & (1u << 2)) ? MB_LED_ON : MB_LED_OFF);

    osDelay(10);

#if MODBUS_DEBUG_LEVEL >= 1
    {
      static uint32_t loops = 0;

      /* Health trace: catches a shrinking heap or a task stack running out
       * before it turns into a hard fault. About every 10 s. */
      if ((++loops % 1000u) == 0u)
      {
        TaskHandle_t ethIf = xTaskGetHandle("EthIf");

        printf("health: heap free %u B, modbusTask stack free %u words, "
               "EthIf stack free %u words\r\n",
               (unsigned)xPortGetFreeHeapSize(),
               (unsigned)uxTaskGetStackHighWaterMark(modbusSlave.myTaskModbusAHandle),
               ethIf ? (unsigned)uxTaskGetStackHighWaterMark(ethIf) : 0u);
      }
    }
#endif
  }
}

/* USER CODE END Application */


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
#include "server_cert.h"
#include "Modbus.h"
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
extern modbusHandler_t modbusMaster;
extern uint16_t ModbusDATA[16];
/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for TcpTlsClientTas */
osThreadId_t TcpTlsClientTasHandle;
const osThreadAttr_t TcpTlsClientTas_attributes = {
  .name = "TcpTlsClientTas",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

// MODBUS TLS
osThreadId_t myTaskModbusTesHandle;

const osThreadAttr_t myTaskModbusTes_attributes = {
    .name = "TaskModbusTest",
    .stack_size = 2048,
    .priority = (osPriority_t) osPriorityLow,
};


/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void StartTask02(void *argument);
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTcpTlsClientTask(void *argument);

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
  myTaskModbusTesHandle = osThreadNew(StartTask02, NULL, &myTaskModbusTes_attributes);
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

  /* Infinite loop */
  for(;;)
  {
    osDelay(1);
  }
  /* USER CODE END StartDefaultTask */
}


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

void StartTask02(void *argument)
{
    osDelay(2000);

    modbus_t telegram = {0};
    uint32_t notificationValue;

    telegram.u8id = 1;
    telegram.u8fct = MB_FC_READ_REGISTERS;
    telegram.u16RegAdd = 0;
    telegram.u16CoilsNo = 4;
    telegram.u16reg = ModbusDATA;

    if (!ip4addr_aton(MB_SERVER_IP, (ip4_addr_t *)&telegram.xIpAddress))
    {
        printf("Invalid server address: %s\r\n", MB_SERVER_IP);
    }

    telegram.u16Port = MB_SERVER_PORT;
    telegram.u8clientID = 0;

    for (;;)
    {
        notificationValue =
            ModbusQueryV2(&modbusMaster, telegram);

        if (notificationValue != OP_OK_QUERY)
        {
            printf("Modbus TLS query error: %lu\r\n",
                   (unsigned long)notificationValue);
        }
        else
        {
            printf("Holding registers: %u, %u, %u, %u\r\n",
                   ModbusDATA[0],
                   ModbusDATA[1],
                   ModbusDATA[2],
                   ModbusDATA[3]);
        }

        osDelay(1000);
    }
}

/* USER CODE END Application */


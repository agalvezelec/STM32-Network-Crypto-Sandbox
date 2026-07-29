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
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include <string.h>
#include <stdio.h>

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
typedef StaticQueue_t osStaticMessageQDef_t;
typedef StaticSemaphore_t osStaticSemaphoreDef_t;
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
extern TIM_HandleTypeDef htim11;
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN Variables */

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for UartBuf */
osMessageQueueId_t UartBufHandle;
uint8_t UartBufBuffer[ 64 * sizeof( uint8_t ) ];
osStaticMessageQDef_t UartBufControlBlock;
const osMessageQueueAttr_t UartBuf_attributes = {
  .name = "UartBuf",
  .cb_mem = &UartBufControlBlock,
  .cb_size = sizeof(UartBufControlBlock),
  .mq_mem = &UartBufBuffer,
  .mq_size = sizeof(UartBufBuffer)
};
/* Definitions for KeyStats */
osMessageQueueId_t KeyStatsHandle;
uint8_t KeyStatsBuffer[ 4 * sizeof( uint32_t ) ];
osStaticMessageQDef_t KeyStatsControlBlock;
const osMessageQueueAttr_t KeyStats_attributes = {
  .name = "KeyStats",
  .cb_mem = &KeyStatsControlBlock,
  .cb_size = sizeof(KeyStatsControlBlock),
  .mq_mem = &KeyStatsBuffer,
  .mq_size = sizeof(KeyStatsBuffer)
};
/* Definitions for SemRxData */
osSemaphoreId_t SemRxDataHandle;
osStaticSemaphoreDef_t SemRxDataControlBlock;
const osSemaphoreAttr_t SemRxData_attributes = {
  .name = "SemRxData",
  .cb_mem = &SemRxDataControlBlock,
  .cb_size = sizeof(SemRxDataControlBlock),
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */
void tcp_client_task(void *argument) {
    struct sockaddr_in server_addr;
    int sock;
    int send_result;

    printf(" TCP client task initiated\n");

    for(;;) {
        // Create socket
        sock = socket(AF_INET, SOCK_STREAM, 0);
        if (sock < 0) {
            printf("Error: socket()\n");
            osDelay(5000);
            continue;
        }

        // Server config
        memset(&server_addr, 0, sizeof(server_addr));
        server_addr.sin_family = AF_INET;
        server_addr.sin_port = htons(12345);
        inet_pton(AF_INET, "192.168.7.1", &server_addr.sin_addr);

        // Try to connect
        if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) == 0) {
            printf("Connected\n");

            // Send message
            const char *request = "Hello from STM32\nClient: 192.168.7.2\n";
            send_result = send(sock, request, strlen(request), 0);

            if (send_result > 0) {
                printf("Mesagge was sent (%d bytes)\n", send_result);
            }

            // Close socket after sending data
            close(sock);
            printf("The socket is closed \n");

        } else {
            printf("Error: connect()\n");
            close(sock);
        }

        // Blink LED
        for(int i = 0; i < 10; i++) {
            HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
            osDelay(1000);
        }
    }
}
/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);

extern void MX_LWIP_Init(void);
void MX_FREERTOS_Init(void); /* (MISRA C 2004 rule 8.1) */

/* Hook prototypes */
void configureTimerForRunTimeStats(void);
unsigned long getRunTimeCounterValue(void);

/* USER CODE BEGIN 1 */
/* Functions needed when configGENERATE_RUN_TIME_STATS is on */
__weak void configureTimerForRunTimeStats(void)
{
	HAL_TIM_Base_Start_IT(&htim11);
}
 volatile unsigned long ulHighFrequencyTimerTicks;
__weak unsigned long getRunTimeCounterValue(void)
{
return ulHighFrequencyTimerTicks;
}


/* USER CODE END 1 */

/**
  * @brief  FreeRTOS initialization
  * @param  None
  * @retval None
  */
void MX_FREERTOS_Init(void) {
  /* USER CODE BEGIN Init */
	 const osThreadAttr_t tcp_client_task_attr = {
	        .name = "tcp_client_task",
	        .stack_size = 4096,
	        .priority = osPriorityNormal,
	    };
	    osThreadNew(tcp_client_task, NULL, &tcp_client_task_attr);
  /* USER CODE END Init */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  /* USER CODE END RTOS_MUTEX */

  /* Create the semaphores(s) */
  /* creation of SemRxData */
  SemRxDataHandle = osSemaphoreNew(1, 1, &SemRxData_attributes);

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* Create the queue(s) */
  /* creation of UartBuf */
  UartBufHandle = osMessageQueueNew (64, sizeof(uint8_t), &UartBuf_attributes);

  /* creation of KeyStats */
  KeyStatsHandle = osMessageQueueNew (4, sizeof(uint32_t), &KeyStats_attributes);

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
	    vQueueAddToRegistry(KeyStatsHandle, "KeyStats");
	    vQueueAddToRegistry(UartBufHandle, "UartBuf");
	    vQueueAddToRegistry(SemRxDataHandle, "SemaphoreRx");
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* creation of defaultTask */
  defaultTaskHandle = osThreadNew(StartDefaultTask, NULL, &defaultTask_attributes);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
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
  /* init code for LWIP */
  MX_LWIP_Init();
  /* USER CODE BEGIN StartDefaultTask */

	for(;;)
	  {
	HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_0);
	osDelay(500);
	  }

//

  /* USER CODE END StartDefaultTask */
}

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */


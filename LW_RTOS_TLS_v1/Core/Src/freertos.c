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

/* USER CODE END Variables */
/* Definitions for defaultTask */
osThreadId_t defaultTaskHandle;
const osThreadAttr_t defaultTask_attributes = {
  .name = "defaultTask",
  .stack_size = 256 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};
/* Definitions for tlsTask */
osThreadId_t tlsTaskHandle;
const osThreadAttr_t tlsTask_attributes = {
  .name = "tlsTask",
  .stack_size = 2048 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN FunctionPrototypes */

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

/* USER CODE END FunctionPrototypes */

void StartDefaultTask(void *argument);
void StartTask02(void *argument);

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

  /* creation of tlsTask */
  tlsTaskHandle = osThreadNew(StartTask02, NULL, &tlsTask_attributes);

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

/* USER CODE BEGIN Header_StartTask02 */
/**
* @brief Function implementing the tlsTask thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_StartTask02 */
void StartTask02(void *argument)
{
  /* USER CODE BEGIN StartTask02 */

    // Avoid race condition with LwIP in StartDefaultTask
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
    // Tutorial: mbedtls_ssl_set_bio( &ssl, &server_fd, mbedtls_net_send, mbedtls_net_recv, NULL );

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

/* Private application code --------------------------------------------------*/
/* USER CODE BEGIN Application */

/* USER CODE END Application */

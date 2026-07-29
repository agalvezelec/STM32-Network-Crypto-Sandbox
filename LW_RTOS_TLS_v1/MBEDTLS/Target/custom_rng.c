/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    custom_rng.c
  * @author  MCD Application Team
  * @version V1.0.0
  * @date    20-June-2017
  * @brief   mbedtls alternate entropy data function skeleton to be completed by the user.
  *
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

#include "mbedtls_config.h"

#ifdef MBEDTLS_ENTROPY_HARDWARE_ALT

#include "main.h"
#include "string.h"
#include "stm32f4xx_hal.h"
#include "mbedtls/entropy_poll.h"

int mbedtls_hardware_poll( void *Data, unsigned char *Output, size_t Len, size_t *oLen )
{
/* USER CODE BEGIN custom_rng */
	extern RNG_HandleTypeDef hrng;

	uint32_t random_number = 0;
	  size_t generated = 0;

	  // Llenar el buffer iterativamente con palabras de 32 bits (4 bytes)
	  while (generated < Len) {
	      if (HAL_RNG_GenerateRandomNumber(&hrng, &random_number) != HAL_OK) {
	          return -1; // Error si el periférico falla
	      }

	      size_t copy_len = (Len - generated > 4) ? 4 : (Len - generated);
	      memcpy(Output + generated, &random_number, copy_len);
	      generated += copy_len;
	  }

	  *oLen = Len;
	  return 0;
/* USER CODE END custom_rng */
}

#endif /*MBEDTLS_ENTROPY_HARDWARE_ALT*/

/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define LED_Pin GPIO_PIN_13
#define LED_GPIO_Port GPIOC
#define GOMB_Pin GPIO_PIN_3
#define GOMB_GPIO_Port GPIOA
#define SPI_CE_Pin GPIO_PIN_4
#define SPI_CE_GPIO_Port GPIOA
#define EinkRST_Pin GPIO_PIN_0
#define EinkRST_GPIO_Port GPIOB
#define EinkBUSY_Pin GPIO_PIN_1
#define EinkBUSY_GPIO_Port GPIOB
#define EinkDC_Pin GPIO_PIN_2
#define EinkDC_GPIO_Port GPIOB
#define nRF_CE_Pin GPIO_PIN_11
#define nRF_CE_GPIO_Port GPIOB
#define ds18b20_1_Pin GPIO_PIN_12
#define ds18b20_1_GPIO_Port GPIOB
#define ds18b20_2_Pin GPIO_PIN_13
#define ds18b20_2_GPIO_Port GPIOB
#define nRF_IRQ_Pin GPIO_PIN_8
#define nRF_IRQ_GPIO_Port GPIOA
#define ds18b20_7_Pin GPIO_PIN_9
#define ds18b20_7_GPIO_Port GPIOA
#define ds18b20_8_Pin GPIO_PIN_10
#define ds18b20_8_GPIO_Port GPIOA
#define nRF_CSN_Pin GPIO_PIN_11
#define nRF_CSN_GPIO_Port GPIOA
#define INT_Pin GPIO_PIN_12
#define INT_GPIO_Port GPIOA
#define RST_Pin GPIO_PIN_15
#define RST_GPIO_Port GPIOA
#define ds18b20_3_Pin GPIO_PIN_3
#define ds18b20_3_GPIO_Port GPIOB
#define ds18b20_4_Pin GPIO_PIN_4
#define ds18b20_4_GPIO_Port GPIOB
#define ds18b20_5_Pin GPIO_PIN_5
#define ds18b20_5_GPIO_Port GPIOB
#define ds18b20_6_Pin GPIO_PIN_8
#define ds18b20_6_GPIO_Port GPIOB
/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

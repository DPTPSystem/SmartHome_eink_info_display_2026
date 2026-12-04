/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bg800x480_1bit.h"
#include "epd_uc8179.h"
#include "epd_uc8179_port_stm32f0.h"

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
SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN PV */
static EPD_UC8179 epd_display;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static EPD_UC8179_Status draw_first_page(void)
{
  /* Demo readings; replace these with RTC and sensor data when available. */
  static const struct
  {
    uint16_t x;
    uint16_t y;
    uint16_t width;
    EPD_UC8179_TextSize size;
    float value;
  } values[] =
  {
    {120U, 160U, 60U, EPD_UC8179_TEXT_SIZE_16, 21.5f},
    {120U, 196U, 60U, EPD_UC8179_TEXT_SIZE_16, 48.0f},
    {310U, 160U, 60U, EPD_UC8179_TEXT_SIZE_16, -2.3f},
    {310U, 196U, 60U, EPD_UC8179_TEXT_SIZE_16, 73.1f},
    {202U, 250U, 60U, EPD_UC8179_TEXT_SIZE_16, 28.5f},
    {202U, 368U, 60U, EPD_UC8179_TEXT_SIZE_16, 33.2f},
    {270U, 250U, 60U, EPD_UC8179_TEXT_SIZE_16, 24.7f},
    {270U, 368U, 60U, EPD_UC8179_TEXT_SIZE_16, 26.2f},
    {248U, 310U, 30U, EPD_UC8179_TEXT_SIZE_8, 1.5},
    { 37U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 27.1f},
    {120U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 21.8f},
    {203U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 22.0f},
    {286U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 21.7f},
    {369U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 21.5f},
    {452U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 20.4f},
    {535U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 19.8f},
    {618U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 22.3f},
    {702U, 444U, 50U, EPD_UC8179_TEXT_SIZE_16, 18.0f}
  };
  EPD_UC8179_Status status;

  status = EPD_UC8179_SetPageBackground(&epd_display,
                                        bg800x480_1bit,
                                        sizeof(bg800x480_1bit));
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_BeginFrame(&epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  status = EPD_UC8179_DrawTextField(&epd_display,
                                    "19:07:03",
                                    50U,
                                    15U,
                                    338U,
                                    EPD_UC8179_TEXT_SIZE_32,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_DrawTextField(&epd_display,
                                    "2026-12-04 Péntek",
                                    50U,
                                    80U,
                                    338U,
                                    EPD_UC8179_TEXT_SIZE_16,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_DrawTextField(&epd_display,
                                    "HOSZIVATTYU: MUKODIK",
                                    410U,
                                    250U,
                                    330U,
                                    EPD_UC8179_TEXT_SIZE_16,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  for (uint8_t index = 0U;
       index < (uint8_t)(sizeof(values) / sizeof(values[0]));
       index++)
  {
    status = EPD_UC8179_DrawFloatField(&epd_display,
                                       values[index].value,
                                       1U,
                                       values[index].x,
                                       values[index].y,
                                       values[index].width,
                                       values[index].size,
                                       EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  return EPD_UC8179_Refresh(&epd_display);
}

/* TODO: Add GT911 touch handling for button 1 (762,401)-(787,426)
 * and button 2 (762,442)-(787,467) when the touch panel is available. */
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  EPD_UC8179_Port epd_port;

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */

  epd_port = EPD_UC8179_STM32F0_GetPort();
  if (EPD_UC8179_Init(&epd_display, &epd_port) != EPD_UC8179_OK)
  {
    Error_Handler();
  }

  if (draw_first_page() != EPD_UC8179_OK)
  {
    Error_Handler();
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    HAL_Delay(200U);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GOMB_GPIO_Port, GOMB_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(SPI_CE_GPIO_Port, SPI_CE_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, EinkRST_Pin|EinkDC_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LED_Pin */
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : GOMB_Pin SPI_CE_Pin */
  GPIO_InitStruct.Pin = GOMB_Pin|SPI_CE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : EinkRST_Pin EinkDC_Pin */
  GPIO_InitStruct.Pin = EinkRST_Pin|EinkDC_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : EinkBUSY_Pin */
  GPIO_InitStruct.Pin = EinkBUSY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(EinkBUSY_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */


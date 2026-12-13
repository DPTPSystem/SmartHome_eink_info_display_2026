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
#include "am2320.h"
#include "ds18b20.h"
#include "machine_packet.h"
#include "machine_control.h"
#include "nRF24L01.h"
#ifndef DEBUG
#include "machine_history.h"
#include "outdoor_history.h"
#ifndef OUTDOOR_TEST_PLATFORM
#include "outdoor_platform.h"
#endif
#endif

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define RADIO_RETRY_MS 600U
#define RADIO_INIT_RETRY_MS 5000U
#define RADIO_CONTROL_REPLY_DELAY_MS 25U
#define SENSOR_CONVERSION_MS 800U

_Static_assert(MACHINE_PACKET_SIZE == RF_PAYLOAD, "Radio payload size mismatch");
_Static_assert(MACHINE_CONTROL_SIZE == RF_PAYLOAD, "Radio control size mismatch");
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi2;

/* USER CODE BEGIN PV */
static Am2320_HandleTypeDef am2320;
static MachinePacket measurement;
static uint8_t radio_packet[MACHINE_PACKET_SIZE];
#ifndef DEBUG
static uint8_t control_reply[MACHINE_CONTROL_SIZE];
static bool control_reply_pending;
static uint32_t control_reply_received;
#endif
static bool radio_ready;
static bool awaiting_ack;
static bool conversion_pending;
static bool measurement_requested;
#ifndef DEBUG
static uint8_t sensor_count = MACHINE_DEFAULT_SENSORS;
static uint8_t interval_minutes = MACHINE_DEFAULT_INTERVAL;
#else
static uint8_t sensor_count = 4U;
static uint8_t interval_minutes = 1U;
#endif
static uint32_t last_measurement;
static uint32_t conversion_started;
static uint32_t last_radio_retry;
static uint32_t last_transmit;

static GPIO_TypeDef *const sensor_ports[MACHINE_SENSOR_COUNT] =
{
  ds18b20_1_GPIO_Port, ds18b20_2_GPIO_Port, ds18b20_3_GPIO_Port,
  ds18b20_4_GPIO_Port, ds18b20_5_GPIO_Port, ds18b20_6_GPIO_Port
};
static const uint16_t sensor_pins[MACHINE_SENSOR_COUNT] =
{
  ds18b20_1_Pin, ds18b20_2_Pin, ds18b20_3_Pin,
  ds18b20_4_Pin, ds18b20_5_Pin, ds18b20_6_Pin
};

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI2_Init(void);
static void MX_SPI1_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void start_measurement(void)
{
  measurement.am_valid =
      am2320_GetTemperatureAndHumidity(&am2320, &measurement.temperature,
                                       &measurement.humidity) == 0U;
  for (uint8_t i = 0U; i < MACHINE_SENSOR_COUNT; ++i)
  {
    measurement.sensor_valid[i] = i < sensor_count &&
        DS18B20_StartConversion(sensor_ports[i], sensor_pins[i]);
  }
  conversion_started = HAL_GetTick();
  conversion_pending = true;
}

static void finish_measurement(void)
{
  for (uint8_t i = 0U; i < sensor_count; ++i)
  {
    if (measurement.sensor_valid[i])
      measurement.sensor_valid[i] = DS18B20_ReadTemperature(
          sensor_ports[i], sensor_pins[i], &measurement.sensor_temperature[i]);
  }
  measurement.voltage = 3.6f;
  measurement.sequence ^= MACHINE_SEQUENCE;
#ifndef DEBUG
  hist_add_sample(&measurement, sensor_count);
#endif
  machine_packet_encode(radio_packet, &measurement);
  awaiting_ack = true;
  last_transmit = HAL_GetTick() - RADIO_RETRY_MS;
  conversion_pending = false;
}

static bool sensors_ok(void)
{
  if (!measurement.am_valid) return false;
  for (uint8_t i = 0U; i < sensor_count; ++i)
    if (!measurement.sensor_valid[i]) return false;
  return true;
}

static void poll_radio(void)
{
  uint32_t now = HAL_GetTick();
#ifndef DEBUG
  bool sent_response = false;
#endif
  if (!radio_ready && (now - last_radio_retry) >= RADIO_INIT_RETRY_MS)
  {
    radio_ready = NRF24_Init();
    last_radio_retry = HAL_GetTick();
  }
  if (radio_ready && HAL_GPIO_ReadPin(nRF_IRQ_GPIO_Port, nRF_IRQ_Pin) == GPIO_PIN_RESET)
  {
    uint8_t ack[RF_PAYLOAD];
    if (!NRF24_Receive(ack))
    {
      radio_ready = false;
      last_radio_retry = HAL_GetTick();
    }
    else if (awaiting_ack && machine_packet_ack_matches(ack, measurement.sequence))
      awaiting_ack = false;
#ifndef DEBUG
    else
    {
      MachineControl control;
      MachineHistory history_request;
      if (machine_control_decode(ack, MACHINE_CONTROL_REQUEST, &control))
      {
        if (control.operation == MACHINE_CONTROL_WRITE &&
            (sensor_count != control.sensors || interval_minutes != control.interval))
        {
          sensor_count = control.sensors;
          interval_minutes = control.interval;
          conversion_pending = false;
          measurement_requested = true;
        }
        control.sensors = sensor_count;
        control.interval = interval_minutes;
        machine_control_encode(control_reply, MACHINE_CONTROL_RESPONSE, &control);
        control_reply_received = HAL_GetTick();
        control_reply_pending = true;
      }
      else if (machine_history_decode_request(ack, &history_request))
      {
        MachineHistory history_response;
        hist_handle_request(&history_request, &history_response);
        machine_history_encode_response(control_reply, &history_response);
        control_reply_received = HAL_GetTick();
        control_reply_pending = true;
      }
    }
#endif
  }
  now = HAL_GetTick();
#ifndef DEBUG
  if (radio_ready && control_reply_pending &&
      (now - control_reply_received) >= RADIO_CONTROL_REPLY_DELAY_MS)
  {
    if (!NRF24_Transmit(control_reply) || !NRF24_Listen())
    {
      radio_ready = false;
      last_radio_retry = HAL_GetTick();
    }
    control_reply_pending = false;
    sent_response = true;
  }
  if (radio_ready && awaiting_ack && !sent_response &&
      !control_reply_pending &&
      (now - last_transmit) >= RADIO_RETRY_MS)
#else
  if (radio_ready && awaiting_ack && (now - last_transmit) >= RADIO_RETRY_MS)
#endif
  {
    if (!NRF24_Transmit(radio_packet) || !NRF24_Listen())
    {
      radio_ready = false;
      last_radio_retry = HAL_GetTick();
    }
    last_transmit = HAL_GetTick();
  }
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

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
  MX_I2C1_Init();
  MX_SPI2_Init();
  MX_SPI1_Init();
  /* USER CODE BEGIN 2 */
#ifndef DEBUG
  outdoor_rtc_ready = outdoor_rtc_init();
  hist_init();
#endif
  for (uint8_t i = 0U; i < MACHINE_SENSOR_COUNT; ++i)
    Set_Pin_Input(sensor_ports[i], sensor_pins[i]);
  HAL_GPIO_WritePin(nRF_CSN_GPIO_Port, nRF_CSN_Pin, GPIO_PIN_SET);
  am2320 = am2320_Init(&hi2c1, AM2320_ADDRESS);
  radio_ready = NRF24_Init();
  last_radio_retry = HAL_GetTick();
  start_measurement();
  last_measurement = HAL_GetTick();

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t now = HAL_GetTick();
    if (!conversion_pending &&
        (measurement_requested || (now - last_measurement) >= (uint32_t)interval_minutes * 60000UL))
    {
      start_measurement();
      last_measurement = HAL_GetTick();
      measurement_requested = false;
    }
    if (conversion_pending && (HAL_GetTick() - conversion_started) >= SENSOR_CONVERSION_MS)
      finish_measurement();

#ifndef DEBUG
    hist_poll();
#endif
    poll_radio();
    HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin,
                      (!radio_ready || awaiting_ack ||
#ifndef DEBUG
                       hist_storage_error ||
#endif
                       (!conversion_pending && !sensors_ok())) ?
                      GPIO_PIN_SET : GPIO_PIN_RESET);
    HAL_Delay(10U);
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
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSI48;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x2000090E;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }
  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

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
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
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
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 7;
  hspi2.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi2.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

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
  HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0|GPIO_PIN_2|GPIO_PIN_11|GPIO_PIN_12
                          |GPIO_PIN_13|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_8, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_11|GPIO_PIN_15, GPIO_PIN_RESET);

  /*Configure GPIO pin : PC13 */
  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pins : PA3 PA8 */
  GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : PB0 PB2 PB11 PB12
                           PB13 PB3 PB4 PB5
                           PB8 */
  GPIO_InitStruct.Pin = GPIO_PIN_0|GPIO_PIN_2|GPIO_PIN_11|GPIO_PIN_12
                          |GPIO_PIN_13|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5
                          |GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : PB1 */
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : PA11 PA15 */
  GPIO_InitStruct.Pin = GPIO_PIN_11|GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : PA12 */
  GPIO_InitStruct.Pin = GPIO_PIN_12;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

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


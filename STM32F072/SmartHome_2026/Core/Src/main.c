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
  /* GT911 touch , pin out, STM32_T01-es adapter
  *  STM32F072B-DISCO
  *  +-------------------+-------------------+---------------------------|
  *  | STM32_T01         | GT911 Touch       | STM32F072B                |
  *  +-------------------+-------------------+---------------------------|
  *  | PIN8              | GND               | GND                       |
  *  | PIN7              | PB14 - INT        | PA12 - INT                |
  *  | PIN6              | PB12 - RST        | PA15 - RST                |
  *  | PIN5              | PB10 - SDA i2c    | PB7  - SDA i2c1           |
  *  | PIN4              | PE10 - SCL i2c    | PB6  - SCK i2c1           |
  *  | PIN3              | PE8  - IO,not used+---------------------------|
  *  | PIN2              | PB1  - IO,not used|
  *  | PIN1              | PC5  - IO,not used|
  *  +-------------------+-------------------+

  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "bg800x480_1bit.h"
#include "epd_uc8179.h"
#include "epd_uc8179_port_stm32f0.h"
#include "gt911.h"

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
I2C_HandleTypeDef hi2c1;

RTC_HandleTypeDef hrtc;

SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi2;

/* USER CODE BEGIN PV */
static EPD_UC8179 epd_display;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_RTC_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static uint8_t displayed_hour;
static uint8_t displayed_minute;
static uint8_t displayed_year;
static uint8_t displayed_month;
static uint8_t displayed_date;
static uint8_t displayed_weekday;
static GT911_Device touch_panel;
static uint8_t last_pressed_button;
static uint8_t active_button;

static bool is_valid_rtc_calendar(const RTC_TimeTypeDef *time,
                                  const RTC_DateTypeDef *date)
{
  return (time->Hours <= 23U) && (time->Minutes <= 59U) &&
         (date->Year <= 99U) && (date->Month >= 1U) && (date->Month <= 12U) &&
         (date->Date >= 1U) && (date->Date <= 31U) &&
         (date->WeekDay >= RTC_WEEKDAY_MONDAY) &&
         (date->WeekDay <= RTC_WEEKDAY_SUNDAY);
}

static bool capture_existing_rtc(RTC_TimeTypeDef *time, RTC_DateTypeDef *date)
{
  if (__HAL_RCC_GET_RTC_SOURCE() != RCC_RTCCLKSOURCE_LSI)
  {
    return false;
  }

  hrtc.Instance = RTC;
  if (HAL_RTC_GetTime(&hrtc, time, RTC_FORMAT_BIN) != HAL_OK)
  {
    return false;
  }
  if (HAL_RTC_GetDate(&hrtc, date, RTC_FORMAT_BIN) != HAL_OK)
  {
    return false;
  }

  return is_valid_rtc_calendar(time, date);
}

static void remember_displayed_rtc(const RTC_TimeTypeDef *time,
                                   const RTC_DateTypeDef *date)
{
  displayed_hour = time->Hours;
  displayed_minute = time->Minutes;
  displayed_year = date->Year;
  displayed_month = date->Month;
  displayed_date = date->Date;
  displayed_weekday = date->WeekDay;
}

static void read_current_rtc(RTC_TimeTypeDef *time, RTC_DateTypeDef *date)
{
  if (HAL_RTC_GetTime(&hrtc, time, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_RTC_GetDate(&hrtc, date, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }
  if (!is_valid_rtc_calendar(time, date))
  {
    Error_Handler();
  }
}

static void write_two_digits(char *text, uint8_t value)
{
  text[0] = (char)('0' + (value / 10U));
  text[1] = (char)('0' + (value % 10U));
}

static bool format_date_text(char *text, const RTC_DateTypeDef *date)
{
  static const char *const weekdays[] =
  {
    "", "Hétfő", "Kedd", "Szerda", "Csütörtök",
    "Péntek", "Szombat", "Vasárnap"
  };
  const char *weekday;
  uint8_t index = 0U;

  if ((date->WeekDay < RTC_WEEKDAY_MONDAY) ||
      (date->WeekDay > RTC_WEEKDAY_SUNDAY))
  {
    return false;
  }

  weekday = weekdays[date->WeekDay];
  text[0] = '2';
  text[1] = '0';
  write_two_digits(&text[2], date->Year);
  text[4] = '-';
  write_two_digits(&text[5], date->Month);
  text[7] = '-';
  write_two_digits(&text[8], date->Date);
  text[10] = ' ';
  while (weekday[index] != '\0')
  {
    text[11U + index] = weekday[index];
    index++;
  }
  text[11U + index] = '\0';

  return true;
}

static void format_time_text(char *text, const RTC_TimeTypeDef *time)
{
  write_two_digits(&text[0], time->Hours);
  text[2] = ':';
  write_two_digits(&text[3], time->Minutes);
  text[5] = '\0';
}

static EPD_UC8179_Status refresh_clock_fields(const RTC_TimeTypeDef *time,
                                             const RTC_DateTypeDef *date,
                                             bool refresh_time,
                                             bool refresh_date)
{
  char time_text[6];
  char date_text[32];
  EPD_UC8179_Status status;

  status = EPD_UC8179_BeginFrame(&epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  if (refresh_time)
  {
    format_time_text(time_text, time);
    status = EPD_UC8179_DrawTextField(&epd_display,
                                      time_text,
                                      50U,
                                      15U,
                                      144U,
                                      EPD_UC8179_TEXT_SIZE_32,
                                      EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  if (refresh_date)
  {
    if (!format_date_text(date_text, date))
    {
      return EPD_UC8179_INVALID_TEXT;
    }
    status = EPD_UC8179_DrawTextField(&epd_display,
                                      date_text,
                                      50U,
                                      80U,
                                      338U,
                                      EPD_UC8179_TEXT_SIZE_16,
                                      EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  return EPD_UC8179_RefreshPartial(&epd_display);
}

static EPD_UC8179_Status update_clock_display(void)
{
  RTC_TimeTypeDef current_time = {0};
  RTC_DateTypeDef current_date = {0};
  bool refresh_time;
  bool refresh_date;
  EPD_UC8179_Status status;

  read_current_rtc(&current_time, &current_date);
  refresh_time = (current_time.Hours != displayed_hour) ||
                 (current_time.Minutes != displayed_minute);
  refresh_date = (current_date.Year != displayed_year) ||
                 (current_date.Month != displayed_month) ||
                 (current_date.Date != displayed_date) ||
                 (current_date.WeekDay != displayed_weekday);

  if (!refresh_time && !refresh_date)
  {
    return EPD_UC8179_OK;
  }

  status = refresh_clock_fields(&current_time,
                                &current_date,
                                refresh_time,
                                refresh_date);
  if (status == EPD_UC8179_OK)
  {
    remember_displayed_rtc(&current_time, &current_date);
  }
  return status;
}

static const char *touch_status_text(void)
{
  if (last_pressed_button == 0U)
  {
    return "LAST: --  ACTIVE: --";
  }
  if (active_button == 0U)
  {
    return (last_pressed_button == 1U) ?
        "LAST: 1   ACTIVE: NONE" : "LAST: 2   ACTIVE: NONE";
  }
  return (last_pressed_button == 1U) ?
      "LAST: 1   ACTIVE: 1" : "LAST: 2   ACTIVE: 2";
}

static EPD_UC8179_Status refresh_touch_status(void)
{
  EPD_UC8179_Status status;

  status = EPD_UC8179_BeginFrame(&epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_DrawTextField(&epd_display,
                                    touch_status_text(),
                                    410U,
                                    300U,
                                    330U,
                                    EPD_UC8179_TEXT_SIZE_16,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return EPD_UC8179_RefreshPartial(&epd_display);
}

static uint8_t button_for_touch_point(const GT911_TouchPoint *point)
{
  if ((point->x >= 762U) && (point->x <= 787U) &&
      (point->y >= 401U) && (point->y <= 426U))
  {
    return 1U;
  }
  if ((point->x >= 762U) && (point->x <= 787U) &&
      (point->y >= 442U) && (point->y <= 467U))
  {
    return 2U;
  }
  return 0U;
}

static EPD_UC8179_Status process_touch_frame(
    uint8_t point_count,
    const GT911_TouchPoint points[GT911_MAX_TOUCHES])
{
  uint8_t pressed_button = 0U;

  for (uint8_t index = 0U; index < point_count; index++)
  {
    pressed_button = button_for_touch_point(&points[index]);
    if (pressed_button != 0U)
    {
      break;
    }
  }

  if (pressed_button != 0U)
  {
    if (active_button != pressed_button)
    {
      last_pressed_button = pressed_button;
      active_button = pressed_button;
      return refresh_touch_status();
    }
    return EPD_UC8179_OK;
  }

  if (active_button != 0U)
  {
    active_button = 0U;
    return refresh_touch_status();
  }
  return EPD_UC8179_OK;
}

static EPD_UC8179_Status draw_first_page(void)
{
  RTC_TimeTypeDef current_time = {0};
  RTC_DateTypeDef current_date = {0};
  char time_text[6];
  char date_text[32];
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

  read_current_rtc(&current_time, &current_date);
  if (!format_date_text(date_text, &current_date))
  {
    return EPD_UC8179_INVALID_TEXT;
  }
  format_time_text(time_text, &current_time);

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
                                    time_text,
                                    50U,
                                    15U,
                                    144U,
                                    EPD_UC8179_TEXT_SIZE_32,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_DrawTextField(&epd_display,
                                    date_text,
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
  status = EPD_UC8179_DrawTextField(&epd_display,
                                    touch_status_text(),
                                    410U,
                                    300U,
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

  status = EPD_UC8179_Refresh(&epd_display);
  if (status == EPD_UC8179_OK)
  {
    remember_displayed_rtc(&current_time, &current_date);
  }
  return status;
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  EPD_UC8179_Port epd_port;
  RTC_TimeTypeDef previous_rtc_time = {0};
  RTC_DateTypeDef previous_rtc_date = {0};
  bool restore_rtc_calendar;
  uint32_t last_rtc_poll;
  uint32_t last_touch_poll;
  uint32_t last_led_toggle;
  GT911_TouchPoint touch_points[GT911_MAX_TOUCHES];
  uint8_t touch_point_count;
  bool touch_frame_ready;

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  restore_rtc_calendar = capture_existing_rtc(&previous_rtc_time,
                                              &previous_rtc_date);
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_RTC_Init();
  MX_I2C1_Init();
  MX_SPI2_Init();
  if (GT911_Init(&touch_panel,
                 &hi2c1,
                 RST_GPIO_Port,
                 RST_Pin,
                 INT_GPIO_Port,
                 INT_Pin) != GT911_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN 2 */
  if (restore_rtc_calendar)
  {
    if (HAL_RTC_SetTime(&hrtc, &previous_rtc_time, RTC_FORMAT_BIN) != HAL_OK)
    {
      Error_Handler();
    }
    if (HAL_RTC_SetDate(&hrtc, &previous_rtc_date, RTC_FORMAT_BIN) != HAL_OK)
    {
      Error_Handler();
    }
  }

  epd_port = EPD_UC8179_STM32F0_GetPort();
  if (EPD_UC8179_Init(&epd_display, &epd_port) != EPD_UC8179_OK)
  {
    Error_Handler();
  }

  if (draw_first_page() != EPD_UC8179_OK)
  {
    Error_Handler();
  }
  last_rtc_poll = HAL_GetTick();
  last_touch_poll = last_rtc_poll;
  last_led_toggle = last_rtc_poll;

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint32_t now = HAL_GetTick();

    if ((now - last_touch_poll) >= 20U)
    {
      last_touch_poll = now;
      if (GT911_ReadFrame(&touch_panel,
                          &touch_frame_ready,
                          &touch_point_count,
                          touch_points) != GT911_OK)
      {
        Error_Handler();
      }
      if (touch_frame_ready &&
          (process_touch_frame(touch_point_count,
                               touch_points) != EPD_UC8179_OK))
      {
        Error_Handler();
      }
    }
    if ((now - last_rtc_poll) >= 1000U)
    {
      last_rtc_poll = now;
      if (update_clock_display() != EPD_UC8179_OK)
      {
        Error_Handler();
      }
    }
    if ((now - last_led_toggle) >= 200U)
    {
      last_led_toggle = now;
      HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    }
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

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_HIGH);
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSI48
                              |RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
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
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1|RCC_PERIPHCLK_RTC;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  PeriphClkInit.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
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
  * @brief RTC Initialization Function
  * @param None
  * @retval None
  */
static void MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */

  /* USER CODE END RTC_Init 0 */

  RTC_TimeTypeDef sTime = {0};
  RTC_DateTypeDef sDate = {0};

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */
  /** Initialize RTC Only
  */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv = 127;
  hrtc.Init.SynchPrediv = 255;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN Check_RTC_BKUP */

  /* USER CODE END Check_RTC_BKUP */

  /** Initialize RTC and set the Time and Date
  */
  // sTime.Hours = 0x10;
  // sTime.Minutes = 0x0;
  // sTime.Seconds = 0x0;
  // sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
  // sTime.StoreOperation = RTC_STOREOPERATION_RESET;
  // if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BCD) != HAL_OK)
  // {
  //   Error_Handler();
  // }
  // sDate.WeekDay = RTC_WEEKDAY_SATURDAY;
  // sDate.Month = RTC_MONTH_DECEMBER;
  // sDate.Date = 0x5;
  // sDate.Year = 0x26;

  // if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BCD) != HAL_OK)
  // {
  //   Error_Handler();
  // }
  /* USER CODE BEGIN RTC_Init 2 */

  /* USER CODE END RTC_Init 2 */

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
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_16;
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
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, GOMB_Pin|SPI_CE_Pin|ds18b20_7_Pin|ds18b20_8_Pin
                          |nRF_CSN_Pin|RST_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, EinkRST_Pin|EinkDC_Pin|nRF_CE_Pin|ds18b20_1_Pin
                          |ds18b20_2_Pin|ds18b20_3_Pin|ds18b20_4_Pin|ds18b20_5_Pin
                          |ds18b20_6_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : LED_Pin */
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : GOMB_Pin SPI_CE_Pin ds18b20_7_Pin ds18b20_8_Pin
                           nRF_CSN_Pin RST_Pin */
  GPIO_InitStruct.Pin = GOMB_Pin|SPI_CE_Pin|ds18b20_7_Pin|ds18b20_8_Pin
                          |nRF_CSN_Pin|RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : EinkRST_Pin EinkDC_Pin nRF_CE_Pin ds18b20_1_Pin
                           ds18b20_2_Pin ds18b20_3_Pin ds18b20_4_Pin ds18b20_5_Pin
                           ds18b20_6_Pin */
  GPIO_InitStruct.Pin = EinkRST_Pin|EinkDC_Pin|nRF_CE_Pin|ds18b20_1_Pin
                          |ds18b20_2_Pin|ds18b20_3_Pin|ds18b20_4_Pin|ds18b20_5_Pin
                          |ds18b20_6_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : EinkBUSY_Pin */
  GPIO_InitStruct.Pin = EinkBUSY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(EinkBUSY_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : nRF_IRQ_Pin */
  GPIO_InitStruct.Pin = nRF_IRQ_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(nRF_IRQ_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : INT_Pin */
  GPIO_InitStruct.Pin = INT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(INT_GPIO_Port, &GPIO_InitStruct);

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


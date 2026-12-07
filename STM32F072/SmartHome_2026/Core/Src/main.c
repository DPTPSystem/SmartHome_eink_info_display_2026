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

typedef enum
{
  APP_PAGE_HOME = 0,
  APP_PAGE_CLOCK_SETTINGS
} AppPage;

typedef enum
{
  SETTINGS_FIELD_NONE = 0,
  SETTINGS_FIELD_HOUR,
  SETTINGS_FIELD_MINUTE,
  SETTINGS_FIELD_YEAR,
  SETTINGS_FIELD_MONTH,
  SETTINGS_FIELD_DAY
} SettingsField;

#define SETTINGS_DIRTY_HOUR   0x01U
#define SETTINGS_DIRTY_MINUTE 0x02U
#define SETTINGS_DIRTY_YEAR   0x04U
#define SETTINGS_DIRTY_MONTH  0x08U
#define SETTINGS_DIRTY_DAY    0x10U
#define SETTINGS_DIRTY_DATE   (SETTINGS_DIRTY_YEAR | \
                               SETTINGS_DIRTY_MONTH | \
                               SETTINGS_DIRTY_DAY)

static AppPage current_page;
static bool touch_contact_active;
static RTC_TimeTypeDef settings_time;
static RTC_DateTypeDef settings_date;
static uint8_t settings_dirty_fields;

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

static void format_numeric_date_text(char *text, const RTC_DateTypeDef *date)
{
  text[0] = '2';
  text[1] = '0';
  write_two_digits(&text[2], date->Year);
  text[4] = '-';
  write_two_digits(&text[5], date->Month);
  text[7] = '-';
  write_two_digits(&text[8], date->Date);
  text[10] = '\0';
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

static bool dates_equal(const RTC_DateTypeDef *left,
                        const RTC_DateTypeDef *right)
{
  return (left->Year == right->Year) &&
         (left->Month == right->Month) &&
         (left->Date == right->Date) &&
         (left->WeekDay == right->WeekDay);
}

static bool time_fields_equal(const RTC_TimeTypeDef *left,
                              const RTC_TimeTypeDef *right)
{
  return (left->Hours == right->Hours) &&
         (left->Minutes == right->Minutes);
}

static uint8_t days_in_month(uint8_t year, uint8_t month)
{
  static const uint8_t month_lengths[] =
  {
    31U, 28U, 31U, 30U, 31U, 30U,
    31U, 31U, 30U, 31U, 30U, 31U
  };

  if ((month == 2U) && ((year % 4U) == 0U))
  {
    return 29U;
  }
  return month_lengths[month - 1U];
}

static uint8_t weekday_for_date(const RTC_DateTypeDef *date)
{
  uint16_t elapsed_days = 0U;

  for (uint16_t year = 0U; year < date->Year; year++)
  {
    elapsed_days = (uint16_t)(elapsed_days +
        ((((uint8_t)year % 4U) == 0U) ? 366U : 365U));
  }
  for (uint8_t month = 1U; month < date->Month; month++)
  {
    elapsed_days = (uint16_t)(elapsed_days +
                              days_in_month(date->Year, month));
  }
  elapsed_days = (uint16_t)(elapsed_days + date->Date - 1U);

  return (uint8_t)(((elapsed_days + 5U) % 7U) + RTC_WEEKDAY_MONDAY);
}

static void normalize_settings_date(void)
{
  uint8_t maximum_day = days_in_month(settings_date.Year, settings_date.Month);

  if (settings_date.Date > maximum_day)
  {
    settings_date.Date = maximum_day;
  }
  settings_date.WeekDay = weekday_for_date(&settings_date);
}

static EPD_UC8179_Status refresh_settings_fields(bool refresh_time,
                                                 bool refresh_date)
{
  char time_text[6];
  char date_text[11];
  EPD_UC8179_Status status;

  status = EPD_UC8179_BeginFrame(&epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  if (refresh_time)
  {
    format_time_text(time_text, &settings_time);
    status = EPD_UC8179_DrawTextField(&epd_display,
                                      time_text,
                                      205U,
                                      130U,
                                      390U,
                                      EPD_UC8179_TEXT_SIZE_NUMERIC_FIT,
                                      EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  if (refresh_date)
  {
    format_numeric_date_text(date_text, &settings_date);
    status = EPD_UC8179_DrawTextField(&epd_display,
                                      date_text,
                                      220U,
                                      328U,
                                      360U,
                                      EPD_UC8179_TEXT_SIZE_48,
                                      EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  return EPD_UC8179_RefreshPartial(&epd_display);
}

static EPD_UC8179_Status draw_settings_page(void)
{
  static const struct
  {
    const char *text;
    uint16_t x;
    uint16_t y;
    EPD_UC8179_TextSize size;
  } labels[] =
  {
    {"ORA / DATUM BEALLITAS", 211U, 18U, EPD_UC8179_TEXT_SIZE_24},
    {"+", 271U, 70U, EPD_UC8179_TEXT_SIZE_32},
    {"+", 505U, 70U, EPD_UC8179_TEXT_SIZE_32},
    {"-", 271U, 242U, EPD_UC8179_TEXT_SIZE_32},
    {"-", 505U, 242U, EPD_UC8179_TEXT_SIZE_32},
    {"+", 283U, 294U, EPD_UC8179_TEXT_SIZE_24},
    {"+", 427U, 294U, EPD_UC8179_TEXT_SIZE_24},
    {"+", 535U, 294U, EPD_UC8179_TEXT_SIZE_24},
    {"-", 283U, 382U, EPD_UC8179_TEXT_SIZE_24},
    {"-", 427U, 382U, EPD_UC8179_TEXT_SIZE_24},
    {"-", 535U, 382U, EPD_UC8179_TEXT_SIZE_24},
    {"MENTES", 660U, 444U, EPD_UC8179_TEXT_SIZE_16},
    {"<", 760U, 438U, EPD_UC8179_TEXT_SIZE_32}
  };
  char time_text[6];
  char date_text[11];
  EPD_UC8179_Status status;

  format_time_text(time_text, &settings_time);
  format_numeric_date_text(date_text, &settings_date);

  status = EPD_UC8179_SetSolidPageBackground(&epd_display,
                                             EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_BeginFrame(&epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  for (uint8_t index = 0U;
       index < (uint8_t)(sizeof(labels) / sizeof(labels[0]));
       index++)
  {
    status = EPD_UC8179_DrawText(&epd_display,
                                 labels[index].text,
                                 labels[index].x,
                                 labels[index].y,
                                 labels[index].size,
                                 EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  status = EPD_UC8179_DrawTextField(&epd_display,
                                    time_text,
                                    205U,
                                    130U,
                                    390U,
                                    EPD_UC8179_TEXT_SIZE_NUMERIC_FIT,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_DrawTextField(&epd_display,
                                    date_text,
                                    220U,
                                    328U,
                                    360U,
                                    EPD_UC8179_TEXT_SIZE_48,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return EPD_UC8179_Refresh(&epd_display);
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

static SettingsField settings_field_for_touch(const GT911_TouchPoint *point,
                                              int8_t *direction)
{
  bool time_row;
  bool date_row;

  if ((point->y >= 65U) && (point->y <= 120U))
  {
    *direction = 1;
    time_row = true;
    date_row = false;
  }
  else if ((point->y >= 238U) && (point->y <= 280U))
  {
    *direction = -1;
    time_row = true;
    date_row = false;
  }
  else if ((point->y >= 294U) && (point->y <= 322U))
  {
    *direction = 1;
    time_row = false;
    date_row = true;
  }
  else if ((point->y >= 380U) && (point->y <= 414U))
  {
    *direction = -1;
    time_row = false;
    date_row = true;
  }
  else
  {
    return SETTINGS_FIELD_NONE;
  }

  if (time_row)
  {
    if ((point->x >= 205U) && (point->x <= 361U))
    {
      return SETTINGS_FIELD_HOUR;
    }
    if ((point->x >= 439U) && (point->x <= 595U))
    {
      return SETTINGS_FIELD_MINUTE;
    }
  }
  if (date_row)
  {
    if ((point->x >= 220U) && (point->x <= 364U))
    {
      return SETTINGS_FIELD_YEAR;
    }
    if ((point->x >= 400U) && (point->x <= 472U))
    {
      return SETTINGS_FIELD_MONTH;
    }
    if ((point->x >= 508U) && (point->x <= 580U))
    {
      return SETTINGS_FIELD_DAY;
    }
  }
  return SETTINGS_FIELD_NONE;
}

static EPD_UC8179_Status adjust_settings_value(SettingsField field,
                                               int8_t direction)
{
  RTC_DateTypeDef previous_date;
  uint8_t previous_value;

  switch (field)
  {
    case SETTINGS_FIELD_HOUR:
      previous_value = settings_time.Hours;
      settings_time.Hours = (direction > 0) ?
          (uint8_t)((settings_time.Hours + 1U) % 24U) :
          (uint8_t)((settings_time.Hours == 0U) ? 23U :
                    (settings_time.Hours - 1U));
      if (settings_time.Hours == previous_value)
      {
        return EPD_UC8179_OK;
      }
      settings_dirty_fields |= SETTINGS_DIRTY_HOUR;
      return refresh_settings_fields(true, false);

    case SETTINGS_FIELD_MINUTE:
      previous_value = settings_time.Minutes;
      settings_time.Minutes = (direction > 0) ?
          (uint8_t)((settings_time.Minutes + 1U) % 60U) :
          (uint8_t)((settings_time.Minutes == 0U) ? 59U :
                    (settings_time.Minutes - 1U));
      if (settings_time.Minutes == previous_value)
      {
        return EPD_UC8179_OK;
      }
      settings_dirty_fields |= SETTINGS_DIRTY_MINUTE;
      return refresh_settings_fields(true, false);

    case SETTINGS_FIELD_YEAR:
      previous_date = settings_date;
      settings_date.Year = (direction > 0) ?
          (uint8_t)((settings_date.Year + 1U) % 100U) :
          (uint8_t)((settings_date.Year == 0U) ? 99U :
                    (settings_date.Year - 1U));
      break;

    case SETTINGS_FIELD_MONTH:
      previous_date = settings_date;
      if (direction > 0)
      {
        if (settings_date.Month == 12U)
        {
          settings_date.Month = 1U;
          settings_date.Year = (uint8_t)((settings_date.Year + 1U) % 100U);
        }
        else
        {
          settings_date.Month++;
        }
      }
      else if (settings_date.Month == 1U)
      {
        settings_date.Month = 12U;
        settings_date.Year = (uint8_t)((settings_date.Year == 0U) ?
                                       99U : (settings_date.Year - 1U));
      }
      else
      {
        settings_date.Month--;
      }
      break;

    case SETTINGS_FIELD_DAY:
      previous_date = settings_date;
      if (direction > 0)
      {
        if (settings_date.Date >=
            days_in_month(settings_date.Year, settings_date.Month))
        {
          settings_date.Date = 1U;
          if (settings_date.Month == 12U)
          {
            settings_date.Month = 1U;
            settings_date.Year =
                (uint8_t)((settings_date.Year + 1U) % 100U);
          }
          else
          {
            settings_date.Month++;
          }
        }
        else
        {
          settings_date.Date++;
        }
      }
      else if (settings_date.Date == 1U)
      {
        if (settings_date.Month == 1U)
        {
          settings_date.Month = 12U;
          settings_date.Year = (uint8_t)((settings_date.Year == 0U) ?
                                         99U : (settings_date.Year - 1U));
        }
        else
        {
          settings_date.Month--;
        }
        settings_date.Date =
            days_in_month(settings_date.Year, settings_date.Month);
      }
      else
      {
        settings_date.Date--;
      }
      break;

    case SETTINGS_FIELD_NONE:
    default:
      return EPD_UC8179_OK;
  }

  normalize_settings_date();
  if ((previous_date.Year == settings_date.Year) &&
      (previous_date.Month == settings_date.Month) &&
      (previous_date.Date == settings_date.Date))
  {
    return EPD_UC8179_OK;
  }
  if (previous_date.Year != settings_date.Year)
  {
    settings_dirty_fields |= SETTINGS_DIRTY_YEAR;
  }
  if (previous_date.Month != settings_date.Month)
  {
    settings_dirty_fields |= SETTINGS_DIRTY_MONTH;
  }
  if (previous_date.Date != settings_date.Date)
  {
    settings_dirty_fields |= SETTINGS_DIRTY_DAY;
  }
  return refresh_settings_fields(false, true);
}

static EPD_UC8179_Status update_settings_page(void)
{
  RTC_TimeTypeDef current_time = {0};
  RTC_DateTypeDef current_date = {0};
  RTC_TimeTypeDef previous_time = settings_time;
  RTC_DateTypeDef previous_date = settings_date;
  bool refresh_time;
  bool refresh_date;

  read_current_rtc(&current_time, &current_date);
  if ((settings_dirty_fields & SETTINGS_DIRTY_HOUR) == 0U)
  {
    settings_time.Hours = current_time.Hours;
  }
  if ((settings_dirty_fields & SETTINGS_DIRTY_MINUTE) == 0U)
  {
    settings_time.Minutes = current_time.Minutes;
  }

  if ((settings_dirty_fields & SETTINGS_DIRTY_DATE) == 0U)
  {
    settings_date = current_date;
  }
  else
  {
    if ((settings_dirty_fields & SETTINGS_DIRTY_YEAR) == 0U)
    {
      settings_date.Year = current_date.Year;
    }
    if ((settings_dirty_fields & SETTINGS_DIRTY_MONTH) == 0U)
    {
      settings_date.Month = current_date.Month;
    }
    if ((settings_dirty_fields & SETTINGS_DIRTY_DAY) == 0U)
    {
      settings_date.Date = current_date.Date;
    }
    normalize_settings_date();
  }

  refresh_time = !time_fields_equal(&previous_time, &settings_time);
  refresh_date = !dates_equal(&previous_date, &settings_date);
  if (!refresh_time && !refresh_date)
  {
    return EPD_UC8179_OK;
  }
  return refresh_settings_fields(refresh_time, refresh_date);
}

static EPD_UC8179_Status open_settings_page(void)
{
  read_current_rtc(&settings_time, &settings_date);
  settings_dirty_fields = 0U;
  current_page = APP_PAGE_CLOCK_SETTINGS;
  return draw_settings_page();
}

static EPD_UC8179_Status return_to_home_page(void)
{
  RTC_TimeTypeDef current_time = {0};
  RTC_DateTypeDef current_date = {0};
  bool time_changed =
      (settings_dirty_fields &
       (SETTINGS_DIRTY_HOUR | SETTINGS_DIRTY_MINUTE)) != 0U;
  bool date_changed = (settings_dirty_fields & SETTINGS_DIRTY_DATE) != 0U;

  if (time_changed || date_changed)
  {
    read_current_rtc(&current_time, &current_date);
  }

  if (date_changed)
  {
    if ((settings_dirty_fields & SETTINGS_DIRTY_YEAR) == 0U)
    {
      settings_date.Year = current_date.Year;
    }
    if ((settings_dirty_fields & SETTINGS_DIRTY_MONTH) == 0U)
    {
      settings_date.Month = current_date.Month;
    }
    if ((settings_dirty_fields & SETTINGS_DIRTY_DAY) == 0U)
    {
      settings_date.Date = current_date.Date;
    }
    normalize_settings_date();
    if (HAL_RTC_SetDate(&hrtc, &settings_date, RTC_FORMAT_BIN) != HAL_OK)
    {
      Error_Handler();
    }
  }

  if (time_changed)
  {
    if ((settings_dirty_fields & SETTINGS_DIRTY_HOUR) == 0U)
    {
      settings_time.Hours = current_time.Hours;
    }
    if ((settings_dirty_fields & SETTINGS_DIRTY_MINUTE) == 0U)
    {
      settings_time.Minutes = current_time.Minutes;
    }
    settings_time.Seconds = 0U;
    settings_time.TimeFormat = RTC_HOURFORMAT12_AM;
    settings_time.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
    settings_time.StoreOperation = RTC_STOREOPERATION_RESET;
    if (HAL_RTC_SetTime(&hrtc, &settings_time, RTC_FORMAT_BIN) != HAL_OK)
    {
      Error_Handler();
    }
  }

  settings_dirty_fields = 0U;
  current_page = APP_PAGE_HOME;
  return draw_first_page();
}

static EPD_UC8179_Status process_touch_frame(
    uint8_t point_count,
    const GT911_TouchPoint points[GT911_MAX_TOUCHES])
{
  if (point_count == 0U)
  {
    touch_contact_active = false;
    return EPD_UC8179_OK;
  }
  if (touch_contact_active)
  {
    return EPD_UC8179_OK;
  }
  touch_contact_active = true;

  for (uint8_t index = 0U; index < point_count; index++)
  {
    const GT911_TouchPoint *point = &points[index];

    if ((current_page == APP_PAGE_HOME) &&
        (point->x >= 762U) && (point->x <= 787U) &&
        (point->y >= 401U) && (point->y <= 426U))
    {
      return open_settings_page();
    }
    if ((current_page == APP_PAGE_CLOCK_SETTINGS) &&
        (point->x >= 750U) && (point->x <= 799U) &&
        (point->y >= 430U) && (point->y <= 479U))
    {
      return return_to_home_page();
    }

    if (current_page == APP_PAGE_CLOCK_SETTINGS)
    {
      int8_t direction = 0;
      SettingsField field =
          settings_field_for_touch(point, &direction);

      if (field != SETTINGS_FIELD_NONE)
      {
        return adjust_settings_value(field, direction);
      }
    }
  }
  return EPD_UC8179_OK;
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
      if (((current_page == APP_PAGE_HOME) &&
           (update_clock_display() != EPD_UC8179_OK)) ||
          ((current_page == APP_PAGE_CLOCK_SETTINGS) &&
           (update_settings_page() != EPD_UC8179_OK)))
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


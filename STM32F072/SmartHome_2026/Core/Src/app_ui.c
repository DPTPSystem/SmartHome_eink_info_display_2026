#include "main.h"
#include "app_ui.h"
#include "bg800x480_1bit.h"
#include "statistics_config.h"
#include "statistics_graph.h"
#include "statistics_demo.h"
#include "machine_control.h"
#include "heating_optimizer.h"

#ifdef DEBUG
/* Keep the debug build within the Flash space reserved for firmware. */
#define UI_SIZE_OPT __attribute__((optimize("Os")))
#else
#define UI_SIZE_OPT
#endif

#define FULL_REFRESH_INTERVAL_MS 3600000U

/* Kezdolap: ora es datum */
#define HOME_TIME_X             40U
#define HOME_TIME_Y             12U
#define HOME_TIME_WIDTH         144U
#define HOME_DATE_X             40U
#define HOME_DATE_Y             54U
#define HOME_DATE_WIDTH         338U

/* Kezdolap: belteri, kulteri es gepeszeti meresek */
#define HOME_INDOOR_TEMP_X      110U
#define HOME_INDOOR_TEMP_Y      100U
#define HOME_INDOOR_HUM_X       110U
#define HOME_INDOOR_HUM_Y       140U
#define HOME_OUTDOOR_TEMP_X     320U
#define HOME_OUTDOOR_TEMP_Y     100U
#define HOME_OUTDOOR_HUM_X      320U
#define HOME_OUTDOOR_HUM_Y      140U
#define HOME_OUTDOOR_BATTERY_X  220U
#define HOME_OUTDOOR_BATTERY_Y  140U
#define HOME_ENGINE_TEMP_X      320U
#define HOME_ENGINE_TEMP_Y      194U
#define HOME_ENGINE_HUM_X       320U
#define HOME_ENGINE_HUM_Y       240U
#define HOME_ENGINE_BATTERY_X   220U
#define HOME_ENGINE_BATTERY_Y   240U
#define HOME_MEASUREMENT_WIDTH  60U
#define HOME_MACHINE_RECEIVED_X 421U
#define HOME_MACHINE_RECEIVED_Y 241U
#define HOME_MACHINE_RECEIVED_WIDTH 60U

/* Hibauzenet: a 8,180 - 194,265 teruleten */
#define ERROR_TEXT_X            10U
#define ERROR_TEXT_Y            182U
#define ERROR_TEXT_WIDTH        180U
#define ERROR_LARGE_LINES       5U

/* Kezdolap: hoszivattyu meresek */
#define HOME_PUMP_LEFT_X        600U
#define HOME_PUMP_RIGHT_X       670U
#define HOME_PUMP_TOP_Y         250U
#define HOME_PUMP_BOTTOM_Y      368U
#define HOME_PUMP_FLOW_X        647U
#define HOME_PUMP_FLOW_Y        310U
#define HOME_PUMP_VALUE_WIDTH   60U
#define HOME_PUMP_FLOW_WIDTH    30U

/* Kezdolap: padloszenzorok */
#define HOME_FLOOR_1_X          37U
#define HOME_FLOOR_2_X          120U
#define HOME_FLOOR_3_X          203U
#define HOME_FLOOR_4_X          286U
#define HOME_FLOOR_5_X          369U
#define HOME_FLOOR_6_X          452U
#define HOME_FLOOR_7_X          535U
#define HOME_FLOOR_8_X          618U
#define HOME_FLOOR_Y            444U
#define HOME_FLOOR_WIDTH        60U

/* Kezdolap: statisztika erintesi keret es ket gomb */
#define HOME_GRAPH_X_MIN        399U
#define HOME_GRAPH_X_MAX        793U
#define HOME_GRAPH_Y_MIN        6U
#define HOME_GRAPH_Y_MAX        233U
#define HOME_CLOCK_BUTTON_X_MIN 674U
#define HOME_CLOCK_BUTTON_X_MAX 730U
#define HOME_CLOCK_BUTTON_Y_MIN 402U
#define HOME_CLOCK_BUTTON_Y_MAX 464U
#define HOME_BUTTON_2_X_MIN     733U
#define HOME_BUTTON_2_X_MAX     789U
#define HOME_BUTTON_2_Y_MIN     402U
#define HOME_BUTTON_2_Y_MAX     464U

/* Altalanos beallitasok sorainak erintesi teruletei */
#define CONFIG_ROW_X_MIN        35U
#define CONFIG_ROW_X_MAX        740U
#define CONFIG_MODE_Y_MIN       95U
#define CONFIG_MODE_Y_MAX       155U
#define CONFIG_LED_Y_MIN        175U
#define CONFIG_LED_Y_MAX        235U
#define CONFIG_THEME_Y_MIN      255U
#define CONFIG_THEME_Y_MAX      315U
#define CONFIG_FLOOR_Y_MIN       325U
#define CONFIG_FLOOR_Y_MAX       385U

/* Reszletes statisztika: fejlec, ora es visszagomb */
#define DETAIL_TITLE_X          230U
#define DETAIL_TITLE_Y          12U
#define DETAIL_LEGEND_X         400U
#define DETAIL_LEGEND_Y         16U
#define DETAIL_DEMO_X           720U
#define DETAIL_BACK_X           770U
#define DETAIL_BACK_Y           444U
#define DETAIL_BACK_X_MIN       750U
#define DETAIL_BACK_X_MAX       795U
#define DETAIL_BACK_Y_MIN       430U
#define DETAIL_BACK_Y_MAX       475U

/* Ora/datum beallito lap: mezok es feliratok */
#define SETTINGS_TIME_X         205U
#define SETTINGS_TIME_Y         130U
#define SETTINGS_TIME_WIDTH     390U
#define SETTINGS_DATE_X         220U
#define SETTINGS_DATE_Y         328U
#define SETTINGS_DATE_WIDTH     360U
#define SETTINGS_TITLE_X        211U
#define SETTINGS_TITLE_Y        18U
#define SETTINGS_HOUR_LABEL_X   271U
#define SETTINGS_MINUTE_LABEL_X 505U
#define SETTINGS_YEAR_LABEL_X   283U
#define SETTINGS_MONTH_LABEL_X  427U
#define SETTINGS_DAY_LABEL_X    535U
#define SETTINGS_TIME_PLUS_Y    70U
#define SETTINGS_TIME_MINUS_Y   242U
#define SETTINGS_DATE_PLUS_Y    294U
#define SETTINGS_DATE_MINUS_Y   382U
#define SETTINGS_SAVE_LABEL_X   660U
#define SETTINGS_SAVE_LABEL_Y   444U
#define SETTINGS_BACK_LABEL_X   760U
#define SETTINGS_BACK_LABEL_Y   438U

/* Ora/datum beallito lap: erintesi teruletek */
#define SETTINGS_TIME_PLUS_Y_MIN   65U
#define SETTINGS_TIME_PLUS_Y_MAX   120U
#define SETTINGS_TIME_MINUS_Y_MIN  238U
#define SETTINGS_TIME_MINUS_Y_MAX  280U
#define SETTINGS_DATE_PLUS_Y_MIN   294U
#define SETTINGS_DATE_PLUS_Y_MAX   322U
#define SETTINGS_DATE_MINUS_Y_MIN  380U
#define SETTINGS_DATE_MINUS_Y_MAX  414U
#define SETTINGS_HOUR_X_MIN        205U
#define SETTINGS_HOUR_X_MAX        361U
#define SETTINGS_MINUTE_X_MIN      439U
#define SETTINGS_MINUTE_X_MAX      595U
#define SETTINGS_YEAR_X_MIN        220U
#define SETTINGS_YEAR_X_MAX        364U
#define SETTINGS_MONTH_X_MIN       400U
#define SETTINGS_MONTH_X_MAX       472U
#define SETTINGS_DAY_X_MIN         508U
#define SETTINGS_DAY_X_MAX         580U
#define SETTINGS_BACK_X_MIN        750U
#define SETTINGS_BACK_X_MAX        799U
#define SETTINGS_BACK_Y_MIN        430U
#define SETTINGS_BACK_Y_MAX        479U

/* Rovid, a hibamezobe kifero periferialis allapotuzenetek. */
static const char status_ok[] = "NINCS HIBA";
static const char error_nrf_init[] = "NRF INIT ERROR";
static const char error_nrf_tx[] = "NRF TX ERROR";
static const char error_nrf_rx[] = "NRF READ ERROR";
static const char error_nrf_listen[] = "NRF RX MODE ERR";
static const char error_touch_init[] = "TOUCH INIT ERR";
static const char error_touch_read[] = "TOUCH READ ERR";
static const char error_am2320[] = "AM2320 ERROR";
static const char error_ds18b20[] = "DS18B20 ERROR";
static const char error_statistics[] = "STAT ERROR";
static const char error_rtc[] = "RTC ERROR";
static const char *const error_texts[APP_UI_ERROR_COUNT] =
{
  [APP_UI_ERROR_NRF_INIT] = error_nrf_init,
  [APP_UI_ERROR_NRF_TX] = error_nrf_tx,
  [APP_UI_ERROR_NRF_RX] = error_nrf_rx,
  [APP_UI_ERROR_NRF_LISTEN] = error_nrf_listen,
  [APP_UI_ERROR_TOUCH_INIT] = error_touch_init,
  [APP_UI_ERROR_TOUCH_READ] = error_touch_read,
  [APP_UI_ERROR_AM2320] = error_am2320,
  [APP_UI_ERROR_DS18B20] = error_ds18b20,
  [APP_UI_ERROR_STATISTICS] = error_statistics,
  [APP_UI_ERROR_RTC] = error_rtc
};
_Static_assert(APP_UI_ERROR_COUNT * EPD_UC8179_TEXT_SIZE_8 <=
               ERROR_LARGE_LINES * EPD_UC8179_TEXT_SIZE_16,
               "Too many errors for the display area");

static EPD_UC8179 *epd_display;
static RTC_HandleTypeDef *ui_rtc;
static bool active_errors[APP_UI_ERROR_COUNT];
static bool error_dirty;

static uint8_t displayed_hour;
static uint8_t displayed_minute;
static uint8_t displayed_year;
static uint8_t displayed_month;
static uint8_t displayed_date;
static uint8_t displayed_weekday;

static struct
{
  bool indoor_valid;
  bool outdoor_valid;
  float indoor_temperature;
  float indoor_humidity;
  float outdoor_temperature;
  float outdoor_humidity;
  float outdoor_voltage;
  bool machine_am_valid;
  bool machine_valid;
  float machine_temperature;
  float machine_humidity;
  float machine_voltage;
  bool pump_valid[4];
  float pump_temperature[4];
} measurements;
static bool measurements_dirty;
static bool machine_received_valid;
static bool machine_received_dirty;
static RTC_TimeTypeDef machine_received_time;
static bool displayed_machine_received_valid;
static uint8_t displayed_machine_received_hour;
static uint8_t displayed_machine_received_minute;
static bool pump_dirty;
static bool statistics_dirty;
static AppUI_StatisticsMode statistics_mode = STATISTICS_MODE;
static bool led_enabled = true;
static bool dark_mode;
static uint8_t floor_sensor_count = APP_UI_FLOOR_SENSOR_MAX;
static int16_t indoor_offset;
static int16_t saved_indoor_offset;
static bool indoor_offset_request;
static struct
{
  bool valid;
  float temperature;
} floor_measurements[APP_UI_FLOOR_SENSOR_MAX];
static bool floor_dirty;
static uint32_t last_full_refresh;
static const uint16_t floor_x[] =
{
  HOME_FLOOR_1_X, HOME_FLOOR_2_X, HOME_FLOOR_3_X,
  HOME_FLOOR_4_X, HOME_FLOOR_5_X, HOME_FLOOR_6_X,
  HOME_FLOOR_7_X, HOME_FLOOR_8_X
};

typedef enum
{
  APP_PAGE_HOME = 0,
  APP_PAGE_LARGE_CLOCK,
  APP_PAGE_CLOCK_SETTINGS,
  APP_PAGE_STATISTICS,
  APP_PAGE_CONFIG,
  APP_PAGE_INDOOR_OFFSET,
#ifndef DEBUG
  APP_PAGE_MACHINE_CONFIG,
  APP_PAGE_HEATING_CONFIG,
#endif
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
#ifndef DEBUG
static uint8_t machine_interval = MACHINE_DEFAULT_INTERVAL;
static uint8_t machine_sensors = MACHINE_DEFAULT_SENSORS;
static uint8_t machine_control_operation;
static bool machine_control_request;
static bool machine_control_pending;
static bool machine_control_valid;
static bool machine_config_dirty;
static bool machine_config_changed;
static bool machine_control_failed;
static AppUI_HeatingView heating_view = {true, false, 0U, 0U, 0U, 0U, HO_TARGET_DEFAULT,
                                         HO_SUPPLY_DEFAULT_C, "ADATGYUJTES", HO_DF_UNAVAILABLE};
static bool heating_dirty;
static bool heating_action_request;
static uint8_t heating_action;
static int16_t heating_action_value;
static bool heating_clear_confirm;
#endif
static StatisticsView statistics_view = STAT_VIEW_OUTDOOR;
static const StatisticsHxDay *statistics_hx;
static const Statistics_Day *statistics_machine;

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

static bool ui_is_valid_rtc_calendar(const RTC_TimeTypeDef *time,
                                     const RTC_DateTypeDef *date)
{
  return (time->Hours <= 23U) && (time->Minutes <= 59U) &&
         (date->Year <= 99U) && (date->Month >= 1U) && (date->Month <= 12U) &&
         (date->Date >= 1U) && (date->Date <= 31U) &&
         (date->WeekDay >= RTC_WEEKDAY_MONDAY) &&
         (date->WeekDay <= RTC_WEEKDAY_SUNDAY);
}

static void read_current_rtc(RTC_TimeTypeDef *time, RTC_DateTypeDef *date)
{
  if (HAL_RTC_GetTime(ui_rtc, time, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_RTC_GetDate(ui_rtc, date, RTC_FORMAT_BIN) != HAL_OK)
  {
    Error_Handler();
  }
  if (!ui_is_valid_rtc_calendar(time, date))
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

static EPD_UC8179_Status draw_machine_received(void)
{
  char text[6] = "--:--";
  if (machine_received_valid) format_time_text(text, &machine_received_time);
  return EPD_UC8179_DrawTextField(epd_display, text, HOME_MACHINE_RECEIVED_X,
                                  HOME_MACHINE_RECEIVED_Y, HOME_MACHINE_RECEIVED_WIDTH,
                                  EPD_UC8179_TEXT_SIZE_16, EPD_UC8179_COLOR_BLACK);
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

static EPD_UC8179_Status draw_measurement_fields(void)
{
  const struct
  {
    uint16_t x;
    uint16_t y;
    bool valid;
    float value;
    uint8_t decimals;
  } fields[] =
  {
    {HOME_INDOOR_TEMP_X, HOME_INDOOR_TEMP_Y, measurements.indoor_valid, measurements.indoor_temperature, 1U},
    {HOME_INDOOR_HUM_X, HOME_INDOOR_HUM_Y, measurements.indoor_valid, measurements.indoor_humidity, 1U},
    {HOME_OUTDOOR_TEMP_X, HOME_OUTDOOR_TEMP_Y, measurements.outdoor_valid, measurements.outdoor_temperature, 1U},
    {HOME_OUTDOOR_HUM_X, HOME_OUTDOOR_HUM_Y, measurements.outdoor_valid, measurements.outdoor_humidity, 1U},
    {HOME_OUTDOOR_BATTERY_X, HOME_OUTDOOR_BATTERY_Y, measurements.outdoor_valid, measurements.outdoor_voltage, 2U},
    {HOME_ENGINE_TEMP_X, HOME_ENGINE_TEMP_Y, measurements.machine_am_valid, measurements.machine_temperature, 1U},
    {HOME_ENGINE_HUM_X, HOME_ENGINE_HUM_Y, measurements.machine_am_valid, measurements.machine_humidity, 1U},
    {HOME_ENGINE_BATTERY_X, HOME_ENGINE_BATTERY_Y, measurements.machine_valid, measurements.machine_voltage, 2U}
  };

  for (uint8_t index = 0U; index < (uint8_t)(sizeof(fields) / sizeof(fields[0])); index++)
  {
    EPD_UC8179_Status status;
    if (fields[index].valid)
    {
      status = EPD_UC8179_DrawFloatField(epd_display, fields[index].value,
                                        fields[index].decimals, fields[index].x,
                                        fields[index].y, HOME_MEASUREMENT_WIDTH,
                                        EPD_UC8179_TEXT_SIZE_16,
                                        EPD_UC8179_COLOR_BLACK);
    }
    else
    {
      status = EPD_UC8179_DrawTextField(epd_display, "--", fields[index].x,
                                       fields[index].y, HOME_MEASUREMENT_WIDTH,
                                       EPD_UC8179_TEXT_SIZE_16,
                                       EPD_UC8179_COLOR_BLACK);
    }
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }
  return EPD_UC8179_OK;
}

static EPD_UC8179_Status draw_pump_fields(void)
{
  float difference = measurements.pump_temperature[0] - measurements.pump_temperature[1];
  const struct
  {
    uint16_t x, y, width;
    EPD_UC8179_TextSize size;
    bool valid;
    float value;
  } fields[] =
  {
    {HOME_PUMP_LEFT_X, HOME_PUMP_TOP_Y, HOME_PUMP_VALUE_WIDTH, EPD_UC8179_TEXT_SIZE_16, measurements.pump_valid[0], measurements.pump_temperature[0]},
    {HOME_PUMP_RIGHT_X, HOME_PUMP_TOP_Y, HOME_PUMP_VALUE_WIDTH, EPD_UC8179_TEXT_SIZE_16, measurements.pump_valid[1], measurements.pump_temperature[1]},
    {HOME_PUMP_LEFT_X, HOME_PUMP_BOTTOM_Y, HOME_PUMP_VALUE_WIDTH, EPD_UC8179_TEXT_SIZE_16, measurements.pump_valid[2], measurements.pump_temperature[2]},
    {HOME_PUMP_RIGHT_X, HOME_PUMP_BOTTOM_Y, HOME_PUMP_VALUE_WIDTH, EPD_UC8179_TEXT_SIZE_16, measurements.pump_valid[3], measurements.pump_temperature[3]},
    {HOME_PUMP_FLOW_X, HOME_PUMP_FLOW_Y, HOME_PUMP_FLOW_WIDTH, EPD_UC8179_TEXT_SIZE_8, measurements.pump_valid[0] && measurements.pump_valid[1], difference < 0.0f ? -difference : difference}
  };
  for (uint8_t i = 0U; i < (uint8_t)(sizeof(fields) / sizeof(fields[0])); ++i)
  {
    EPD_UC8179_Status status = fields[i].valid ?
        EPD_UC8179_DrawFloatField(epd_display, fields[i].value, 1U, fields[i].x,
                                 fields[i].y, fields[i].width, fields[i].size,
                                 EPD_UC8179_COLOR_BLACK) :
        EPD_UC8179_DrawTextField(epd_display, "--", fields[i].x, fields[i].y,
                                fields[i].width, fields[i].size, EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK) return status;
  }
  return EPD_UC8179_OK;
}

static EPD_UC8179_Status draw_floor_fields(void)
{
  for (uint8_t index = 0U; index < 8U; index++)
  {
    EPD_UC8179_Status status;
    if (floor_measurements[index].valid)
    {
      status = EPD_UC8179_DrawFloatField(epd_display,
                                        floor_measurements[index].temperature,
                                        1U, floor_x[index], HOME_FLOOR_Y, HOME_FLOOR_WIDTH,
                                        EPD_UC8179_TEXT_SIZE_16,
                                        EPD_UC8179_COLOR_BLACK);
    }
    else
    {
      status = EPD_UC8179_DrawTextField(epd_display, "--", floor_x[index],
                                       HOME_FLOOR_Y, HOME_FLOOR_WIDTH, EPD_UC8179_TEXT_SIZE_16,
                                       EPD_UC8179_COLOR_BLACK);
    }
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }
  return EPD_UC8179_OK;
}

#ifndef DEBUG
static void text_append(char *buffer, uint8_t *length, const char *text)
{
  while (*text != '\0' && *length < 31U) buffer[(*length)++] = *text++;
  buffer[*length] = '\0';
}

static void text_append_number(char *buffer, uint8_t *length, uint16_t value)
{
  char digits[5];
  uint8_t count = 0U;
  do { digits[count++] = (char)('0' + value % 10U); value /= 10U; } while (value != 0U && count < 5U);
  while (count != 0U && *length < 31U) buffer[(*length)++] = digits[--count];
  buffer[*length] = '\0';
}

static void text_append_target(char *buffer, uint8_t *length, int16_t tenths)
{
  text_append_number(buffer, length, (uint16_t)(tenths / 10));
  text_append(buffer, length, (tenths % 10) != 0 ? ".5" : ".0");
}

static EPD_UC8179_Status draw_heating_fields(void)
{
  char lines[4][32];
  uint8_t length;
  static const uint16_t line_y[4] = {282U, 306U, 330U, 354U};
  length = 0U; lines[0][0] = '\0';
  if (heating_view.enabled && heating_view.recommendation)
  {
    text_append(lines[0], &length, "HOSZIV. JAVASLAT: ");
    text_append_number(lines[0], &length, heating_view.recommended_c);
    text_append(lines[0], &length, "C");
  }
  else text_append(lines[0], &length, heating_view.enabled ? "FUTES OPTIMALIZALAS" : "FUTES OPT.: KI");
  length = 0U; lines[1][0] = '\0';
  text_append(lines[1], &length, "ELORE BECS:");
  if (heating_view.current_c != 0U)
  {
    text_append_number(lines[1], &length, heating_view.current_c);
    text_append(lines[1], &length, "C");
  }
  else text_append(lines[1], &length, "--");
  text_append(lines[1], &length, " BELSO CEL:");
  text_append_target(lines[1], &length, heating_view.target);
  text_append(lines[1], &length, "C");
  length = 0U; lines[2][0] = '\0';
  text_append(lines[2], &length, ho_defrost_text(heating_view.defrost_state));
  if (heating_view.defrost_state == HO_DF_NORMAL)
  {
    text_append(lines[2], &length, ": ");
    text_append(lines[2], &length, heating_view.reason);
  }
  length = 0U; lines[3][0] = '\0';
  text_append(lines[3], &length, "ADATSZINT ");
  text_append_number(lines[3], &length, heating_view.confidence);
  text_append(lines[3], &length, "/3 ERV. ORA ");
  text_append_number(lines[3], &length, heating_view.valid_hours);
  for (uint8_t i = 0U; i < 4U; ++i)
  {
    EPD_UC8179_Status status = EPD_UC8179_DrawTextField(epd_display, lines[i], 14U, line_y[i], 372U,
                                                       EPD_UC8179_TEXT_SIZE_16, EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK) return status;
  }
  return EPD_UC8179_OK;
}
#endif

static EPD_UC8179_Status draw_error_status(bool clear_unused_rows)
{
  uint8_t count = 0U;
  uint8_t line = 0U;
  EPD_UC8179_Status status;
  EPD_UC8179_TextSize size;

  for (uint8_t index = 0U; index < APP_UI_ERROR_COUNT; index++)
  {
    if (active_errors[index])
    {
      count++;
    }
  }
  size = (count > ERROR_LARGE_LINES) ? EPD_UC8179_TEXT_SIZE_8 :
                                      EPD_UC8179_TEXT_SIZE_16;
  if (count == 0U)
  {
    status = EPD_UC8179_DrawTextField(epd_display, status_ok,
                                      ERROR_TEXT_X, ERROR_TEXT_Y, ERROR_TEXT_WIDTH,
                                      size, EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }
  else
  {
    for (uint8_t index = 0U; index < APP_UI_ERROR_COUNT; index++)
    {
      if (active_errors[index])
      {
        status = EPD_UC8179_DrawTextField(epd_display, error_texts[index],
                                          ERROR_TEXT_X, ERROR_TEXT_Y + line * size,
                                          ERROR_TEXT_WIDTH, size, EPD_UC8179_COLOR_BLACK);
        if (status != EPD_UC8179_OK)
        {
          return status;
        }
        line++;
      }
    }
  }

  if (!clear_unused_rows) return EPD_UC8179_OK;

  /* A teljes hibaterulet frissuljon a torolt sorok utan is. */
  return EPD_UC8179_DrawTextField(epd_display, "",
                                  ERROR_TEXT_X,
                                  ERROR_TEXT_Y + (ERROR_LARGE_LINES - 1U) * EPD_UC8179_TEXT_SIZE_16,
                                  ERROR_TEXT_WIDTH, EPD_UC8179_TEXT_SIZE_16,
                                  EPD_UC8179_COLOR_BLACK);
}

static EPD_UC8179_Status draw_statistics(const RTC_DateTypeDef *date, bool detail)
{
  if (statistics_mode == APP_UI_STATISTICS_DEMO)
  {
    RTC_DateTypeDef demo_date = {0};
    demo_date.Year = statistics_demo[STATISTICS_DAYS - 1U].year;
    demo_date.Month = statistics_demo[STATISTICS_DAYS - 1U].month;
    demo_date.Date = statistics_demo[STATISTICS_DAYS - 1U].day;
    return StatisticsGraph_QueueView(epd_display, statistics_view, statistics_demo, NULL, NULL,
                                     &demo_date, true, detail);
  }
  return StatisticsGraph_QueueView(epd_display, statistics_view, Statistics_GetDays(),
                                   statistics_machine, statistics_hx, date, false, detail);
}

static EPD_UC8179_Status refresh_error_status(void)
{
  EPD_UC8179_Status status =
      EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = draw_error_status(true);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_RefreshPartial(epd_display);
  if (status == EPD_UC8179_OK)
  {
    error_dirty = false;
  }
  return status;
}

static UI_SIZE_OPT EPD_UC8179_Status refresh_clock_fields(const RTC_TimeTypeDef *time,
                                             const RTC_DateTypeDef *date)
{
  char time_text[6];
  char date_text[32];
  EPD_UC8179_Status status;

  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  format_time_text(time_text, time);
  status = EPD_UC8179_DrawTextField(epd_display,
                                      time_text,
                                      HOME_TIME_X,
                                      HOME_TIME_Y,
                                      HOME_TIME_WIDTH,
                                      EPD_UC8179_TEXT_SIZE_32,
                                      EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  if (!format_date_text(date_text, date))
  {
    return EPD_UC8179_INVALID_TEXT;
  }
  status = EPD_UC8179_DrawTextField(epd_display,
                                      date_text,
                                      HOME_DATE_X,
                                      HOME_DATE_Y,
                                      HOME_DATE_WIDTH,
                                      EPD_UC8179_TEXT_SIZE_16,
                                      EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = draw_measurement_fields();
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = draw_error_status(true);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  return EPD_UC8179_RefreshPartial(epd_display);
}

static UI_SIZE_OPT EPD_UC8179_Status update_clock_display(void)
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

  if (refresh_time || refresh_date || measurements_dirty)
  {
    status = refresh_clock_fields(&current_time, &current_date);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
    remember_displayed_rtc(&current_time, &current_date);
    measurements_dirty = false;
    error_dirty = false;
  }
  if (machine_received_dirty)
  {
    status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK) return status;
    status = draw_machine_received();
    if (status != EPD_UC8179_OK) return status;
    status = EPD_UC8179_RefreshPartial(epd_display);
    if (status != EPD_UC8179_OK) return status;
    machine_received_dirty = false;
    displayed_machine_received_valid = machine_received_valid;
    displayed_machine_received_hour = machine_received_time.Hours;
    displayed_machine_received_minute = machine_received_time.Minutes;
  }
  if (pump_dirty)
  {
    status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK) return status;
    status = draw_pump_fields();
    if (status != EPD_UC8179_OK) return status;
    status = EPD_UC8179_RefreshPartial(epd_display);
    if (status != EPD_UC8179_OK) return status;
    pump_dirty = false;
  }
  if (statistics_mode == APP_UI_STATISTICS_LIVE && (statistics_dirty || refresh_date))
  {
    status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK) return status;
    status = draw_statistics(&current_date, false);
    if (status != EPD_UC8179_OK) return status;
    status = EPD_UC8179_RefreshPartial(epd_display);
    if (status != EPD_UC8179_OK) return status;
    statistics_dirty = false;
  }
  if (floor_dirty)
  {
    status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
    status = draw_floor_fields();
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
    status = EPD_UC8179_RefreshPartial(epd_display);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
    floor_dirty = false;
  }
#ifndef DEBUG
  if (heating_dirty)
  {
    status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK) return status;
    status = draw_heating_fields();
    if (status != EPD_UC8179_OK) return status;
    status = EPD_UC8179_RefreshPartial(epd_display);
    if (status != EPD_UC8179_OK) return status;
    heating_dirty = false;
  }
#endif
  return EPD_UC8179_OK;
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

  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  if (refresh_time)
  {
    format_time_text(time_text, &settings_time);
    status = EPD_UC8179_DrawTextField(epd_display,
                                      time_text,
                                      SETTINGS_TIME_X,
                                      SETTINGS_TIME_Y,
                                      SETTINGS_TIME_WIDTH,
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
    status = EPD_UC8179_DrawTextField(epd_display,
                                      date_text,
                                      SETTINGS_DATE_X,
                                      SETTINGS_DATE_Y,
                                      SETTINGS_DATE_WIDTH,
                                      EPD_UC8179_TEXT_SIZE_48,
                                      EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK)
    {
      return status;
    }
  }

  return EPD_UC8179_RefreshPartial(epd_display);
}

static EPD_UC8179_Status refresh_full_frame(void)
{
  EPD_UC8179_Status status = EPD_UC8179_Refresh(epd_display);
  if (status == EPD_UC8179_OK) last_full_refresh = HAL_GetTick();
  return status;
}

static UI_SIZE_OPT EPD_UC8179_Status draw_settings_page(void)
{
  static const struct
  {
    const char *text;
    uint16_t x;
    uint16_t y;
    EPD_UC8179_TextSize size;
  } labels[] =
  {
    {"ORA / DATUM BEALLITAS", SETTINGS_TITLE_X, SETTINGS_TITLE_Y, EPD_UC8179_TEXT_SIZE_24},
    {"+", SETTINGS_HOUR_LABEL_X, SETTINGS_TIME_PLUS_Y, EPD_UC8179_TEXT_SIZE_32},
    {"+", SETTINGS_MINUTE_LABEL_X, SETTINGS_TIME_PLUS_Y, EPD_UC8179_TEXT_SIZE_32},
    {"-", SETTINGS_HOUR_LABEL_X, SETTINGS_TIME_MINUS_Y, EPD_UC8179_TEXT_SIZE_32},
    {"-", SETTINGS_MINUTE_LABEL_X, SETTINGS_TIME_MINUS_Y, EPD_UC8179_TEXT_SIZE_32},
    {"+", SETTINGS_YEAR_LABEL_X, SETTINGS_DATE_PLUS_Y, EPD_UC8179_TEXT_SIZE_24},
    {"+", SETTINGS_MONTH_LABEL_X, SETTINGS_DATE_PLUS_Y, EPD_UC8179_TEXT_SIZE_24},
    {"+", SETTINGS_DAY_LABEL_X, SETTINGS_DATE_PLUS_Y, EPD_UC8179_TEXT_SIZE_24},
    {"-", SETTINGS_YEAR_LABEL_X, SETTINGS_DATE_MINUS_Y, EPD_UC8179_TEXT_SIZE_24},
    {"-", SETTINGS_MONTH_LABEL_X, SETTINGS_DATE_MINUS_Y, EPD_UC8179_TEXT_SIZE_24},
    {"-", SETTINGS_DAY_LABEL_X, SETTINGS_DATE_MINUS_Y, EPD_UC8179_TEXT_SIZE_24},
    {"MENTES", SETTINGS_SAVE_LABEL_X, SETTINGS_SAVE_LABEL_Y, EPD_UC8179_TEXT_SIZE_16},
    {"<", SETTINGS_BACK_LABEL_X, SETTINGS_BACK_LABEL_Y, EPD_UC8179_TEXT_SIZE_32}
  };
  char time_text[6];
  char date_text[11];
  EPD_UC8179_Status status;

  format_time_text(time_text, &settings_time);
  format_numeric_date_text(date_text, &settings_date);

  status = EPD_UC8179_SetSolidPageBackground(epd_display,
                                             EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  for (uint8_t index = 0U;
       index < (uint8_t)(sizeof(labels) / sizeof(labels[0]));
       index++)
  {
    status = EPD_UC8179_DrawText(epd_display,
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

  status = EPD_UC8179_DrawTextField(epd_display,
                                    time_text,
                                    SETTINGS_TIME_X,
                                    SETTINGS_TIME_Y,
                                    SETTINGS_TIME_WIDTH,
                                    EPD_UC8179_TEXT_SIZE_NUMERIC_FIT,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_DrawTextField(epd_display,
                                    date_text,
                                    SETTINGS_DATE_X,
                                    SETTINGS_DATE_Y,
                                    SETTINGS_DATE_WIDTH,
                                    EPD_UC8179_TEXT_SIZE_48,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return refresh_full_frame();
}

static UI_SIZE_OPT EPD_UC8179_Status draw_first_page(void)
{
  RTC_TimeTypeDef current_time = {0};
  RTC_DateTypeDef current_date = {0};
  char time_text[6];
  char date_text[32];
  EPD_UC8179_Status status;

  read_current_rtc(&current_time, &current_date);
  if (!format_date_text(date_text, &current_date))
  {
    return EPD_UC8179_INVALID_TEXT;
  }
  format_time_text(time_text, &current_time);

  status = EPD_UC8179_SetPageBackground(epd_display,
                                        bg800x480_1bit,
                                        sizeof(bg800x480_1bit));
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }

  if (statistics_mode != APP_UI_STATISTICS_OFF)
  {
    status = draw_statistics(&current_date, false);
    if (status != EPD_UC8179_OK) return status;
  }
  status = EPD_UC8179_DrawTextField(epd_display,
                                    time_text,
                                    HOME_TIME_X,
                                    HOME_TIME_Y,
                                    HOME_TIME_WIDTH,
                                    EPD_UC8179_TEXT_SIZE_32,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = EPD_UC8179_DrawTextField(epd_display,
                                    date_text,
                                    HOME_DATE_X,
                                    HOME_DATE_Y,
                                    HOME_DATE_WIDTH,
                                    EPD_UC8179_TEXT_SIZE_16,
                                    EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = draw_error_status(false);
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = draw_measurement_fields();
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = draw_machine_received();
  if (status != EPD_UC8179_OK) return status;
  status = draw_floor_fields();
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  status = draw_pump_fields();
  if (status != EPD_UC8179_OK) return status;
#ifndef DEBUG
  status = draw_heating_fields();
  if (status != EPD_UC8179_OK) return status;
#endif

  status = refresh_full_frame();
  if (status == EPD_UC8179_OK)
  {
    remember_displayed_rtc(&current_time, &current_date);
    measurements_dirty = false;
    machine_received_dirty = false;
    displayed_machine_received_valid = machine_received_valid;
    displayed_machine_received_hour = machine_received_time.Hours;
    displayed_machine_received_minute = machine_received_time.Minutes;
    pump_dirty = false;
    floor_dirty = false;
#ifndef DEBUG
    heating_dirty = false;
#endif
    error_dirty = false;
    statistics_dirty = false;
  }
  return status;
}

static EPD_UC8179_Status draw_detail_clock(const RTC_TimeTypeDef *time)
{
  char text[6];
  format_time_text(text, time);
  return EPD_UC8179_DrawTextField(epd_display, text, HOME_TIME_X, HOME_TIME_Y,
                                   HOME_TIME_WIDTH, EPD_UC8179_TEXT_SIZE_32,
                                   EPD_UC8179_COLOR_BLACK);
}

static UI_SIZE_OPT EPD_UC8179_Status draw_statistics_page(void)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  EPD_UC8179_Status status;
  read_current_rtc(&time, &date);
  status = EPD_UC8179_SetSolidPageBackground(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = draw_detail_clock(&time);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_DrawText(epd_display, "STATISZTIKA", DETAIL_TITLE_X,
                               DETAIL_TITLE_Y, EPD_UC8179_TEXT_SIZE_16,
                               EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_DrawText(epd_display, "<", DETAIL_BACK_X, DETAIL_BACK_Y,
                               EPD_UC8179_TEXT_SIZE_32, EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK) return status;
  if (statistics_mode != APP_UI_STATISTICS_OFF)
  {
    status = EPD_UC8179_DrawText(epd_display, "KULSO: FOLYTONOS  BELSO: PONTOZOTT",
                               DETAIL_LEGEND_X, DETAIL_LEGEND_Y,
                               EPD_UC8179_TEXT_SIZE_8, EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK) return status;
    if (statistics_mode == APP_UI_STATISTICS_DEMO)
    {
      status = EPD_UC8179_DrawText(epd_display, "TESZT", DETAIL_DEMO_X, DETAIL_TITLE_Y,
                               EPD_UC8179_TEXT_SIZE_16, EPD_UC8179_COLOR_BLACK);
      if (status != EPD_UC8179_OK) return status;
    }
    status = draw_statistics(&date, true);
  }
  else
  {
    status = EPD_UC8179_DrawText(epd_display, "STATISZTIKA KIKAPCSOLVA", 250U, 200U,
                               EPD_UC8179_TEXT_SIZE_16, EPD_UC8179_COLOR_BLACK);
  }
  if (status != EPD_UC8179_OK) return status;
  status = refresh_full_frame();
  if (status == EPD_UC8179_OK)
  {
    remember_displayed_rtc(&time, &date);
    statistics_dirty = false;
  }
  return status;
}

static EPD_UC8179_Status update_statistics_page(void)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  EPD_UC8179_Status status;
  read_current_rtc(&time, &date);
  if (time.Hours != displayed_hour || time.Minutes != displayed_minute)
  {
    status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK) return status;
    status = draw_detail_clock(&time);
    if (status != EPD_UC8179_OK) return status;
    status = EPD_UC8179_RefreshPartial(epd_display);
    if (status != EPD_UC8179_OK) return status;
  }
  if (statistics_mode == APP_UI_STATISTICS_LIVE &&
      (statistics_dirty || date.Year != displayed_year ||
       date.Month != displayed_month || date.Date != displayed_date))
  {
    status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK) return status;
    status = draw_statistics(&date, true);
    if (status != EPD_UC8179_OK) return status;
    status = EPD_UC8179_RefreshPartial(epd_display);
    if (status != EPD_UC8179_OK) return status;
    statistics_dirty = false;
  }
  remember_displayed_rtc(&time, &date);
  return EPD_UC8179_OK;
}

static UI_SIZE_OPT EPD_UC8179_Status draw_config_page(void)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  const char *mode_text = (statistics_mode == APP_UI_STATISTICS_OFF) ? "KI" :
                          (statistics_mode == APP_UI_STATISTICS_DEMO) ? "DEMO" : "LIVE";
  char count_text[] = {(char)('0' + floor_sensor_count), '\0'};
  const struct { const char *text; uint16_t x, y; EPD_UC8179_TextSize size; } labels[] =
  {
    {"BEALLITASOK", DETAIL_TITLE_X, DETAIL_TITLE_Y, EPD_UC8179_TEXT_SIZE_16},
    {"STATISZTIKA", 70U, 112U, EPD_UC8179_TEXT_SIZE_24},
    {mode_text, 400U, 112U, EPD_UC8179_TEXT_SIZE_24},
    {"LED", 70U, 192U, EPD_UC8179_TEXT_SIZE_24},
    {led_enabled ? "BE" : "KI", 400U, 192U, EPD_UC8179_TEXT_SIZE_24},
    {"MEGJELENES", 70U, 272U, EPD_UC8179_TEXT_SIZE_24},
    {dark_mode ? "SOTET" : "VILAGOS", 400U, 272U, EPD_UC8179_TEXT_SIZE_24},
    {"DS18B20", 70U, 342U, EPD_UC8179_TEXT_SIZE_24},
    {count_text, 400U, 342U, EPD_UC8179_TEXT_SIZE_24},
    {"BELSO HOM. >", 70U, 400U, EPD_UC8179_TEXT_SIZE_16},
#ifndef DEBUG
    {"KULTERI >", 460U, 400U, EPD_UC8179_TEXT_SIZE_16},
    {"FUTES >", 358U, 400U, EPD_UC8179_TEXT_SIZE_16},
#endif
    {"RESET", 640U, 400U, EPD_UC8179_TEXT_SIZE_16},
    {"<", DETAIL_BACK_X, DETAIL_BACK_Y, EPD_UC8179_TEXT_SIZE_32}
  };
  EPD_UC8179_Status status;
  read_current_rtc(&time, &date);
  status = EPD_UC8179_SetSolidPageBackground(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = draw_detail_clock(&time);
  if (status != EPD_UC8179_OK) return status;
  for (uint8_t i = 0U; i < (uint8_t)(sizeof(labels) / sizeof(labels[0])); i++)
  {
    status = EPD_UC8179_DrawText(epd_display, labels[i].text, labels[i].x, labels[i].y,
                                 labels[i].size, EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK) return status;
  }
  status = refresh_full_frame();
  if (status == EPD_UC8179_OK) remember_displayed_rtc(&time, &date);
  return status;
}

static UI_SIZE_OPT EPD_UC8179_Status draw_indoor_offset_page(void)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  int16_t magnitude = indoor_offset < 0 ? (int16_t)-indoor_offset : indoor_offset;
  char value[] = {indoor_offset < 0 ? '-' : '+',
                  (char)('0' + magnitude / 100),
                  (char)('0' + (magnitude / 10) % 10), '.',
                  (char)('0' + magnitude % 10), 'C', '\0'};
  const struct { const char *text; uint16_t x, y; EPD_UC8179_TextSize size; } labels[] =
  {
    {"BELSO HOM. KORREKCIO", 200U, 12U, EPD_UC8179_TEXT_SIZE_16},
    {"-", 300U, 200U, EPD_UC8179_TEXT_SIZE_32},
    {value, 360U, 200U, EPD_UC8179_TEXT_SIZE_32},
    {"+", 560U, 200U, EPD_UC8179_TEXT_SIZE_32},
    {"VISSZA: MENTES ES UJ TANULAS", 100U, 380U, EPD_UC8179_TEXT_SIZE_16},
    {"<", DETAIL_BACK_X, DETAIL_BACK_Y, EPD_UC8179_TEXT_SIZE_32}
  };
  EPD_UC8179_Status status;
  read_current_rtc(&time, &date);
  status = EPD_UC8179_SetSolidPageBackground(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = draw_detail_clock(&time);
  if (status != EPD_UC8179_OK) return status;
  for (uint8_t i = 0U; i < (uint8_t)(sizeof(labels) / sizeof(labels[0])); ++i)
  {
    status = EPD_UC8179_DrawText(epd_display, labels[i].text, labels[i].x,
                                 labels[i].y, labels[i].size, EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK) return status;
  }
  status = refresh_full_frame();
  if (status == EPD_UC8179_OK) remember_displayed_rtc(&time, &date);
  return status;
}

static UI_SIZE_OPT EPD_UC8179_Status draw_large_clock(bool full)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  char time_text[6], date_text[11];
  EPD_UC8179_Status status;
  read_current_rtc(&time, &date);
  if (!full && time.Hours == displayed_hour && time.Minutes == displayed_minute &&
      date.Year == displayed_year && date.Month == displayed_month &&
      date.Date == displayed_date) return EPD_UC8179_OK;
  format_time_text(time_text, &time);
  format_numeric_date_text(date_text, &date);
  if (full)
  {
    status = EPD_UC8179_SetSolidPageBackground(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK) return status;
  }
  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_DrawTextField(epd_display, time_text, 40U, 156U, 720U,
                                   EPD_UC8179_TEXT_SIZE_192, EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_DrawTextField(epd_display, date_text, 220U, 400U, 360U,
                                   EPD_UC8179_TEXT_SIZE_48, EPD_UC8179_COLOR_BLACK);
  if (status != EPD_UC8179_OK) return status;
  status = full ? refresh_full_frame() : EPD_UC8179_RefreshPartial(epd_display);
  if (status == EPD_UC8179_OK) remember_displayed_rtc(&time, &date);
  return status;
}

#ifndef DEBUG
static EPD_UC8179_Status draw_machine_config_page(void)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  char interval[] = {(char)('0' + machine_interval / 10U),
                     (char)('0' + machine_interval % 10U), '\0'};
  char sensors[] = {(char)('0' + machine_sensors), '\0'};
  const char *state = machine_control_pending ? "VARAKOZAS..." :
                      machine_config_changed ? "VALTOZTATVA - ERINTSD: MENTES" :
                      machine_control_valid ? "BEALLITVA" :
                      machine_control_failed ? "NINCS VALASZ" : "ALLITSD BE, MAJD MENTES";
  static const char *const view_names[STAT_VIEW_COUNT] =
      {"KULSO+BELSO", "GEPHAZ+BELSO", "HOCSERELO", "KOMBINALT"};
  const struct { const char *text; uint16_t x, y; EPD_UC8179_TextSize size; } labels[] =
  {
    {"KULTERI BEALLITAS", 230U, 12U, EPD_UC8179_TEXT_SIZE_16},
    {"PERIODUS", 70U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {"-", 360U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {interval, 420U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {"+", 500U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {"PERC", 560U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {"SZENZOROK", 70U, 220U, EPD_UC8179_TEXT_SIZE_24},
    {"-", 360U, 220U, EPD_UC8179_TEXT_SIZE_24},
    {sensors, 430U, 220U, EPD_UC8179_TEXT_SIZE_24},
    {"+", 500U, 220U, EPD_UC8179_TEXT_SIZE_24},
    {"STAT NEZET", 70U, 300U, EPD_UC8179_TEXT_SIZE_24},
    {view_names[statistics_view], 360U, 300U, EPD_UC8179_TEXT_SIZE_24},
    {state, 70U, 365U, EPD_UC8179_TEXT_SIZE_16},
    {"UJRA", 70U, 410U, EPD_UC8179_TEXT_SIZE_16},
    {"MENTES", 420U, 410U, EPD_UC8179_TEXT_SIZE_16},
    {"<", DETAIL_BACK_X, DETAIL_BACK_Y, EPD_UC8179_TEXT_SIZE_32}
  };
  EPD_UC8179_Status status;
  read_current_rtc(&time, &date);
  status = EPD_UC8179_SetSolidPageBackground(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = draw_detail_clock(&time);
  if (status != EPD_UC8179_OK) return status;
  for (uint8_t i = 0U; i < (uint8_t)(sizeof(labels) / sizeof(labels[0])); ++i)
  {
    status = EPD_UC8179_DrawText(epd_display, labels[i].text, labels[i].x,
                                 labels[i].y, labels[i].size, EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK) return status;
  }
  status = refresh_full_frame();
  if (status == EPD_UC8179_OK)
  {
    remember_displayed_rtc(&time, &date);
    machine_config_dirty = false;
  }
  return status;
}

static void request_machine_control(uint8_t operation)
{
  machine_control_operation = operation;
  machine_control_request = true;
  machine_control_pending = true;
  machine_control_valid = false;
  machine_config_changed = false;
  machine_control_failed = false;
}

static EPD_UC8179_Status adjust_machine_config(const GT911_TouchPoint *point)
{
  if (point->x >= 50U && point->x <= 200U &&
      point->y >= 395U && point->y <= 445U)
  {
    request_machine_control(MACHINE_CONTROL_READ);
    return draw_machine_config_page();
  }
  if (point->x >= 50U && point->x <= 700U &&
      point->y >= 285U && point->y <= 345U)
  {
    statistics_view = (StatisticsView)((statistics_view + 1) % STAT_VIEW_COUNT);
    statistics_dirty = true;
    return draw_machine_config_page();
  }
  if (point->x >= 400U && point->x <= 600U &&
      point->y >= 395U && point->y <= 445U)
  {
    if (machine_control_pending) return EPD_UC8179_OK;
    request_machine_control(MACHINE_CONTROL_WRITE);
    return draw_machine_config_page();
  }
  if (machine_control_pending) return EPD_UC8179_OK;
  bool decrease = point->x >= 335U && point->x <= 400U;
  bool increase = point->x >= 480U && point->x <= 550U;
  if (!decrease && !increase) return EPD_UC8179_OK;
  if (point->y >= 100U && point->y <= 165U)
  {
    if (decrease && machine_interval > 1U) --machine_interval;
    else if (increase && machine_interval < MACHINE_MAX_INTERVAL) ++machine_interval;
    else return EPD_UC8179_OK;
  }
  else if (point->y >= 200U && point->y <= 265U)
  {
    if (decrease && machine_sensors > 0U) --machine_sensors;
    else if (increase && machine_sensors < MACHINE_MAX_SENSORS) ++machine_sensors;
    else return EPD_UC8179_OK;
  }
  else return EPD_UC8179_OK;
  machine_config_changed = true;
  return draw_machine_config_page();
}
static void request_heating_action(uint8_t action, int16_t value)
{
  heating_action = action;
  heating_action_value = value;
  heating_action_request = true;
}

static EPD_UC8179_Status draw_heating_page(void)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  char target[8];
  char supply[8];
  uint8_t length = 0U;
  const char *state = heating_clear_confirm ? "ERINTSD MEG: TORLES" :
                      "AJANLAT CSAK TAJEKOZTATO, NEM VEZEREL";
  const struct { const char *text; uint16_t x, y; EPD_UC8179_TextSize size; } labels[] =
  {
    {"FUTES BEALLITAS", 230U, 12U, EPD_UC8179_TEXT_SIZE_16},
    {"BELSO CEL", 70U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {"-", 360U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {target, 420U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {"+", 520U, 120U, EPD_UC8179_TEXT_SIZE_24},
    {"HOSZIV. BEALL.", 70U, 170U, EPD_UC8179_TEXT_SIZE_24},
    {"-", 360U, 170U, EPD_UC8179_TEXT_SIZE_24},
    {supply, 420U, 170U, EPD_UC8179_TEXT_SIZE_24},
    {"+", 520U, 170U, EPD_UC8179_TEXT_SIZE_24},
    {"OPTIMALIZALAS", 70U, 220U, EPD_UC8179_TEXT_SIZE_24},
    {heating_view.enabled ? "BE" : "KI", 420U, 220U, EPD_UC8179_TEXT_SIZE_24},
    {"TANULT ADAT", 70U, 300U, EPD_UC8179_TEXT_SIZE_24},
    {"TORLES", 420U, 300U, EPD_UC8179_TEXT_SIZE_24},
    {state, 70U, 380U, EPD_UC8179_TEXT_SIZE_16},
    {"<", DETAIL_BACK_X, DETAIL_BACK_Y, EPD_UC8179_TEXT_SIZE_32}
  };
  EPD_UC8179_Status status;
  text_append_target(target, &length, heating_view.target);
  text_append(target, &length, "C");
  length = 0U;
  text_append_number(supply, &length, heating_view.supply_setpoint_c);
  text_append(supply, &length, "C");
  read_current_rtc(&time, &date);
  status = EPD_UC8179_SetSolidPageBackground(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
  if (status != EPD_UC8179_OK) return status;
  status = draw_detail_clock(&time);
  if (status != EPD_UC8179_OK) return status;
  for (uint8_t i = 0U; i < (uint8_t)(sizeof(labels) / sizeof(labels[0])); ++i)
  {
    status = EPD_UC8179_DrawText(epd_display, labels[i].text, labels[i].x,
                                 labels[i].y, labels[i].size, EPD_UC8179_COLOR_BLACK);
    if (status != EPD_UC8179_OK) return status;
  }
  status = refresh_full_frame();
  if (status == EPD_UC8179_OK)
  {
    remember_displayed_rtc(&time, &date);
    heating_dirty = false;
  }
  return status;
}

static EPD_UC8179_Status adjust_heating_config(const GT911_TouchPoint *point)
{
  bool was_confirming = heating_clear_confirm;
  heating_clear_confirm = false;
  if (point->y >= 285U && point->y <= 345U && point->x >= 50U && point->x <= 700U)
  {
    if (was_confirming) request_heating_action(APP_UI_HEATING_CLEAR, 0);
    else heating_clear_confirm = true;
    return draw_heating_page();
  }
  if (point->y >= 200U && point->y <= 265U && point->x >= 50U && point->x <= 700U)
  {
    heating_view.enabled = !heating_view.enabled;
    request_heating_action(APP_UI_HEATING_SET_ENABLED, heating_view.enabled ? 1 : 0);
    return draw_heating_page();
  }
  if (point->y >= 166U && point->y <= 199U)
  {
    int16_t supply = heating_view.supply_setpoint_c;
    if (point->x >= 335U && point->x <= 400U) supply--;
    else if (point->x >= 500U && point->x <= 600U) supply++;
    if (supply >= HO_SUPPLY_MIN_C && supply <= HO_SUPPLY_MAX_C &&
        supply != heating_view.supply_setpoint_c)
    {
      heating_view.supply_setpoint_c = (uint8_t)supply;
      request_heating_action(APP_UI_HEATING_SET_SUPPLY, supply);
      return draw_heating_page();
    }
  }
  if (point->y >= 100U && point->y <= 165U)
  {
    int16_t target = heating_view.target;
    if (point->x >= 335U && point->x <= 400U) target = (int16_t)(target - HO_TARGET_STEP);
    else if (point->x >= 500U && point->x <= 600U) target = (int16_t)(target + HO_TARGET_STEP);
    if (target >= HO_TARGET_MIN && target <= HO_TARGET_MAX && target != heating_view.target)
    {
      heating_view.target = target;
      request_heating_action(APP_UI_HEATING_SET_TARGET, target);
      return draw_heating_page();
    }
  }
  return was_confirming ? draw_heating_page() : EPD_UC8179_OK;
}
#endif

static EPD_UC8179_Status update_config_page(void)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  EPD_UC8179_Status status;
  read_current_rtc(&time, &date);
  if (time.Hours != displayed_hour || time.Minutes != displayed_minute)
  {
    status = EPD_UC8179_BeginFrame(epd_display, EPD_UC8179_COLOR_WHITE);
    if (status != EPD_UC8179_OK) return status;
    status = draw_detail_clock(&time);
    if (status != EPD_UC8179_OK) return status;
    status = EPD_UC8179_RefreshPartial(epd_display);
    if (status != EPD_UC8179_OK) return status;
  }
  remember_displayed_rtc(&time, &date);
  return EPD_UC8179_OK;
}

static UI_SIZE_OPT EPD_UC8179_Status adjust_config(const GT911_TouchPoint *point)
{
  if (point->x < CONFIG_ROW_X_MIN || point->x > CONFIG_ROW_X_MAX)
    return EPD_UC8179_OK;
  if (point->y >= CONFIG_MODE_Y_MIN && point->y <= CONFIG_MODE_Y_MAX)
  {
    statistics_mode = (statistics_mode == APP_UI_STATISTICS_OFF) ? APP_UI_STATISTICS_DEMO :
                      (statistics_mode == APP_UI_STATISTICS_DEMO) ? APP_UI_STATISTICS_LIVE :
                                                                   APP_UI_STATISTICS_OFF;
    statistics_dirty = true;
    if (statistics_mode != APP_UI_STATISTICS_LIVE)
      AppUI_SetPeripheralError(APP_UI_ERROR_STATISTICS, false);
  }
  else if (point->y >= CONFIG_LED_Y_MIN && point->y <= CONFIG_LED_Y_MAX)
    led_enabled = !led_enabled;
  else if (point->y >= CONFIG_THEME_Y_MIN && point->y <= CONFIG_THEME_Y_MAX)
  {
    EPD_UC8179_Status status = EPD_UC8179_SetInverted(epd_display, !dark_mode);
    if (status != EPD_UC8179_OK) return status;
    dark_mode = !dark_mode;
  }
  else if (point->y >= CONFIG_FLOOR_Y_MIN && point->y <= CONFIG_FLOOR_Y_MAX)
    floor_sensor_count = floor_sensor_count == APP_UI_FLOOR_SENSOR_MAX ? 0U :
                         (uint8_t)(floor_sensor_count + 1U);
  else return EPD_UC8179_OK;
  return draw_config_page();
}

static SettingsField settings_field_for_touch(const GT911_TouchPoint *point,
                                              int8_t *direction)
{
  bool time_row;
  bool date_row;

  if ((point->y >= SETTINGS_TIME_PLUS_Y_MIN) && (point->y <= SETTINGS_TIME_PLUS_Y_MAX))
  {
    *direction = 1;
    time_row = true;
    date_row = false;
  }
  else if ((point->y >= SETTINGS_TIME_MINUS_Y_MIN) && (point->y <= SETTINGS_TIME_MINUS_Y_MAX))
  {
    *direction = -1;
    time_row = true;
    date_row = false;
  }
  else if ((point->y >= SETTINGS_DATE_PLUS_Y_MIN) && (point->y <= SETTINGS_DATE_PLUS_Y_MAX))
  {
    *direction = 1;
    time_row = false;
    date_row = true;
  }
  else if ((point->y >= SETTINGS_DATE_MINUS_Y_MIN) && (point->y <= SETTINGS_DATE_MINUS_Y_MAX))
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
    if ((point->x >= SETTINGS_HOUR_X_MIN) && (point->x <= SETTINGS_HOUR_X_MAX))
    {
      return SETTINGS_FIELD_HOUR;
    }
    if ((point->x >= SETTINGS_MINUTE_X_MIN) && (point->x <= SETTINGS_MINUTE_X_MAX))
    {
      return SETTINGS_FIELD_MINUTE;
    }
  }
  if (date_row)
  {
    if ((point->x >= SETTINGS_YEAR_X_MIN) && (point->x <= SETTINGS_YEAR_X_MAX))
    {
      return SETTINGS_FIELD_YEAR;
    }
    if ((point->x >= SETTINGS_MONTH_X_MIN) && (point->x <= SETTINGS_MONTH_X_MAX))
    {
      return SETTINGS_FIELD_MONTH;
    }
    if ((point->x >= SETTINGS_DAY_X_MIN) && (point->x <= SETTINGS_DAY_X_MAX))
    {
      return SETTINGS_FIELD_DAY;
    }
  }
  return SETTINGS_FIELD_NONE;
}

static UI_SIZE_OPT EPD_UC8179_Status adjust_settings_value(SettingsField field,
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
    if (HAL_RTC_SetDate(ui_rtc, &settings_date, RTC_FORMAT_BIN) != HAL_OK)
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
    if (HAL_RTC_SetTime(ui_rtc, &settings_time, RTC_FORMAT_BIN) != HAL_OK)
    {
      Error_Handler();
    }
  }

  settings_dirty_fields = 0U;
  current_page = APP_PAGE_HOME;
  return draw_first_page();
}

static UI_SIZE_OPT EPD_UC8179_Status process_touch_frame(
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

    if (current_page == APP_PAGE_LARGE_CLOCK)
    {
      current_page = APP_PAGE_HOME;
      return draw_first_page();
    }
    if (current_page == APP_PAGE_HOME &&
        point->x >= HOME_TIME_X && point->x < HOME_TIME_X + HOME_TIME_WIDTH &&
        point->y >= HOME_TIME_Y && point->y < HOME_TIME_Y + EPD_UC8179_TEXT_SIZE_32)
    {
      current_page = APP_PAGE_LARGE_CLOCK;
      return draw_large_clock(true);
    }
    if ((current_page == APP_PAGE_HOME) &&
        (point->x >= HOME_CLOCK_BUTTON_X_MIN) && (point->x <= HOME_CLOCK_BUTTON_X_MAX) &&
        (point->y >= HOME_CLOCK_BUTTON_Y_MIN) && (point->y <= HOME_CLOCK_BUTTON_Y_MAX))
    {
      return open_settings_page();
    }
    if ((current_page == APP_PAGE_HOME) &&
        (point->x >= HOME_GRAPH_X_MIN) && (point->x <= HOME_GRAPH_X_MAX) &&
        (point->y >= HOME_GRAPH_Y_MIN) && (point->y <= HOME_GRAPH_Y_MAX))
    {
      current_page = APP_PAGE_STATISTICS;
      return draw_statistics_page();
    }
    if ((current_page == APP_PAGE_HOME) &&
        (point->x >= HOME_BUTTON_2_X_MIN) && (point->x <= HOME_BUTTON_2_X_MAX) &&
        (point->y >= HOME_BUTTON_2_Y_MIN) && (point->y <= HOME_BUTTON_2_Y_MAX))
    {
      current_page = APP_PAGE_CONFIG;
      return draw_config_page();
    }
    if ((current_page == APP_PAGE_STATISTICS || current_page == APP_PAGE_CONFIG) &&
        (point->x >= DETAIL_BACK_X_MIN) && (point->x <= DETAIL_BACK_X_MAX) &&
        (point->y >= DETAIL_BACK_Y_MIN) && (point->y <= DETAIL_BACK_Y_MAX))
    {
      current_page = APP_PAGE_HOME;
      return draw_first_page();
    }
#ifndef DEBUG
    if (current_page == APP_PAGE_MACHINE_CONFIG)
    {
      if (point->x >= DETAIL_BACK_X_MIN && point->x <= DETAIL_BACK_X_MAX &&
          point->y >= DETAIL_BACK_Y_MIN && point->y <= DETAIL_BACK_Y_MAX)
      {
        current_page = APP_PAGE_CONFIG;
        return draw_config_page();
      }
      return adjust_machine_config(point);
    }
    if (current_page == APP_PAGE_HEATING_CONFIG)
    {
      if (point->x >= DETAIL_BACK_X_MIN && point->x <= DETAIL_BACK_X_MAX &&
          point->y >= DETAIL_BACK_Y_MIN && point->y <= DETAIL_BACK_Y_MAX)
      {
        heating_clear_confirm = false;
        current_page = APP_PAGE_CONFIG;
        return draw_config_page();
      }
      return adjust_heating_config(point);
    }
#endif
    if (current_page == APP_PAGE_INDOOR_OFFSET)
    {
      if (point->x >= DETAIL_BACK_X_MIN && point->x <= DETAIL_BACK_X_MAX &&
          point->y >= DETAIL_BACK_Y_MIN && point->y <= DETAIL_BACK_Y_MAX)
      {
        indoor_offset_request = indoor_offset != saved_indoor_offset;
        saved_indoor_offset = indoor_offset;
        current_page = APP_PAGE_CONFIG;
        return draw_config_page();
      }
      if (point->y >= 180U && point->y <= 250U)
      {
        if (point->x >= 270U && point->x <= 340U && indoor_offset > HO_INDOOR_OFFSET_MIN)
          --indoor_offset;
        else if (point->x >= 540U && point->x <= 610U && indoor_offset < HO_INDOOR_OFFSET_MAX)
          ++indoor_offset;
        else return EPD_UC8179_OK;
        return draw_indoor_offset_page();
      }
      return EPD_UC8179_OK;
    }
    if (current_page == APP_PAGE_CONFIG)
    {
      if (point->x >= 50U && point->x <= 240U &&
          point->y >= 390U && point->y <= 435U)
      {
        current_page = APP_PAGE_INDOOR_OFFSET;
        return draw_indoor_offset_page();
      }
#ifndef DEBUG
      if (point->x >= 350U && point->x <= 435U &&
          point->y >= 390U && point->y <= 435U)
      {
        current_page = APP_PAGE_HEATING_CONFIG;
        return draw_heating_page();
      }
      if (point->x >= 440U && point->x <= 600U &&
          point->y >= 390U && point->y <= 435U)
      {
        current_page = APP_PAGE_MACHINE_CONFIG;
        return draw_machine_config_page();
      }
#endif
      if (point->x >= 620U && point->x <= 740U &&
          point->y >= 390U && point->y <= 435U)
      {
        NVIC_SystemReset();
      }
      return adjust_config(point);
    }
    if ((current_page == APP_PAGE_CLOCK_SETTINGS) &&
        (point->x >= SETTINGS_BACK_X_MIN) && (point->x <= SETTINGS_BACK_X_MAX) &&
        (point->y >= SETTINGS_BACK_Y_MIN) && (point->y <= SETTINGS_BACK_Y_MAX))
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


EPD_UC8179_Status AppUI_Init(EPD_UC8179 *display, RTC_HandleTypeDef *rtc)
{
  if ((display == NULL) || (rtc == NULL))
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }

  epd_display = display;
  ui_rtc = rtc;
  current_page = APP_PAGE_HOME;
  machine_received_valid = false;
  machine_received_dirty = false;
  displayed_machine_received_valid = false;
  touch_contact_active = false;
  settings_dirty_fields = 0U;
  return draw_first_page();
}

void AppUI_SetPeripheralError(AppUI_PeripheralError error, bool active)
{
  if ((error < APP_UI_ERROR_NRF_INIT) || (error >= APP_UI_ERROR_COUNT))
  {
    Error_Handler();
    return;
  }
  if (active_errors[error] != active)
  {
    active_errors[error] = active;
    error_dirty = true;
  }
}

void AppUI_StatisticsChanged(void)
{
  statistics_dirty = true;
}

void AppUI_SetStatisticsSources(const StatisticsHxDay *hx, const Statistics_Day *machine)
{
  statistics_hx = hx;
  statistics_machine = machine;
}

AppUI_StatisticsMode AppUI_GetStatisticsMode(void) { return statistics_mode; }
bool AppUI_IsLedEnabled(void) { return led_enabled; }
uint8_t AppUI_GetFloorSensorCount(void) { return floor_sensor_count; }
void AppUI_SetIndoorOffset(int16_t offset)
{
  indoor_offset = offset;
  saved_indoor_offset = offset;
  indoor_offset_request = false;
}

bool AppUI_TakeIndoorOffset(int16_t *offset)
{
  if (!indoor_offset_request) return false;
  *offset = indoor_offset;
  indoor_offset_request = false;
  return true;
}

#ifndef DEBUG
bool AppUI_TakeMachineControl(uint8_t *operation, uint8_t *interval, uint8_t *sensors)
{
  if (!machine_control_request) return false;
  *operation = machine_control_operation;
  *interval = machine_interval;
  *sensors = machine_sensors;
  machine_control_request = false;
  return true;
}

void AppUI_SetMachineControlResult(bool valid, uint8_t interval, uint8_t sensors)
{
  machine_control_pending = false;
  machine_control_valid = valid;
  machine_control_failed = !valid;
  if (valid)
  {
    machine_interval = interval;
    machine_sensors = sensors;
  }
  machine_config_dirty = true;
}

void AppUI_SetHeating(const AppUI_HeatingView *view)
{
  if (view->enabled == heating_view.enabled && view->recommendation == heating_view.recommendation &&
      view->recommended_c == heating_view.recommended_c && view->current_c == heating_view.current_c &&
      view->confidence == heating_view.confidence && view->valid_hours == heating_view.valid_hours &&
      view->target == heating_view.target && view->supply_setpoint_c == heating_view.supply_setpoint_c &&
      view->reason == heating_view.reason && view->defrost_state == heating_view.defrost_state)
    return;
  heating_view = *view;
  heating_dirty = true;
}

bool AppUI_TakeHeatingAction(uint8_t *action, int16_t *value)
{
  if (!heating_action_request) return false;
  *action = heating_action;
  *value = heating_action_value;
  heating_action_request = false;
  return true;
}
#endif

void AppUI_SetIndoor(bool valid, float temperature, float humidity)
{
  measurements.indoor_valid = valid;
  measurements.indoor_temperature = temperature;
  measurements.indoor_humidity = humidity;
  measurements_dirty = true;
}

void AppUI_SetOutdoor(bool valid, float temperature, float humidity, float voltage)
{
  measurements.outdoor_valid = valid;
  measurements.outdoor_temperature = temperature;
  measurements.outdoor_humidity = humidity;
  measurements.outdoor_voltage = voltage;
  measurements_dirty = true;
}

void AppUI_SetMachine(bool am_valid, float temperature, float humidity, float voltage,
                      const bool sensor_valid[4], const float sensor_temperature[4])
{
  measurements.machine_valid = true;
  measurements.machine_am_valid = am_valid;
  measurements.machine_temperature = temperature;
  measurements.machine_humidity = humidity;
  measurements.machine_voltage = voltage;
  for (uint8_t i = 0U; i < 4U; ++i)
  {
    measurements.pump_valid[i] = sensor_valid[i];
    measurements.pump_temperature[i] = sensor_temperature[i];
  }
  measurements_dirty = true;
  pump_dirty = true;
}

void AppUI_RecordMachineReception(void)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  if (HAL_RTC_GetTime(ui_rtc, &time, RTC_FORMAT_BIN) != HAL_OK ||
      HAL_RTC_GetDate(ui_rtc, &date, RTC_FORMAT_BIN) != HAL_OK ||
      !ui_is_valid_rtc_calendar(&time, &date))
  {
    AppUI_SetPeripheralError(APP_UI_ERROR_RTC, true);
    return;
  }
  AppUI_SetPeripheralError(APP_UI_ERROR_RTC, false);

  if (!machine_received_valid || time.Hours != machine_received_time.Hours ||
      time.Minutes != machine_received_time.Minutes)
  {
    machine_received_time = time;
    machine_received_valid = true;
    machine_received_dirty = !displayed_machine_received_valid ||
                             time.Hours != displayed_machine_received_hour ||
                             time.Minutes != displayed_machine_received_minute;
  }
}

EPD_UC8179_Status AppUI_SetFloor(uint8_t index, bool valid, float temperature)
{
  if (index >= APP_UI_FLOOR_SENSOR_MAX)
  {
    return EPD_UC8179_INVALID_ARGUMENT;
  }
  floor_measurements[index].valid = valid;
  floor_measurements[index].temperature = temperature;
  floor_dirty = true;
  return EPD_UC8179_OK;
}

EPD_UC8179_Status AppUI_ProcessTouchFrame(
    uint8_t point_count,
    const GT911_TouchPoint points[GT911_MAX_TOUCHES])
{
  return process_touch_frame(point_count, points);
}

EPD_UC8179_Status AppUI_Update(void)
{
  EPD_UC8179_Status status;
  if ((uint32_t)(HAL_GetTick() - last_full_refresh) >= FULL_REFRESH_INTERVAL_MS)
  {
    if (current_page == APP_PAGE_HOME) return draw_first_page();
    if (current_page == APP_PAGE_LARGE_CLOCK) return draw_large_clock(true);
    if (current_page == APP_PAGE_INDOOR_OFFSET) return draw_indoor_offset_page();
    if (current_page == APP_PAGE_CLOCK_SETTINGS)
    {
      status = update_settings_page();
      return status == EPD_UC8179_OK ? draw_settings_page() : status;
    }
    if (current_page == APP_PAGE_STATISTICS) return draw_statistics_page();
#ifndef DEBUG
    if (current_page == APP_PAGE_MACHINE_CONFIG) return draw_machine_config_page();
    if (current_page == APP_PAGE_HEATING_CONFIG) return draw_heating_page();
#endif
    return draw_config_page();
  }
  if (current_page == APP_PAGE_HOME)
  {
    status = update_clock_display();
  }
  else if (current_page == APP_PAGE_LARGE_CLOCK)
  {
    status = draw_large_clock(false);
  }
  else if (current_page == APP_PAGE_CLOCK_SETTINGS)
  {
    status = update_settings_page();
  }
  else if (current_page == APP_PAGE_STATISTICS)
  {
    status = update_statistics_page();
  }
#ifndef DEBUG
  else if (current_page == APP_PAGE_MACHINE_CONFIG)
  {
    status = machine_config_dirty ? draw_machine_config_page() : update_config_page();
  }
  else if (current_page == APP_PAGE_HEATING_CONFIG)
  {
    status = heating_dirty ? draw_heating_page() : update_config_page();
  }
#endif
  else
  {
    status = update_config_page();
  }
  if (status != EPD_UC8179_OK)
  {
    return status;
  }
  return (error_dirty && current_page == APP_PAGE_HOME) ?
         refresh_error_status() : EPD_UC8179_OK;
}

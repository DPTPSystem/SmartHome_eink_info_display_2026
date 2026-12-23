#include "statistics_graph.h"
#include "statistics_demo.h"
#include "statistics_config.h"
#include "app_ui.h"
#include "machine_control.h"
#include <string.h>

volatile int test_result;
static EPD_UC8179 display;
static uint8_t row[EPD_UC8179_WIDTH / 8U];
static uint8_t command;
static unsigned windows, sent_rows, full_rows;
static unsigned graph_refreshes;
static unsigned all_refreshes;
static unsigned full_refreshes;
static uint32_t tick;
static bool capture_ui_text;
static char captured_heating[4][64];
static char captured_supply[64];
static char captured_settings_time[64];
static char captured_large_time[16], captured_large_date[16], captured_offset[16];
static bool captured_clear_confirmation;
static bool first_data_row;
static uint8_t first_row_byte;
static uint8_t last_window[9];
static bool check_home_windows;
static bool chart_touched;
static unsigned home_windows, pump_windows;
static bool capture_screen;
static unsigned screen_row;
static unsigned inversion_phase;
static const uint8_t *home_background;
static bool clear_row_ok, full_graph_ok;
static RTC_TimeTypeDef now_time;
static RTC_DateTypeDef now_date;
static HAL_StatusTypeDef time_status = HAL_OK, date_status = HAL_OK;
static unsigned rtc_read_order;
static char captured_reception[16];
static bool reception_window_overlap;
static uint8_t reception_window[9];
static bool captured_rtc_error;

const Statistics_Day *Statistics_GetDays(void) { return statistics_demo; }
void Error_Handler(void) { test_result = -1; for (;;) {} }
uint32_t HAL_GetTick(void) { return tick; }
HAL_StatusTypeDef HAL_RTC_GetTime(RTC_HandleTypeDef *rtc, RTC_TimeTypeDef *time, uint32_t format)
{ (void)rtc; (void)format; rtc_read_order = rtc_read_order * 10U + 1U; *time = now_time; return time_status; }
HAL_StatusTypeDef HAL_RTC_GetDate(RTC_HandleTypeDef *rtc, RTC_DateTypeDef *date, uint32_t format)
{ (void)rtc; (void)format; rtc_read_order = rtc_read_order * 10U + 2U; *date = now_date; return date_status; }
HAL_StatusTypeDef HAL_RTC_SetTime(RTC_HandleTypeDef *rtc, RTC_TimeTypeDef *time, uint32_t format)
{ (void)rtc; (void)format; now_time = *time; return HAL_OK; }
HAL_StatusTypeDef HAL_RTC_SetDate(RTC_HandleTypeDef *rtc, RTC_DateTypeDef *date, uint32_t format)
{ (void)rtc; (void)format; now_date = *date; return HAL_OK; }

#define CHECK(expr) do { if (!(expr)) { test_result = __LINE__; return; } } while (0)

__attribute__((noinline)) void capture_preview(const uint8_t *pixels, uint16_t y)
{
  (void)pixels;
  (void)y;
  __asm volatile ("" ::: "memory");
}

__attribute__((noinline)) void capture_detail_screen(const uint8_t *pixels, uint16_t y)
{
  (void)pixels;
  (void)y;
  __asm volatile ("" ::: "memory");
}

__attribute__((noinline)) void capture_inversion(const uint8_t *pixels, uint16_t length,
                                                  unsigned phase)
{
  (void)pixels; (void)length; (void)phase;
  __asm volatile ("" ::: "memory");
}

static bool write_port(void *context, bool data, const uint8_t *bytes, uint16_t length)
{
  (void)context;
  if (data && command == 0x13U && inversion_phase != 0U)
    capture_inversion(bytes, length, inversion_phase);
  if (!data)
  {
    command = bytes[0];
    if (command == 0x10U) full_refreshes++;
    if (command == 0x13U && capture_ui_text)
    {
      for (uint8_t i = 0U; i < display.frame_item_count; ++i)
      {
        const EPD_UC8179_TextItem *item = &display.frame_items[i];
        if (item->x == 14U && item->y >= 282U && item->y <= 354U &&
            (item->y - 282U) % 24U == 0U)
          strcpy(captured_heating[(item->y - 282U) / 24U], item->text);
        if (item->x == 205U && item->y == 130U)
          strcpy(captured_settings_time, item->text);
        if (item->x == 40U && item->y == 156U &&
            item->size == EPD_UC8179_TEXT_SIZE_192)
          strcpy(captured_large_time, item->text);
        if (item->x == 220U && item->y == 400U &&
            item->size == EPD_UC8179_TEXT_SIZE_48)
          strcpy(captured_large_date, item->text);
        if (item->x == 360U && item->y == 200U &&
            item->size == EPD_UC8179_TEXT_SIZE_32)
          strcpy(captured_offset, item->text);
        if (item->x == 420U && item->y == 170U)
          strcpy(captured_supply, item->text);
        if (item->x == 421U && item->y == 241U &&
            item->field_width == 60U && item->size == EPD_UC8179_TEXT_SIZE_16)
          strcpy(captured_reception, item->text);
        if (strcmp(item->text, "ERINTSD MEG: TORLES") == 0)
          captured_clear_confirmation = true;
        if (strcmp(item->text, "RTC ERROR") == 0)
          captured_rtc_error = true;
      }
    }
    if (command == 0x13U) { all_refreshes++; first_data_row = true; }
    if (command == 0x13U && display.row_renderer != NULL) graph_refreshes++;
  }
  else if (command == 0x13U && first_data_row)
  {
    first_row_byte = bytes[0];
    first_data_row = false;
    if (length == EPD_UC8179_WIDTH / 8U)
    {
      if (capture_screen) capture_detail_screen(bytes, (uint16_t)screen_row++);
      if (full_rows == 12U) full_graph_ok = bytes[51] != 0xFFU;
      full_rows++;
    }
    else if (length == 49U)
    {
      if (sent_rows == 220U - STAT_GRAPH_Y)
        clear_row_ok = bytes[0] == 0x0FU && bytes[48] == 0xF8U;
      sent_rows++;
    }
  }
  else if (command == 0x90U && length == 9U)
  {
    uint16_t x0 = (uint16_t)(((uint16_t)bytes[0] << 8U) | bytes[1]);
    uint16_t x1 = (uint16_t)(((uint16_t)bytes[2] << 8U) | bytes[3]);
    uint16_t y0 = (uint16_t)(((uint16_t)bytes[4] << 8U) | bytes[5]);
    uint16_t y1 = (uint16_t)(((uint16_t)bytes[6] << 8U) | bytes[7]);
    memcpy(last_window, bytes, sizeof(last_window));
    if (x0 <= 487U && x1 >= 416U && y0 <= 256U && y1 >= 241U)
    {
      reception_window_overlap = true;
      memcpy(reception_window, bytes, sizeof(reception_window));
    }
    if (check_home_windows)
    {
      home_windows++;
      if (x0 < STAT_GRAPH_X + STAT_GRAPH_WIDTH && x1 >= STAT_GRAPH_X &&
          y0 < STAT_GRAPH_Y + STAT_GRAPH_HEIGHT && y1 >= STAT_GRAPH_Y)
        chart_touched = true;
      if (x0 <= 600U && x1 >= 729U && y0 <= 250U && y1 >= 383U)
        pump_windows++;
    }
    if (bytes[0] == 1U && bytes[1] == 144U && bytes[2] == 3U && bytes[3] == 23U &&
        bytes[4] == 0U && bytes[5] == 11U && bytes[6] == 0U && bytes[7] == 228U)
      windows++;
  }
  else if (command == 0x13U && length == 49U)
  {
    if (sent_rows == 220U - STAT_GRAPH_Y)
      clear_row_ok = bytes[0] == 0x0FU && bytes[48] == 0xF8U;
    sent_rows++;
  }
  else if (command == 0x13U && length == EPD_UC8179_WIDTH / 8U)
  {
    if (capture_screen) capture_detail_screen(bytes, (uint16_t)screen_row++);
    if (full_rows == 12U) full_graph_ok = bytes[51] != 0xFFU;
    full_rows++;
  }
  return true;
}

static bool not_busy(void *context) { (void)context; return false; }
static void delay(void *context, uint32_t milliseconds) { (void)context; (void)milliseconds; }
static void noop_row(void *context, uint8_t *pixels, uint16_t y)
{ (void)context; (void)pixels; (void)y; }

static bool pixel(uint16_t x)
{
  return (row[x / 8U] & (0x80U >> (x % 8U))) != 0U;
}

static void render(uint16_t y, uint8_t initial)
{
  memset(row, initial, sizeof(row));
  display.row_renderer(display.row_context, row, y);
}

static bool column_has_bar(uint16_t x)
{
  for (uint16_t y = 43U; y < 102U; y++)
  {
    if (y == 72U) continue;
    render(y, 0U);
    if (pixel(x)) return true;
  }
  return false;
}

static void run_ui_tests(void)
{
  static RTC_HandleTypeDef rtc;
  GT911_TouchPoint points[GT911_MAX_TOUCHES] = {{0}};
  memset(&display, 0, sizeof(display));
  display.initialized = true;
  display.port.write = write_port;
  display.port.is_busy = not_busy;
  display.port.delay_ms = delay;
  now_time.Hours = 10U; now_time.Minutes = 30U;
  now_date.Year = 26U; now_date.Month = 12U; now_date.Date = 10U;
  now_date.WeekDay = RTC_WEEKDAY_THURSDAY;
  graph_refreshes = 0U;
  CHECK(AppUI_Init(&display, &rtc) == EPD_UC8179_OK);
  home_background = display.page_background;
  check_home_windows = true;
  now_time.Minutes++;
  CHECK(AppUI_Update() == EPD_UC8179_OK);
  CHECK(!chart_touched && home_windows == 2U && pump_windows == 0U);
  {
    const bool valid[4] = {true, true, true, true};
    const float temperatures[4] = {21.0f, 20.0f, 19.0f, 18.0f};
    home_windows = pump_windows = 0U;
    AppUI_SetMachine(true, 23.0f, 40.0f, 3.6f, valid, temperatures);
    CHECK(AppUI_Update() == EPD_UC8179_OK);
    CHECK(!chart_touched && home_windows == 4U && pump_windows == 2U);
  }
  check_home_windows = false;
#if STATISTICS_MODE == STATISTICS_LIVE
  CHECK(graph_refreshes == 1U);
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 1U);
  AppUI_StatisticsChanged();
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 2U);
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 2U);
  now_date.Date = 11U; now_date.WeekDay = RTC_WEEKDAY_FRIDAY;
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 3U);
  points[0].x = 700U; points[0].y = 420U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  AppUI_StatisticsChanged();
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 3U);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 440U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(graph_refreshes == 4U);
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 4U);

  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 500U; points[0].y = 100U;
  capture_screen = true;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  capture_screen = false;
  CHECK(screen_row == EPD_UC8179_HEIGHT && graph_refreshes == 5U);
  now_time.Minutes++;
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 5U);
  CHECK(last_window[0] == 0U && last_window[1] == 40U &&
        last_window[2] == 0U && last_window[3] == 183U &&
        last_window[5] == 12U && last_window[7] == 43U);
  unsigned before_error = all_refreshes;
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_RX, true);
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before_error);
  AppUI_StatisticsChanged();
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 6U);
  CHECK(last_window[4] == 0U && last_window[5] == 52U &&
        last_window[6] == 1U && last_window[7] == 167U);
  now_date.Date++;
  CHECK(AppUI_Update() == EPD_UC8179_OK && graph_refreshes == 7U);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(graph_refreshes == 8U);
#else
#if STATISTICS_MODE == STATISTICS_DEMO
  CHECK(graph_refreshes == 1U);
#else
  CHECK(graph_refreshes == 0U);
#endif
  points[0].x = 500U; points[0].y = 100U;
  capture_screen = true;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  capture_screen = false;
  CHECK(screen_row == EPD_UC8179_HEIGHT);
#if STATISTICS_MODE == STATISTICS_DEMO
  CHECK(graph_refreshes == 2U);
#else
  CHECK(graph_refreshes == 0U);
#endif
  now_time.Minutes++;
  CHECK(AppUI_Update() == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
#endif
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 750U; points[0].y = 420U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(first_row_byte == 0xFFU && AppUI_IsLedEnabled());
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 500U; points[0].y = 405U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  {
    uint8_t operation, interval, sensors;
    CHECK(!AppUI_TakeMachineControl(&operation, &interval, &sensors));
    points[0].x = 100U; points[0].y = 420U;
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_TakeMachineControl(&operation, &interval, &sensors));
    CHECK(operation == MACHINE_CONTROL_READ);
    AppUI_SetMachineControlResult(true, 15U, 4U);
    CHECK(AppUI_Update() == EPD_UC8179_OK);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 510U; points[0].y = 130U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(!AppUI_TakeMachineControl(&operation, &interval, &sensors));
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 510U; points[0].y = 230U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(!AppUI_TakeMachineControl(&operation, &interval, &sensors));
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 500U; points[0].y = 420U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_TakeMachineControl(&operation, &interval, &sensors));
    CHECK(operation == MACHINE_CONTROL_WRITE && interval == 16U && sensors == 5U);
    AppUI_SetMachineControlResult(false, 0U, 0U);
    CHECK(AppUI_Update() == EPD_UC8179_OK);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 770U; points[0].y = 450U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  }
  {
    uint8_t action;
    int16_t value;
    capture_ui_text = true;
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 390U; points[0].y = 410U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(strcmp(captured_supply, "35C") == 0);
    CHECK(!AppUI_TakeHeatingAction(&action, &value));
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 550U; points[0].y = 130U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_TakeHeatingAction(&action, &value));
    CHECK(action == APP_UI_HEATING_SET_TARGET && value == 235);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 550U; points[0].y = 180U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_TakeHeatingAction(&action, &value));
    CHECK(action == APP_UI_HEATING_SET_SUPPLY && value == 36);
    CHECK(strcmp(captured_supply, "36C") == 0);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 370U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_TakeHeatingAction(&action, &value));
    CHECK(action == APP_UI_HEATING_SET_SUPPLY && value == 35);
    CHECK(strcmp(captured_supply, "35C") == 0);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 300U; points[0].y = 230U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_TakeHeatingAction(&action, &value));
    CHECK(action == APP_UI_HEATING_SET_ENABLED && value == 0);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].y = 310U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(!AppUI_TakeHeatingAction(&action, &value));
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_TakeHeatingAction(&action, &value));
    CHECK(action == APP_UI_HEATING_CLEAR);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 770U; points[0].y = 450U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    capture_ui_text = false;
  }  AppUI_StatisticsMode initial = AppUI_GetStatisticsMode();
  AppUI_StatisticsMode next = initial == APP_UI_STATISTICS_OFF ? APP_UI_STATISTICS_DEMO :
                              initial == APP_UI_STATISTICS_DEMO ? APP_UI_STATISTICS_LIVE :
                                                                  APP_UI_STATISTICS_OFF;
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 100U; points[0].y = 120U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_GetStatisticsMode() == next);
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_GetStatisticsMode() == next);
  for (unsigned i = 0U; i < 3U; i++)
  {
    next = next == APP_UI_STATISTICS_OFF ? APP_UI_STATISTICS_DEMO :
           next == APP_UI_STATISTICS_DEMO ? APP_UI_STATISTICS_LIVE : APP_UI_STATISTICS_OFF;
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_GetStatisticsMode() == next);
  }
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].y = 200U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(!AppUI_IsLedEnabled());
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].y = 280U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(display.inverted && first_row_byte == 0x00U);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  inversion_phase = 11U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  inversion_phase = 0U;
  CHECK(!display.inverted && first_row_byte == 0xFFU);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  CHECK(AppUI_GetFloorSensorCount() == 8U);
  points[0].x = 400U; points[0].y = 350U;
  for (uint8_t expected = 0U; expected <= 8U; expected++)
  {
    if (expected == 0U) inversion_phase = 12U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    inversion_phase = 0U;
    CHECK(AppUI_GetFloorSensorCount() == expected);
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_GetFloorSensorCount() == expected);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  }
  points[0].x = 770U; points[0].y = 450U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  unsigned before = all_refreshes;
  points[0].x = 398U; points[0].y = 6U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK && all_refreshes == before);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 399U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK && all_refreshes > before);
}

static void run_inversion_tests(void)
{
  RTC_DateTypeDef date = {0};
  date.Year = 26U; date.Month = 12U; date.Date = 10U;
  CHECK(home_background != NULL);
  CHECK(EPD_UC8179_SetPageBackground(&display, home_background,
                                    EPD_UC8179_WIDTH / 8U * EPD_UC8179_HEIGHT) == EPD_UC8179_OK);
  for (unsigned theme = 0U; theme < 3U; theme++)
  {
    CHECK(EPD_UC8179_SetInverted(&display, theme == 1U) == EPD_UC8179_OK);
    for (unsigned partial = 0U; partial < 2U; partial++)
    {
      CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
      CHECK(EPD_UC8179_DrawText(&display, "TEST 12:34", 40U, 15U,
                                EPD_UC8179_TEXT_SIZE_16, EPD_UC8179_COLOR_BLACK) == EPD_UC8179_OK);
      CHECK(StatisticsGraph_Queue(&display, statistics_demo, &date, true) == EPD_UC8179_OK);
      inversion_phase = 1U + theme * 2U + partial;
      EPD_UC8179_Status status = partial ? EPD_UC8179_RefreshPartial(&display) :
                                           EPD_UC8179_Refresh(&display);
      inversion_phase = 0U;
      CHECK(status == EPD_UC8179_OK);
    }
  }
}

static void run_clock_error_tests(void)
{
  GT911_TouchPoint points[GT911_MAX_TOUCHES] = {{0}};
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_RX, false);
  CHECK(AppUI_Update() == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 700U; points[0].y = 420U;
  inversion_phase = 7U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  inversion_phase = 0U;
  unsigned before = all_refreshes;
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_RX, true);
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  inversion_phase = 9U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  inversion_phase = 0U;
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 700U; points[0].y = 420U;
  inversion_phase = 8U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  inversion_phase = 0U;
  before = all_refreshes;
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_RX, false);
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  inversion_phase = 10U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  inversion_phase = 0U;
}

static void run_floor_position_tests(void)
{
  GT911_TouchPoint points[GT911_MAX_TOUCHES] = {{0}};
  for (unsigned phase = 13U; phase <= 14U; phase++)
  {
    if (phase == 14U)
    {
      CHECK(AppUI_SetFloor(0U, true, 12.3f) == EPD_UC8179_OK);
      CHECK(AppUI_SetFloor(1U, true, 24.5f) == EPD_UC8179_OK);
      inversion_phase = 15U;
      CHECK(AppUI_Update() == EPD_UC8179_OK);
      inversion_phase = 0U;
      CHECK(last_window[0] == 0U && last_window[1] == 32U &&
            last_window[2] == 2U && last_window[3] == 167U &&
            last_window[4] == 1U && last_window[5] == 188U &&
            last_window[6] == 1U && last_window[7] == 203U);
    }
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 700U; points[0].y = 420U;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
    points[0].x = 770U; points[0].y = 450U;
    inversion_phase = phase;
    CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
    inversion_phase = 0U;
  }
}

static void run_full_refresh_tests(void)
{
  static RTC_HandleTypeDef rtc;
  GT911_TouchPoint points[GT911_MAX_TOUCHES] = {{0}};
  AppUI_HeatingView view = {true, true, 32U, 31U, 2U, 120U, 230, 35U,
                            "BELSO HIDEG, EMELES", HO_DF_NORMAL};
  unsigned before;

  tick = 0xFFFFF000U;
  capture_ui_text = true;
  AppUI_SetHeating(&view);
  CHECK(AppUI_Init(&display, &rtc) == EPD_UC8179_OK);
  CHECK(strcmp(captured_heating[0], "HOSZIV. JAVASLAT: 32C") == 0);
  CHECK(strcmp(captured_heating[1], "ELORE BECS:31C BELSO CEL:23.0C") == 0);
  CHECK(strcmp(captured_heating[2], "NORMAL: BELSO HIDEG, EMELES") == 0);
  CHECK(strcmp(captured_heating[3], "ADATSZINT 2/3 ERV. ORA 120") == 0);

  {
    static const HoDefrostState states[] = {
      HO_DF_SUSPECTED, HO_DF_CONFIRMED, HO_DF_RECOVERY, HO_DF_UNAVAILABLE
    };
    static const char *const labels[] = {
      "LEOLVADAS GYANU", "LEOLVADAS IGAZOLT", "VISSZAALLAS", "NINCS ELEG ADAT"
    };
    view.recommendation = false;
    for (uint8_t i = 0U; i < 4U; ++i)
    {
      view.defrost_state = states[i];
      AppUI_SetHeating(&view);
      CHECK(AppUI_Update() == EPD_UC8179_OK);
      CHECK(strcmp(captured_heating[0], "FUTES OPTIMALIZALAS") == 0);
      CHECK(strcmp(captured_heating[2], labels[i]) == 0);
    }
    view.defrost_state = HO_DF_NORMAL;
    view.recommendation = true;
    AppUI_SetHeating(&view);
    CHECK(AppUI_Update() == EPD_UC8179_OK);
  }

  before = full_refreshes;
  tick += 3599999U;
  CHECK(AppUI_Update() == EPD_UC8179_OK && full_refreshes == before);
  tick++;
  CHECK(AppUI_Update() == EPD_UC8179_OK && full_refreshes == before + 1U);
  CHECK(AppUI_Update() == EPD_UC8179_OK && full_refreshes == before + 1U);

  tick += 1800000U;
  points[0].x = 750U; points[0].y = 420U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  before = full_refreshes;
  tick += 1800000U;
  CHECK(AppUI_Update() == EPD_UC8179_OK && full_refreshes == before);
  tick += 1800000U;
  CHECK(AppUI_Update() == EPD_UC8179_OK && full_refreshes == before + 1U);

  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 390U; points[0].y = 410U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 300U; points[0].y = 310U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  captured_clear_confirmation = false;
  tick += 3600000U;
  before = full_refreshes;
  CHECK(AppUI_Update() == EPD_UC8179_OK && full_refreshes == before + 1U);
  CHECK(captured_clear_confirmation);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  {
    uint8_t action;
    int16_t value;
    CHECK(AppUI_TakeHeatingAction(&action, &value) && action == APP_UI_HEATING_CLEAR);
  }
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 700U; points[0].y = 420U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 270U; points[0].y = 90U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  captured_settings_time[0] = '\0';
  tick += 3600000U;
  before = full_refreshes;
  CHECK(AppUI_Update() == EPD_UC8179_OK && full_refreshes == before + 1U);
  CHECK(strcmp(captured_settings_time, "11:32") == 0);
  capture_ui_text = false;
}

static void run_reception_tests(void)
{
  static RTC_HandleTypeDef rtc;
  const bool valid[4] = {true, true, true, true};
  const float temperatures[4] = {21.0f, 20.0f, 19.0f, 18.0f};
  GT911_TouchPoint points[GT911_MAX_TOUCHES] = {{0}};
  unsigned before;

  tick = 0U;
  now_time.Hours = 12U; now_time.Minutes = 34U;
  now_date.Year = 26U; now_date.Month = 12U; now_date.Date = 10U;
  now_date.WeekDay = RTC_WEEKDAY_THURSDAY;
  capture_ui_text = true;
  CHECK(AppUI_Init(&display, &rtc) == EPD_UC8179_OK);
  CHECK(strcmp(captured_reception, "--:--") == 0);

  rtc_read_order = 0U;
  time_status = HAL_ERROR;
  AppUI_RecordMachineReception();
  CHECK(rtc_read_order == 1U);
  time_status = HAL_OK; date_status = HAL_ERROR;
  rtc_read_order = 0U;
  AppUI_RecordMachineReception();
  CHECK(rtc_read_order == 12U);
  date_status = HAL_OK;
  now_date.Month = 0U;
  AppUI_RecordMachineReception();
  now_date.Month = 12U;
  before = all_refreshes;
  captured_rtc_error = false;
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before + 1U);
  CHECK(captured_rtc_error && strcmp(captured_reception, "--:--") == 0);

  rtc_read_order = 0U;
  AppUI_RecordMachineReception();
  CHECK(rtc_read_order == 12U);
  before = all_refreshes;
  reception_window_overlap = false;
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before + 2U);
  CHECK(reception_window_overlap && strcmp(captured_reception, "12:34") == 0);
  CHECK(reception_window[0] == 1U && reception_window[1] == 160U &&
        reception_window[2] == 1U && reception_window[3] == 231U &&
        reception_window[4] == 0U && reception_window[5] == 241U &&
        reception_window[6] == 1U && reception_window[7] == 0U);
  before = all_refreshes;
  AppUI_RecordMachineReception();
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before);
  now_time.Minutes = 35U;
  AppUI_RecordMachineReception();
  now_time.Minutes = 34U;
  AppUI_RecordMachineReception();
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before);

  AppUI_SetMachine(true, 23.0f, 40.0f, 3.6f, valid, temperatures);
  reception_window_overlap = false;
  CHECK(AppUI_Update() == EPD_UC8179_OK && !reception_window_overlap);
  now_time.Minutes = 35U;
  reception_window_overlap = false;
  CHECK(AppUI_Update() == EPD_UC8179_OK && !reception_window_overlap);

  date_status = HAL_ERROR;
  AppUI_RecordMachineReception();
  date_status = HAL_OK;
  tick += 3600000U;
  CHECK(AppUI_Update() == EPD_UC8179_OK);
  CHECK(strcmp(captured_reception, "12:34") == 0);

  points[0].x = 750U; points[0].y = 420U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  AppUI_RecordMachineReception();
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(strcmp(captured_reception, "12:35") == 0);
  before = all_refreshes;
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before);
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_INIT, true);
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_TX, true);
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_RX, true);
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_LISTEN, true);
  tick += 3600000U;
  CHECK(AppUI_Update() == EPD_UC8179_OK);
  CHECK(strcmp(captured_reception, "12:35") == 0);
  capture_ui_text = false;
}

static void run_large_clock_and_offset_tests(void)
{
  static RTC_HandleTypeDef rtc;
  GT911_TouchPoint points[GT911_MAX_TOUCHES] = {{0}};
  int16_t offset;
  unsigned before;
  tick = 0U;
  now_time.Hours = 23U; now_time.Minutes = 59U;
  now_date.Year = 26U; now_date.Month = 12U; now_date.Date = 31U;
  now_date.WeekDay = RTC_WEEKDAY_THURSDAY;
  capture_ui_text = true;
  AppUI_SetIndoorOffset(99);
  CHECK(AppUI_Init(&display, &rtc) == EPD_UC8179_OK);
  points[0].x = 100U; points[0].y = 25U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(strcmp(captured_large_time, "23:59") == 0 &&
        strcmp(captured_large_date, "2026-12-31") == 0);
  before = all_refreshes;
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes == before);
  now_time.Hours = 0U; now_time.Minutes = 0U;
  now_date.Year = 27U; now_date.Month = 1U; now_date.Date = 1U;
  now_date.WeekDay = RTC_WEEKDAY_FRIDAY;
  CHECK(AppUI_Update() == EPD_UC8179_OK && all_refreshes > before);
  CHECK(strcmp(captured_large_time, "00:00") == 0 &&
        strcmp(captured_large_date, "2027-01-01") == 0);
  tick += 3600000U;
  before = full_refreshes;
  CHECK(AppUI_Update() == EPD_UC8179_OK && full_refreshes == before + 1U);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 400U; points[0].y = 250U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 750U; points[0].y = 420U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 100U; points[0].y = 410U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(strcmp(captured_offset, "+09.9C") == 0);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 570U; points[0].y = 210U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(strcmp(captured_offset, "+10.0C") == 0);
  CHECK(!AppUI_TakeIndoorOffset(&offset));
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(strcmp(captured_offset, "+10.0C") == 0);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(AppUI_TakeIndoorOffset(&offset) && offset == 100);
  CHECK(!AppUI_TakeIndoorOffset(&offset));
  AppUI_SetIndoorOffset(-100);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 100U; points[0].y = 410U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(strcmp(captured_offset, "-10.0C") == 0);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 300U; points[0].y = 210U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(strcmp(captured_offset, "-10.0C") == 0);
  CHECK(AppUI_ProcessTouchFrame(0U, points) == EPD_UC8179_OK);
  points[0].x = 770U; points[0].y = 450U;
  CHECK(AppUI_ProcessTouchFrame(1U, points) == EPD_UC8179_OK);
  CHECK(!AppUI_TakeIndoorOffset(&offset));
  capture_ui_text = false;
}

static void run_tests(void)
{
  RTC_DateTypeDef date = {0};
  Statistics_Day sparse[STATISTICS_DAYS] = {0};
  display.initialized = true;
  display.page_background_loaded = true;
  display.page_background_color = EPD_UC8179_COLOR_BLACK;
  display.partial_mode_initialized = true;
  display.port.write = write_port;
  display.port.is_busy = not_busy;
  display.port.delay_ms = delay;

  date.Year = 26U; date.Month = 12U; date.Date = 10U;
  CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
  CHECK(EPD_UC8179_DrawRows(&display, 799U, 0U, 2U, 1U, NULL, NULL) == EPD_UC8179_INVALID_ARGUMENT);
  CHECK(EPD_UC8179_DrawRows(&display, 799U, 0U, 2U, 1U, noop_row, NULL) == EPD_UC8179_OUT_OF_BOUNDS);
  CHECK(StatisticsGraph_Queue(&display, statistics_demo, &date, true) == EPD_UC8179_OK);
  CHECK(EPD_UC8179_DrawRows(&display, 0U, 0U, 1U, 1U, display.row_renderer, NULL) == EPD_UC8179_QUEUE_FULL);
  CHECK(StatisticsGraph_Queue(&display, NULL, &date, false) == EPD_UC8179_QUEUE_FULL);
  CHECK(display.row_x == STAT_GRAPH_X && display.row_width == STAT_GRAPH_WIDTH);
  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    CHECK(column_has_bar((uint16_t)(443U + 11U * i)));
    CHECK(column_has_bar((uint16_t)(448U + 11U * i)));
  }
  for (uint16_t y = STAT_GRAPH_Y; y < STAT_GRAPH_Y + STAT_GRAPH_HEIGHT; y++)
  {
    render(y, 0U);
    capture_preview(row, y);
    render(y, 0xFFU);
    for (uint16_t x = 0U; x < STAT_GRAPH_X; x++) CHECK(pixel(x));
    for (uint16_t x = STAT_GRAPH_X + STAT_GRAPH_WIDTH; x < EPD_UC8179_WIDTH; x++) CHECK(pixel(x));
  }
  CHECK(EPD_UC8179_RefreshPartial(&display) == EPD_UC8179_OK);
  CHECK(windows == 2U && sent_rows == STAT_GRAPH_HEIGHT && clear_row_ok);
  CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
  CHECK(StatisticsGraph_QueueDetail(&display, statistics_demo, &date, true) == EPD_UC8179_OK);
  CHECK(display.row_x == STAT_GRAPH_DETAIL_X && display.row_y == STAT_GRAPH_DETAIL_Y);
  CHECK(display.row_width == STAT_GRAPH_DETAIL_WIDTH && display.row_height == STAT_GRAPH_DETAIL_HEIGHT);
  for (uint16_t y = STAT_GRAPH_DETAIL_Y; y < STAT_GRAPH_DETAIL_Y + STAT_GRAPH_DETAIL_HEIGHT; y++)
  {
    render(y, 0xFFU);
    for (uint16_t x = 0U; x < STAT_GRAPH_DETAIL_X; x++) CHECK(pixel(x));
    for (uint16_t x = STAT_GRAPH_DETAIL_X + STAT_GRAPH_DETAIL_WIDTH; x < EPD_UC8179_WIDTH; x++) CHECK(pixel(x));
  }
  for (uint8_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    int temp = (statistics_demo[i].outdoor_high + statistics_demo[i].outdoor_low) / 2;
    uint16_t y = (uint16_t)(218 - ((temp + 10) * 142 + 20) / 40);
    render(y, 0U);
    CHECK(pixel((uint16_t)(48U + 24U * i)));
  }
  CHECK(EPD_UC8179_RefreshPartial(&display) == EPD_UC8179_OK);
  CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
  CHECK(StatisticsGraph_Queue(&display, statistics_demo, &date, true) == EPD_UC8179_OK);
  display.page_background_loaded = false;
  full_rows = 0U;
  CHECK(EPD_UC8179_Refresh(&display) == EPD_UC8179_OK);
  CHECK(full_rows == EPD_UC8179_HEIGHT && full_graph_ok);
  display.page_background_loaded = true;
  display.partial_mode_initialized = true;

  /* Gyurutombben nem idorendben tarolt, evvaltaskori es hianyzo napok. */
  date.Year = 27U; date.Month = 1U; date.Date = 1U;
  sparse[23] = (Statistics_Day){26,12,31,STATISTICS_OUTDOOR_VALID,10,-10,80,40,0,0,0,0};
  sparse[3] = (Statistics_Day){27,1,1,STATISTICS_OUTDOOR_VALID,20,0,70,30,0,0,0,0};
  CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
  CHECK(StatisticsGraph_Queue(&display, sparse, &date, false) == EPD_UC8179_OK);
  CHECK(!column_has_bar(443U));
  CHECK(column_has_bar(443U + 29U * 11U));
  CHECK(column_has_bar(443U + 30U * 11U));
  render(52U, 0U); CHECK(!pixel(443U + 29U * 11U) && pixel(443U + 30U * 11U));
  render(100U, 0U); CHECK(pixel(443U + 29U * 11U) && !pixel(443U + 30U * 11U));
  CHECK(EPD_UC8179_RefreshPartial(&display) == EPD_UC8179_OK);

  date.Year = 24U; date.Month = 3U; date.Date = 1U;
  memset(sparse, 0, sizeof(sparse));
  sparse[0] = (Statistics_Day){24,2,29,STATISTICS_INDOOR_VALID,21,21,50,50,0,0,0,0};
  sparse[0].indoor_high = 21; sparse[0].indoor_low = 21;
  sparse[0].indoor_humidity_high = 50; sparse[0].indoor_humidity_low = 50;
  CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
  CHECK(StatisticsGraph_Queue(&display, sparse, &date, false) == EPD_UC8179_OK);
  CHECK(column_has_bar(448U + 29U * 11U));
  CHECK(EPD_UC8179_RefreshPartial(&display) == EPD_UC8179_OK);
  sparse[0].indoor_humidity_high = 101U;
  CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
  CHECK(StatisticsGraph_Queue(&display, sparse, &date, false) == EPD_UC8179_INVALID_NUMBER);
  date.Year = 25U; date.Month = 2U; date.Date = 29U;
  CHECK(StatisticsGraph_Queue(&display, sparse, &date, false) == EPD_UC8179_INVALID_ARGUMENT);

  /* Gephaz es hocserelo nezetek. */
  {
    static StatisticsHxDay hx[STATISTICS_DAYS];
    static Statistics_Day machine[STATISTICS_DAYS];
    Statistics_Day indoor_only[STATISTICS_DAYS] = {0};
    date.Year = 25U; date.Month = 3U; date.Date = 10U;
    hx[0] = (StatisticsHxDay){25, 3, 10, STATISTICS_HX_KNOWN | 0x05U, {400, 0, -120, 0}};
    machine[0] = (Statistics_Day){25, 3, 10, STATISTICS_OUTDOOR_VALID, 22, 18, 60, 40, 0, 0, 0, 0};
    indoor_only[0] = (Statistics_Day){25, 3, 10, STATISTICS_OUTDOOR_VALID, 30, 25, 80, 70, 0, 0, 0, 0};
    CHECK(StatisticsGraph_QueueView(&display, STAT_VIEW_EXCHANGER, NULL, NULL, hx, &date,
                                    false, false) == EPD_UC8179_OK);
    render(42U, 0U); CHECK(pixel(775U));
    render(172U, 0U); CHECK(pixel(773U) && !pixel(775U + 11U));
    render(128U, 0U); CHECK(!pixel(773U));
    CHECK(EPD_UC8179_RefreshPartial(&display) == EPD_UC8179_OK);
    CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
    CHECK(StatisticsGraph_QueueView(&display, STAT_VIEW_MACHINE, indoor_only, machine, NULL,
                                    &date, false, false) == EPD_UC8179_OK);
    CHECK(column_has_bar(773U));
    CHECK(EPD_UC8179_RefreshPartial(&display) == EPD_UC8179_OK);
    CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
    CHECK(StatisticsGraph_QueueView(&display, STAT_VIEW_MACHINE, indoor_only, NULL, NULL,
                                    &date, false, false) == EPD_UC8179_OK);
    CHECK(!column_has_bar(773U));
    CHECK(EPD_UC8179_RefreshPartial(&display) == EPD_UC8179_OK);
    CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
    CHECK(StatisticsGraph_QueueView(&display, STAT_VIEW_COMBINED, statistics_demo, NULL, hx,
                                    &date, true, true) == EPD_UC8179_OK);
    for (uint16_t y = 58U; y < 66U; y++)
      render(y, 0U);
    CHECK(EPD_UC8179_RefreshPartial(&display) == EPD_UC8179_OK);
    CHECK(EPD_UC8179_BeginFrame(&display, EPD_UC8179_COLOR_WHITE) == EPD_UC8179_OK);
    CHECK(StatisticsGraph_QueueView(&display, STAT_VIEW_COUNT, NULL, NULL, NULL, &date,
                                    false, false) == EPD_UC8179_INVALID_ARGUMENT);
  }
  run_ui_tests();
  if (test_result != 0) return;
  run_inversion_tests();
  if (test_result != 0) return;
  run_clock_error_tests();
  if (test_result != 0) return;
  run_floor_position_tests();
  if (test_result != 0) return;
  run_full_refresh_tests();
  if (test_result != 0) return;
  run_reception_tests();
  if (test_result != 0) return;
  run_large_clock_and_offset_tests();
  if (test_result != 0) return;
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void) { run_tests(); test_done(); return 0; }

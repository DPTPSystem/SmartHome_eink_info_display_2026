#define main firmware_main
#include "../STM32F072/SmartHome_2026/Core/Src/main.c"
#undef main

volatile int test_result;
static AppUI_StatisticsMode mode;
static uint32_t tick;
static unsigned init_calls, advance_calls, flash_reads, led_inits, led_writes;
static HAL_StatusTypeDef init_result = HAL_OK, advance_result = HAL_OK;
static bool stat_error;
static GPIO_InitTypeDef last_gpio;

AppUI_StatisticsMode AppUI_GetStatisticsMode(void) { return mode; }
void AppUI_SetPeripheralError(AppUI_PeripheralError error, bool active)
{ if (error == APP_UI_ERROR_STATISTICS) stat_error = active; }
void AppUI_StatisticsChanged(void) {}
uint32_t HAL_GetTick(void) { return tick; }
HAL_StatusTypeDef Statistics_Init(void) { init_calls++; return init_result; }
HAL_StatusTypeDef Statistics_Advance(const RTC_DateTypeDef *date, const RTC_TimeTypeDef *time)
{ (void)date; (void)time; advance_calls++; return advance_result; }
uint16_t FlashRead(uint32_t address) { (void)address; flash_reads++; return 0xFFFFU; }
void FlashReadDatas(uint8_t data[][FLASH_DATA_VALUES_PER_DAY]) { (void)data; flash_reads++; }
void HAL_GPIO_Init(GPIO_TypeDef *port, GPIO_InitTypeDef *gpio)
{ (void)port; last_gpio = *gpio; led_inits++; }
void HAL_GPIO_WritePin(GPIO_TypeDef *port, uint16_t pin, GPIO_PinState value)
{ (void)port; (void)pin; (void)value; led_writes++; }

#define CHECK(expr) do { if (!(expr)) { test_result = __LINE__; return; } } while (0)

static void run_tests(void)
{
  RTC_DateTypeDef date = {0};
  RTC_TimeTypeDef time = {0};
  mode = APP_UI_STATISTICS_OFF;
  CHECK(!update_statistics_clock(&date, &time));
  mode = APP_UI_STATISTICS_DEMO;
  CHECK(!update_statistics_clock(&date, &time));
  CHECK(init_calls == 0U && advance_calls == 0U && flash_reads == 0U);
  mode = APP_UI_STATISTICS_LIVE;
  init_result = HAL_ERROR;
  CHECK(!update_statistics_clock(&date, &time) && stat_error && init_calls == 1U);
  mode = APP_UI_STATISTICS_OFF;
  stat_error = false;
  tick = 100U;
  CHECK(!update_statistics_clock(&date, &time));
  mode = APP_UI_STATISTICS_LIVE;
  CHECK(!update_statistics_clock(&date, &time) && stat_error && init_calls == 1U);
  tick = 5000U;
  init_result = HAL_OK;
  CHECK(update_statistics_clock(&date, &time) && !stat_error);
  CHECK(init_calls == 2U && advance_calls == 1U && flash_reads == 1U);
  mode = APP_UI_STATISTICS_DEMO;
  CHECK(!update_statistics_clock(&date, &time));
  CHECK(init_calls == 2U && advance_calls == 1U && flash_reads == 1U);
  mode = APP_UI_STATISTICS_LIVE;
  advance_result = HAL_ERROR;
  CHECK(!update_statistics_clock(&date, &time) && stat_error);
  CHECK(advance_calls == 2U);
  tick += 5000U;
  advance_result = HAL_OK;
  CHECK(update_statistics_clock(&date, &time) && !stat_error && advance_calls == 3U);
  set_heartbeat_led_enabled(false);
  CHECK(led_inits == 1U && led_writes == 0U && last_gpio.Mode == GPIO_MODE_ANALOG);
  set_heartbeat_led_enabled(true);
  CHECK(led_inits == 2U && led_writes == 1U && last_gpio.Mode == GPIO_MODE_OUTPUT_PP);
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void) { run_tests(); test_done(); return 0; }

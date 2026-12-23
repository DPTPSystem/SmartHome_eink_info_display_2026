#define main firmware_main
#include "../STM32F072/SmartHome_2026/Core/Src/main.c"
#undef main

volatile int test_result;
static AppUI_StatisticsMode mode;
static uint32_t tick;
static unsigned init_calls, advance_calls, flash_reads, led_inits, led_writes;
static HAL_StatusTypeDef init_result = HAL_OK, advance_result = HAL_OK;
static bool stat_error, floor_error, floor_valid[8];
static float floor_values[8];
static uint8_t present_mask, read_failure_mask, missing_after_start_mask, started_mask, read_mask;
static uint8_t sensor_count = APP_UI_FLOOR_SENSOR_MAX;
static unsigned floor_updates, floor_error_updates;
static GPIO_InitTypeDef last_gpio;

AppUI_StatisticsMode AppUI_GetStatisticsMode(void) { return mode; }
uint8_t AppUI_GetFloorSensorCount(void) { return sensor_count; }
void AppUI_SetPeripheralError(AppUI_PeripheralError error, bool active)
{
  if (error == APP_UI_ERROR_STATISTICS) stat_error = active;
  if (error == APP_UI_ERROR_DS18B20) { floor_error = active; floor_error_updates++; }
}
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
void HAL_GPIO_TogglePin(GPIO_TypeDef *port, uint16_t pin) { (void)port; (void)pin; }
void HAL_Delay(uint32_t delay) { (void)delay; }
static uint8_t floor_bit(GPIO_TypeDef *port, uint16_t pin)
{
  for (uint8_t i = 0U; i < 8U; i++)
    if (floor_sensors[i].port == port && floor_sensors[i].pin == pin)
      return (uint8_t)(1U << i);
  return 0U;
}
bool DS18B20_StartConversion(GPIO_TypeDef *port, uint16_t pin)
{
  uint8_t bit = floor_bit(port, pin);
  started_mask |= bit;
  return (present_mask & bit) != 0U;
}
bool DS18B20_ReadTemperature(GPIO_TypeDef *port, uint16_t pin, float *temperature)
{
  uint8_t bit = floor_bit(port, pin);
  read_mask |= bit;
  *temperature = 21.5f;
  return (read_failure_mask & bit) == 0U;
}
uint8_t DS18B20_Start(GPIO_TypeDef *port, uint16_t pin)
{
  return (missing_after_start_mask & floor_bit(port, pin)) != 0U ? 0xFFU : 1U;
}
EPD_UC8179_Status AppUI_SetFloor(uint8_t index, bool valid, float temperature)
{
  floor_updates++;
  floor_valid[index] = valid;
  floor_values[index] = temperature;
  return EPD_UC8179_OK;
}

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

  CHECK(floor_sensors[0].port == GPIOB && floor_sensors[0].pin == GPIO_PIN_12);
  CHECK(floor_sensors[1].port == GPIOB && floor_sensors[1].pin == GPIO_PIN_13);
  present_mask = 0x0FU;
  start_floor_sensors();
  CHECK(started_mask == 0xFFU && read_mask == 0U && floor_updates == 0U);
  tick += 799U;
  poll_floor_sensors();
  CHECK(floor_updates == 0U && read_mask == 0U);
  tick++;
  poll_floor_sensors();
  CHECK(read_mask == 0x0FU && floor_updates == 8U && !floor_error &&
        floor_error_updates == 1U);
  for (uint8_t i = 0U; i < 8U; i++)
  {
    CHECK(floor_valid[i] == (i < 4U));
    if (i < 4U) CHECK(floor_values[i] == 21.5f);
  }
  poll_floor_sensors();
  CHECK(floor_updates == 8U);

  present_mask = 0xFFU;
  read_failure_mask = 0x02U;
  read_mask = 0U;
  tick = 0xFFFFFF00U;
  start_floor_sensors();
  tick += 800U;
  poll_floor_sensors();
  CHECK(read_mask == 0xFFU && floor_error && !floor_valid[1] && floor_valid[7]);

  missing_after_start_mask = 0x02U;
  start_floor_sensors();
  tick += 800U;
  poll_floor_sensors();
  CHECK(!floor_error && !floor_valid[1] && floor_valid[7]);

  present_mask = 0U;
  read_mask = 0U;
  start_floor_sensors();
  poll_floor_sensors();
  CHECK(read_mask == 0U && !floor_error && floor_error_updates == 4U);
  for (uint8_t i = 0U; i < 8U; i++) CHECK(!floor_valid[i]);
  present_mask = 0x01U;
  read_failure_mask = 0U;
  start_floor_sensors();
  tick += 800U;
  poll_floor_sensors();
  CHECK(read_mask == 0x01U && floor_valid[0] && !floor_valid[1] && !floor_error);

  present_mask = 0xFFU;
  start_floor_sensors();
  floor_error = true;
  sensor_count = 0U;
  started_mask = 0U;
  read_mask = 0U;
  poll_floor_sensors();
  CHECK(started_mask == 0U && read_mask == 0U && !floor_error &&
        !floor_conversion_pending);
  for (uint8_t i = 0U; i < 8U; i++) CHECK(!floor_valid[i]);
  start_floor_sensors();
  tick += 1000U;
  poll_floor_sensors();
  CHECK(started_mask == 0U && read_mask == 0U && !floor_error);

  sensor_count = 4U;
  poll_floor_sensors();
  CHECK(started_mask == 0x0FU && read_mask == 0U);
  tick += 800U;
  poll_floor_sensors();
  CHECK(read_mask == 0x0FU && !floor_error);
  for (uint8_t i = 0U; i < 8U; i++) CHECK(floor_valid[i] == (i < 4U));
  started_mask = 0U;
  read_mask = 0U;
  start_floor_sensors();
  sensor_count = 3U;
  poll_floor_sensors();
  CHECK(!floor_valid[3] && started_mask == 0x0FU && read_mask == 0U);
  started_mask = 0U;
  tick += 800U;
  poll_floor_sensors();
  CHECK(read_mask == 0x07U && started_mask == 0U && !floor_error);
  CHECK(heating_new_packet(0U));
  CHECK(!heating_new_packet(0U));
  CHECK(heating_new_packet(MACHINE_SEQUENCE));
  CHECK(!heating_new_packet(MACHINE_SEQUENCE));
  CHECK(heating_new_packet(0U));
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void) { run_tests(); test_done(); return 0; }

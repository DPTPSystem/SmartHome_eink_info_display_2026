#include "ds18b20.h"

uint32_t SystemCoreClock = 48000000U;
volatile int test_result;

#define CHECK(expr) do { if (!(expr)) { test_result = __LINE__; return; } } while (0)

static void run_tests(void)
{
  const uint16_t pins[] = {GPIO_PIN_5, GPIO_PIN_8, GPIO_PIN_12, GPIO_PIN_13};
  for (uint8_t i = 0U; i < 4U; i++)
  {
    float temperature = 0.0f;
    CHECK(DS18B20_StartConversion(GPIOB, pins[i]));
    CHECK(DS18B20_ReadTemperature(GPIOB, pins[i], &temperature));
    CHECK(temperature == 23.5f);
    CHECK(__get_PRIMASK() == 0U);
  }
  CHECK(!DS18B20_StartConversion(GPIOB, GPIO_PIN_12));
  float temperature = 42.0f;
  CHECK(!DS18B20_ReadTemperature(GPIOB, GPIO_PIN_12, &temperature));
  CHECK(temperature == 42.0f);
  __disable_irq();
  (void)DS18B20_Read(GPIOB, GPIO_PIN_13);
  CHECK(__get_PRIMASK() == 1U);
  __enable_irq();
  test_result = 1;
}

__attribute__((noinline)) void test_done(void) { for (;;) {} }
int main(void) { run_tests(); test_done(); return 0; }

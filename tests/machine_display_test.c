#include "app_ui.c"
#include <string.h>

volatile int test_result;
static struct
{
  uint16_t x, y;
  bool valid;
  float value;
} fields[16];
static unsigned field_count;

EPD_UC8179_Status EPD_UC8179_DrawFloatField(EPD_UC8179 *display, float value,
    uint8_t decimals, uint16_t x, uint16_t y, uint16_t width,
    EPD_UC8179_TextSize size, EPD_UC8179_Color color)
{
  (void)display; (void)decimals; (void)width; (void)size; (void)color;
  fields[field_count].x = x; fields[field_count].y = y;
  fields[field_count].valid = true; fields[field_count++].value = value;
  return EPD_UC8179_OK;
}
EPD_UC8179_Status EPD_UC8179_DrawTextField(EPD_UC8179 *display, const char *text,
    uint16_t x, uint16_t y, uint16_t width, EPD_UC8179_TextSize size,
    EPD_UC8179_Color color)
{
  (void)display; (void)width; (void)size; (void)color;
  fields[field_count].x = x; fields[field_count].y = y;
  fields[field_count].valid = strcmp(text, "--") != 0;
  field_count++;
  return EPD_UC8179_OK;
}

#define CHECK(expr) do { if (!(expr)) { test_result = __LINE__; return; } } while (0)

static void run_tests(void)
{
  bool valid[4] = {true, true, true, true};
  float temperatures[4] = {12.0f, 20.0f, 30.0f, 40.0f};
  AppUI_SetMachine(true, 21.0f, 50.0f, 3.6f, valid, temperatures);
  CHECK(measurements_dirty && draw_pump_fields() == EPD_UC8179_OK && field_count == 5U);
  CHECK(fields[0].x == HOME_PUMP_LEFT_X && fields[0].y == HOME_PUMP_TOP_Y && fields[0].value == 12.0f);
  CHECK(fields[1].x == HOME_PUMP_RIGHT_X && fields[1].y == HOME_PUMP_TOP_Y && fields[1].value == 20.0f);
  CHECK(fields[2].x == HOME_PUMP_LEFT_X && fields[2].y == HOME_PUMP_BOTTOM_Y && fields[2].value == 30.0f);
  CHECK(fields[3].x == HOME_PUMP_RIGHT_X && fields[3].y == HOME_PUMP_BOTTOM_Y && fields[3].value == 40.0f);
  CHECK(fields[4].valid && fields[4].value == 8.0f);

  valid[1] = false;
  AppUI_SetMachine(false, 0.0f, 0.0f, 3.6f, valid, temperatures);
  field_count = 0U;
  CHECK(draw_pump_fields() == EPD_UC8179_OK && !fields[1].valid && !fields[4].valid);
  field_count = 0U;
  CHECK(draw_measurement_fields() == EPD_UC8179_OK && field_count == 8U);
  CHECK(!fields[5].valid && !fields[6].valid && fields[7].valid && fields[7].value == 3.6f);
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void) { run_tests(); test_done(); return 0; }

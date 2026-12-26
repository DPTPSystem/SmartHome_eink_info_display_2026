#define OUTDOOR_TEST_PLATFORM 1
#include <stdbool.h>
static bool outdoor_rtc_ready;
static bool outdoor_rtc_init(void) { return true; }
#define main firmware_main
#include "main.c"
#undef main

volatile int test_result;
static uint8_t flash_pages[HIST_PAGE_COUNT][HIST_PAGE_SIZE];
static bool rtc_set_once, rtc_enabled, rtc_read_ok = true;
static HistDateTime rtc_now;
static int writes_until_failure = -1;
static unsigned flash_erases;

static bool hist_rtc_valid(void) { return rtc_set_once; }
static bool hist_rtc_get(HistDateTime *now) { *now = rtc_now; return rtc_set_once && rtc_read_ok; }
static bool hist_rtc_set(const HistDateTime *now)
{
  if (!rtc_enabled) return false;
  rtc_now = *now;
  rtc_set_once = true;
  rtc_read_ok = true;
  return true;
}
static const uint8_t *hist_page(uint8_t page) { return flash_pages[page]; }
static bool hist_erase(uint8_t page)
{
  memset(flash_pages[page], 0xFF, HIST_PAGE_SIZE);
  flash_erases++;
  return true;
}
static bool hist_write(uint8_t page, uint16_t offset, const uint8_t *data, uint16_t length)
{
  if (writes_until_failure == 0) return false;
  if (writes_until_failure > 0) writes_until_failure--;
  for (uint16_t i = 0U; i < length; ++i)
  {
    if (flash_pages[page][offset + i] != 0xFFU && flash_pages[page][offset + i] != data[i]) return false;
    flash_pages[page][offset + i] &= data[i];
  }
  return true;
}
static uint32_t tick;
static uint8_t started, read_sensors, available = 0x0FU;
static bool am_ok = true, irq, receive_ok = true, transmit_ok = true, init_ok = true;
static unsigned transmissions, listens, initializations;
static uint8_t incoming[RF_PAYLOAD], sent[RF_PAYLOAD];

uint32_t HAL_GetTick(void) { return tick; }
uint8_t am2320_GetTemperatureAndHumidity(Am2320_HandleTypeDef *sensor, float *temperature,
                                        float *humidity)
{
  (void)sensor;
  *temperature = 22.3f;
  *humidity = 51.2f;
  return am_ok ? 0U : 1U;
}
static uint8_t sensor_bit(GPIO_TypeDef *port, uint16_t pin)
{
  for (uint8_t i = 0U; i < MACHINE_SENSOR_COUNT; ++i)
    if (sensor_ports[i] == port && sensor_pins[i] == pin) return (uint8_t)(1U << i);
  return 0U;
}
bool DS18B20_StartConversion(GPIO_TypeDef *port, uint16_t pin)
{
  uint8_t bit = sensor_bit(port, pin);
  started |= bit;
  return (available & bit) != 0U;
}
bool DS18B20_ReadTemperature(GPIO_TypeDef *port, uint16_t pin, float *temperature)
{
  uint8_t bit = sensor_bit(port, pin);
  read_sensors |= bit;
  *temperature = 20.0f + (float)bit;
  return true;
}
GPIO_PinState HAL_GPIO_ReadPin(GPIO_TypeDef *port, uint16_t pin)
{
  (void)port; (void)pin;
  return irq ? GPIO_PIN_RESET : GPIO_PIN_SET;
}
bool NRF24_Init(void) { initializations++; return init_ok; }
bool NRF24_Listen(void) { listens++; return true; }
uint8_t NRF24_Transmit(uint8_t *data)
{
  transmissions++;
  memcpy(sent, data, sizeof(sent));
  return transmit_ok ? 1U : 0U;
}
bool NRF24_Receive(uint8_t *data)
{
  irq = false;
  memcpy(data, incoming, sizeof(incoming));
  return receive_ok;
}

#define CHECK(expr) do { if (!(expr)) { test_result = __LINE__; return; } } while (0)

static void run_tests(void)
{
  MachinePacket decoded;
  start_measurement();
  CHECK(started == 0x0FU && read_sensors == 0U && conversion_pending);
  tick += SENSOR_CONVERSION_MS;
  finish_measurement();
  CHECK(read_sensors == 0x0FU && !conversion_pending && sensors_ok() && awaiting_ack);
  CHECK(machine_packet_decode(radio_packet, &decoded));
  CHECK(decoded.am_valid && decoded.sensor_valid[0] && decoded.sensor_valid[3] &&
        !decoded.sensor_valid[4] && !decoded.sensor_valid[5]);
  CHECK(machine_tenths(decoded.voltage) == 36);

  radio_ready = true;
  poll_radio();
  CHECK(transmissions == 1U && listens == 1U && awaiting_ack);
  CHECK(memcmp(sent, radio_packet, sizeof(sent)) == 0);
  tick += RADIO_RETRY_MS - 1U;
  poll_radio();
  CHECK(transmissions == 1U);
  machine_packet_ack(incoming, measurement.sequence ^ MACHINE_SEQUENCE);
  irq = true;
  tick++;
  poll_radio();
  CHECK(transmissions == 2U && awaiting_ack);
  machine_packet_ack(incoming, measurement.sequence);
  irq = true;
  poll_radio();
  CHECK(!awaiting_ack);
  tick += RADIO_RETRY_MS;
  poll_radio();
  CHECK(transmissions == 2U);

  available = 0x05U;
  am_ok = false;
  started = read_sensors = 0U;
  start_measurement();
  tick += SENSOR_CONVERSION_MS;
  finish_measurement();
  CHECK(started == 0x0FU && read_sensors == 0x05U && !sensors_ok());
  CHECK(machine_packet_decode(radio_packet, &decoded));
  CHECK(!decoded.am_valid && decoded.sensor_valid[0] && !decoded.sensor_valid[1] &&
        decoded.sensor_valid[2] && !decoded.sensor_valid[3]);
  transmit_ok = false;
  poll_radio();
  CHECK(!radio_ready && awaiting_ack && transmissions == 3U);
  transmit_ok = true;
  tick += RADIO_INIT_RETRY_MS - 1U;
  poll_radio();
  CHECK(initializations == 0U);
  tick++;
  poll_radio();
  CHECK(radio_ready && initializations == 1U && transmissions == 4U && awaiting_ack);
  receive_ok = false;
  irq = true;
  poll_radio();
  CHECK(!radio_ready && awaiting_ack);

  MachineControl control = {42U, MACHINE_CONTROL_READ, 0U, 0U};
  MachineControl response;
  receive_ok = radio_ready = true;
  awaiting_ack = false;
  machine_control_encode(incoming, MACHINE_CONTROL_REQUEST, &control);
  irq = true;
  poll_radio();
  CHECK(control_reply_pending && transmissions == 4U);
  tick += RADIO_CONTROL_REPLY_DELAY_MS;
  poll_radio();
  CHECK(!control_reply_pending && transmissions == 5U);
  CHECK(machine_control_decode(sent, MACHINE_CONTROL_RESPONSE, &response));
  CHECK(response.id == 42U && response.interval == 1U && response.sensors == 4U);

  control.id++;
  control.operation = MACHINE_CONTROL_WRITE;
  control.interval = 1U;
  control.sensors = 0U;
  machine_control_encode(incoming, MACHINE_CONTROL_REQUEST, &control);
  irq = true;
  poll_radio();
  CHECK(sensor_count == 0U && interval_minutes == 1U && measurement_requested);
  tick += RADIO_CONTROL_REPLY_DELAY_MS;
  poll_radio();
  CHECK(machine_control_decode(sent, MACHINE_CONTROL_RESPONSE, &response));
  CHECK(response.id == 43U && response.interval == 1U && response.sensors == 0U);
  measurement_requested = false;
  irq = true;
  poll_radio();
  CHECK(!measurement_requested);
  tick += RADIO_CONTROL_REPLY_DELAY_MS;
  poll_radio();
  control.interval = 61U;
  machine_control_encode(incoming, MACHINE_CONTROL_REQUEST, &control);
  irq = true;
  poll_radio();
  CHECK(!control_reply_pending && sensor_count == 0U && interval_minutes == 1U);
  control.interval = 60U;
  control.sensors = 6U;
  control.id++;
  machine_control_encode(incoming, MACHINE_CONTROL_REQUEST, &control);
  irq = true;
  poll_radio();
  CHECK(sensor_count == 6U && interval_minutes == 60U && measurement_requested);
  tick += RADIO_CONTROL_REPLY_DELAY_MS;
  poll_radio();
  CHECK(machine_control_decode(sent, MACHINE_CONTROL_RESPONSE, &response));
  CHECK(response.id == control.id && response.interval == 60U && response.sensors == 6U);
  incoming[1]++;
  irq = true;
  poll_radio();
  CHECK(!control_reply_pending && sensor_count == 6U && interval_minutes == 60U);
  test_result = 1;
}

static void next_day(HistDateTime *date)
{
  static const uint8_t days[] = {31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U};
  uint8_t limit = days[date->month - 1U];
  if (date->month == 2U && (date->year % 4U) == 0U) limit = 29U;
  if (++date->day > limit)
  {
    date->day = 1U;
    if (++date->month > 12U)
    {
      date->month = 1U;
      date->year++;
    }
  }
}

static MachinePacket sample(float first, float second, bool second_valid)
{
  MachinePacket packet = {0};
  packet.sensor_valid[0] = true;
  packet.sensor_temperature[0] = first;
  packet.sensor_valid[1] = second_valid;
  packet.sensor_temperature[1] = second;
  packet.sensor_valid[4] = true;
  packet.sensor_temperature[4] = 99.0f;
  return packet;
}

static MachineHistory request_day(uint8_t id, HistDateTime date)
{
  MachineHistory request = {id, MACHINE_HISTORY_OP_DAY, 0U, date.year, date.month, date.day};
  MachineHistory response;
  uint8_t wire[MACHINE_HISTORY_SIZE];
  machine_history_encode_request(wire, &request);
  if (!machine_history_decode_request(wire, &request)) return (MachineHistory){.status = 0xFFU};
  hist_handle_request(&request, &response);
  machine_history_encode_response(wire, &response);
  if (!machine_history_decode_response(wire, &response)) response.status = 0xFEU;
  return response;
}

static void run_history_tests(void)
{
  HistDateTime date = {26U, 12U, 1U, 10U, 0U, 0U};
  MachinePacket packet = sample(20.0f, 22.0f, true);
  MachineHistory response;
  uint8_t wire[MACHINE_HISTORY_SIZE];

  memset(flash_pages, 0xFF, sizeof(flash_pages));
  rtc_now = date;
  rtc_enabled = true;
  hist_init();
  hist_add_sample(&packet, 4U);
  CHECK(!hist_current.active);
  response = request_day(1U, date);
  CHECK(response.status == MACHINE_HISTORY_NO_CLOCK);

  MachineHistory time = {2U, MACHINE_HISTORY_OP_TIME, 0U, 26U, 12U, 1U, 10U, 0U, 0U};
  machine_history_encode_request(wire, &time);
  CHECK(machine_history_decode_request(wire, &time));
  hist_handle_request(&time, &response);
  CHECK(response.status == MACHINE_HISTORY_OK && rtc_set_once);
  rtc_now.hour = 12U;
  time.hour = 3U;
  hist_handle_request(&time, &response);
  CHECK(response.status == MACHINE_HISTORY_OK && rtc_now.hour == 12U);
  rtc_read_ok = false;
  response = request_day(11U, date);
  CHECK(response.status == MACHINE_HISTORY_NO_CLOCK);
  time.hour = 10U;
  hist_handle_request(&time, &response);
  CHECK(response.status == MACHINE_HISTORY_OK && rtc_read_ok);

  hist_init();
  rtc_now = date;
  hist_add_sample(&packet, 4U);
  packet = sample(21.0f, 0.0f, false);
  hist_add_sample(&packet, 4U);
  CHECK(hist_current.count[0] == 2U && hist_current.count[1] == 1U && hist_current.count[2] == 0U);
  response = request_day(9U, date);
  CHECK(response.status == MACHINE_HISTORY_OK && response.mask == 0x03U &&
        response.average[0] == 205 && response.average[1] == 220);

  /* An hourly checkpoint survives a restart and still counts after a day change. */
  rtc_now.hour = 11U;
  hist_poll();
  CHECK(!hist_current.dirty);
  memset(&hist_current, 0, sizeof(hist_current));
  hist_init();
  CHECK(hist_current.active && hist_current.count[0] == 2U && hist_current.sum[0] == 410);
  next_day(&rtc_now);
  hist_init();
  response = request_day(3U, date);
  CHECK(response.status == MACHINE_HISTORY_OK && response.mask == 0x03U);
  CHECK(response.average[0] == 205 && response.average[1] == 220);
  response = request_day(4U, rtc_now);
  CHECK(response.status == MACHINE_HISTORY_NO_DATA);

  /* A power loss before the commit marker leaves no half-finished record. */
  date = rtc_now;
  packet = sample(-5.26f, 0.0f, false);
  hist_add_sample(&packet, 1U);
  next_day(&rtc_now);
  writes_until_failure = 1;
  hist_poll();
  writes_until_failure = -1;
  CHECK(hist_storage_error);
  response = request_day(5U, date);
  CHECK(response.status == MACHINE_HISTORY_NO_DATA);
  hist_storage_error = false;

  /* Egyperces adatok teljes napja, majd hibas es sikeres napzaras. */
  memset(flash_pages, 0xFF, sizeof(flash_pages));
  memset(&hist_current, 0, sizeof(hist_current));
  rtc_now = (HistDateTime){26U, 12U, 5U, 0U, 0U, 0U};
  date = rtc_now;
  for (uint16_t minute = 0U; minute < 1440U; ++minute)
  {
    rtc_now.hour = (uint8_t)(minute / 60U);
    rtc_now.minute = (uint8_t)(minute % 60U);
    packet = sample(30.0f, 25.0f, true);
    packet.sensor_valid[2] = packet.sensor_valid[3] = true;
    packet.sensor_temperature[2] = 27.0f;
    packet.sensor_temperature[3] = 31.0f;
    hist_add_sample(&packet, 4U);
  }
  CHECK(hist_current.count[0] == 1440U && hist_current.count[3] == 1440U &&
        hist_current.sum[0] == 432000);
  next_day(&rtc_now);
  rtc_now.hour = rtc_now.minute = 0U;
  writes_until_failure = 0;
  packet = sample(50.0f, 45.0f, true);
  hist_add_sample(&packet, 4U);
  CHECK(hist_storage_error && hist_current.day == date.day &&
        hist_current.count[0] == 1440U && hist_current.sum[0] == 432000);
  writes_until_failure = -1;
  hist_add_sample(&packet, 4U);
  CHECK(hist_current.day == rtc_now.day && hist_current.count[0] == 1U &&
        hist_current.sum[0] == 500);
  response = request_day(10U, date);
  CHECK(response.status == MACHINE_HISTORY_OK && response.mask == 0x0FU &&
        response.average[0] == 300 && response.average[1] == 250 &&
        response.average[2] == 270 && response.average[3] == 310);
  rtc_now.hour = 1U;
  hist_poll();
  memset(&hist_current, 0, sizeof(hist_current));
  hist_init();
  CHECK(hist_current.active && hist_current.count[0] == 1U && hist_current.sum[0] == 500);
  hist_storage_error = false;

  /* The record ring keeps at least the newest 31 days across page swaps. */
  memset(flash_pages, 0xFF, sizeof(flash_pages));
  memset(&hist_current, 0, sizeof(hist_current));
  date = (HistDateTime){26U, 1U, 1U, 0U, 0U, 0U};
  rtc_now = date;
  HistDateTime first = date, newest = date, oldest_kept = date;
  for (uint16_t day = 0U; day < 260U; ++day)
  {
    packet = sample((float)(day % 40U) - 10.0f, 0.0f, false);
    rtc_now = date;
    hist_add_sample(&packet, 1U);
    newest = date;
    next_day(&date);
    if ((day % 3U) == 0U)
    {
      rtc_now.hour = 12U;
      hist_poll();
      rtc_now = date;
    }
  }
  rtc_now = date;
  hist_poll();
  CHECK(!hist_storage_error && flash_erases > 0U);
  oldest_kept = newest;
  for (uint8_t i = 0U; i < MACHINE_HISTORY_DAYS - 1U; ++i)
    machine_date_previous(&oldest_kept.year, &oldest_kept.month, &oldest_kept.day);
  response = request_day(6U, newest);
  CHECK(response.status == MACHINE_HISTORY_OK && response.average[0] == (int16_t)(((259 % 40) - 10) * 10));
  response = request_day(7U, oldest_kept);
  CHECK(response.status == MACHINE_HISTORY_OK);
  response = request_day(8U, first);
  CHECK(response.status == MACHINE_HISTORY_NO_DATA);
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void) { run_tests(); if (test_result == 1) { test_result = 0; run_history_tests(); } test_done(); return 0; }

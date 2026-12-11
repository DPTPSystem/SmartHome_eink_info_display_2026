#define main firmware_main
#include "main.c"
#undef main

volatile int test_result;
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
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void) { run_tests(); test_done(); return 0; }

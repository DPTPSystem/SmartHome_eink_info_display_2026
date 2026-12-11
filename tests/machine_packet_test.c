#include "machine_packet.h"
#include <string.h>

volatile int test_result;
#define CHECK(expr) do { if (!(expr)) { test_result = __LINE__; return; } } while (0)

static void run_tests(void)
{
  const uint8_t expected[MACHINE_PACKET_SIZE] =
    {0xD3, 0xFF, 0xFF, 0x85, 0x02, 0x2C, 0x00, 0x40,
     0xF8, 0x69, 0x4C, 0x04, 0x31, 0xBC, 0x02, 0x24};
  const float temperatures[MACHINE_SENSOR_COUNT] =
    {-55.0f, 125.0f, -12.7f, 0.0f, 23.4f, 85.0f};
  MachinePacket sample = {0};
  MachinePacket received;
  uint8_t data[MACHINE_PACKET_SIZE];
  uint8_t ack[MACHINE_PACKET_SIZE];

  sample.am_valid = true;
  sample.temperature = -12.3f;
  sample.humidity = 55.6f;
  sample.voltage = 3.6f;
  sample.sequence = MACHINE_SEQUENCE;
  for (uint8_t i = 0U; i < MACHINE_SENSOR_COUNT; ++i)
  {
    sample.sensor_valid[i] = true;
    sample.sensor_temperature[i] = temperatures[i];
  }
  machine_packet_encode(data, &sample);
  CHECK(memcmp(data, expected, sizeof(data)) == 0);
  CHECK(machine_packet_decode(data, &received));
  CHECK(received.sequence == MACHINE_SEQUENCE && received.am_valid);
  CHECK(machine_tenths(received.temperature) == -123);
  CHECK(machine_tenths(received.humidity) == 556);
  CHECK(machine_tenths(received.voltage) == 36);
  for (uint8_t i = 0U; i < MACHINE_SENSOR_COUNT; ++i)
    CHECK(received.sensor_valid[i] &&
          machine_tenths(received.sensor_temperature[i]) == machine_tenths(temperatures[i]));

  sample.am_valid = false;
  sample.sensor_valid[0] = false;
  sample.sensor_valid[4] = false;
  sample.sensor_valid[5] = false;
  machine_packet_encode(data, &sample);
  CHECK(machine_packet_decode(data, &received));
  CHECK(!received.am_valid && !received.sensor_valid[0] && received.sensor_valid[1] &&
        !received.sensor_valid[4] && !received.sensor_valid[5]);

  data[0] = 0U;
  CHECK(!machine_packet_decode(data, &received));
  data[0] = MACHINE_PACKET_MAGIC;
  data[14] |= 0x80U;
  CHECK(!machine_packet_decode(data, &received));
  data[14] &= 0x7FU;
  data[1] |= MACHINE_AM_VALID;
  data[4] = 0x04U; data[5] = 0x00U;
  CHECK(!machine_packet_decode(data, &received));
  data[1] &= (uint8_t)~MACHINE_AM_VALID;
  data[1] |= 1U;
  data[6] = 0xFFU; data[7] |= 0x07U;
  CHECK(!machine_packet_decode(data, &received));

  machine_packet_ack(ack, MACHINE_SEQUENCE);
  CHECK(machine_packet_ack_matches(ack, MACHINE_SEQUENCE));
  CHECK(!machine_packet_ack_matches(ack, 0U));
  ack[1] = 0U;
  CHECK(!machine_packet_ack_matches(ack, MACHINE_SEQUENCE));
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void) { run_tests(); test_done(); return 0; }

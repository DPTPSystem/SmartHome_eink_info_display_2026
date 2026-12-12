#include "machine_packet.h"
#include "machine_control.h"
#include "history_client.h"
#include "machine_stats.h"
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
  MachineControl control = {0x1234U, MACHINE_CONTROL_WRITE, 60U, 6U};
  MachineControl parsed;
  machine_control_encode(data, MACHINE_CONTROL_REQUEST, &control);
  CHECK(machine_control_decode(data, MACHINE_CONTROL_REQUEST, &parsed));
  CHECK(parsed.id == 0x1234U && parsed.interval == 60U && parsed.sensors == 6U);
  data[5] = 0U;
  CHECK(!machine_control_decode(data, MACHINE_CONTROL_REQUEST, &parsed));
  data[5] = 60U;
  data[6] = 7U;
  CHECK(!machine_control_decode(data, MACHINE_CONTROL_REQUEST, &parsed));
  data[6] = 6U;
  data[15] = 1U;
  CHECK(!machine_control_decode(data, MACHINE_CONTROL_REQUEST, &parsed));
  test_result = 1;
}

static MachineHistory decode_request(const uint8_t *data)
{
  MachineHistory request = {0};
  if (!machine_history_decode_request(data, &request)) request.op = 0xFFU;
  return request;
}

static void answer(HistoryClient *client, uint32_t now, const MachineHistory *request,
                   uint8_t status, int16_t first, uint8_t y, uint8_t m, uint8_t d, bool *accepted)
{
  MachineHistory response = {0};
  uint8_t data[MACHINE_HISTORY_SIZE];
  response.id = request->id;
  response.status = status;
  response.year = request->year;
  response.month = request->month;
  response.day = request->day;
  response.mask = status == MACHINE_HISTORY_OK ? 0x0FU : 0U;
  for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i) response.average[i] = (int16_t)(first + i);
  machine_history_encode_response(data, &response);
  *accepted = hc_handle_response(client, now, y, m, d, data);
}

static void run_history_client_tests(void)
{
  static HistoryClient client;
  static MachineStats stats;
  uint8_t data[MACHINE_HISTORY_SIZE];
  MachineHistory request;
  uint32_t now = 1000U;
  bool accepted;

  hc_init(&client);
  CHECK(hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data));
  request = decode_request(data);
  CHECK(request.op == MACHINE_HISTORY_OP_DAY && request.year == 25U &&
        request.month == 2U && request.day == 8U);
  CHECK(!hc_next_request(&client, now + 100U, 25U, 3U, 10U, 8U, 30U, 15U, data));
  CHECK(hc_next_request(&client, now + HC_RETRY_MS, 25U, 3U, 10U, 8U, 30U, 15U, data));
  CHECK(decode_request(data).id == request.id);

  answer(&client, now + 600U, &request, MACHINE_HISTORY_NO_CLOCK, 0, 25U, 3U, 10U, &accepted);
  CHECK(accepted && client.need_time);
  now += 700U;
  CHECK(hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data));
  request = decode_request(data);
  CHECK(request.op == MACHINE_HISTORY_OP_TIME && request.hour == 8U &&
        request.minute == 30U && request.second == 15U);
  answer(&client, now + 10U, &request, MACHINE_HISTORY_OK, 0, 25U, 3U, 10U, &accepted);
  CHECK(accepted && !client.need_time);

  now += 20U;
  CHECK(hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data));
  request = decode_request(data);
  CHECK(request.op == MACHINE_HISTORY_OP_DAY && request.month == 2U && request.day == 8U);
  request.id++;
  answer(&client, now + 10U, &request, MACHINE_HISTORY_OK, 100, 25U, 3U, 10U, &accepted);
  CHECK(!accepted && client.pending);
  request.id--;
  request.day = 9U;
  answer(&client, now + 10U, &request, MACHINE_HISTORY_OK, 100, 25U, 3U, 10U, &accepted);
  CHECK(!accepted && client.pending);
  request.day = 8U;
  answer(&client, now + 10U, &request, MACHINE_HISTORY_OK, 100, 25U, 3U, 10U, &accepted);
  CHECK(accepted && hc_take_changed(&client) && !client.pending);
  CHECK(hc_slot(&client, 25U, 2U, 8U, false) != NULL &&
        hc_slot(&client, 25U, 2U, 8U, false)->average[3] == 103);

  now += 20U;
  CHECK(hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data));
  request = decode_request(data);
  CHECK(request.day == 9U);
  CHECK(!hc_next_request(&client, now + HC_TIMEOUT_MS, 25U, 3U, 10U, 8U, 30U, 15U, data));
  now += HC_TIMEOUT_MS;
  CHECK(!client.pending && !hc_next_request(&client, now + 1000U, 25U, 3U, 10U, 8U, 30U, 15U, data));
  now += HC_PAUSE_MS;
  CHECK(hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data));

  for (uint8_t guard = 0U; guard < 40U; ++guard)
  {
    request = decode_request(data);
    if (request.op != MACHINE_HISTORY_OP_DAY) break;
    if (request.month == 3U && request.day == 9U)
    {
      answer(&client, now + 1U, &request, MACHINE_HISTORY_NO_DATA, 0, 25U, 3U, 10U, &accepted);
      CHECK(accepted && client.paused);
      break;
    }
    answer(&client, now + 1U, &request, guard % 2U ? MACHINE_HISTORY_OK : MACHINE_HISTORY_NO_DATA,
           200, 25U, 3U, 10U, &accepted);
    CHECK(accepted);
    now += 5U;
    if (!hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data)) break;
  }
  CHECK(client.paused && hc_slot(&client, 25U, 3U, 9U, false) == NULL);
  CHECK(hc_slot(&client, 25U, 3U, 8U, false) != NULL);
  now += 1000U;
  CHECK(!hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data));
  now += HC_YESTERDAY_RETRY_MS;
  CHECK(hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data));
  request = decode_request(data);
  CHECK(request.month == 3U && request.day == 9U);
  answer(&client, now + 1U, &request, MACHINE_HISTORY_OK, 300, 25U, 3U, 10U, &accepted);
  CHECK(accepted);
  now += 10U;
  CHECK(!hc_next_request(&client, now, 25U, 3U, 10U, 8U, 30U, 15U, data));
  CHECK(hc_next_request(&client, now, 25U, 3U, 11U, 0U, 0U, 1U, data));
  request = decode_request(data);
  CHECK(request.month == 3U && request.day == 10U);
  CHECK(hc_slot(&client, 25U, 2U, 8U, false) != NULL);

  machine_stats_init(&stats);
  CHECK(machine_stats_record(&stats, 25U, 3U, 10U, 20.4f, 40.5f));
  CHECK(!machine_stats_record(&stats, 25U, 3U, 10U, 20.0f, 41.0f));
  CHECK(machine_stats_record(&stats, 25U, 3U, 10U, -1.6f, 99.6f));
  CHECK(stats.days[0].outdoor_high == 20 && stats.days[0].outdoor_low == -2 &&
        stats.days[0].outdoor_humidity_high == 100U && stats.days[0].outdoor_humidity_low == 41U);
  CHECK(!machine_stats_record(&stats, 25U, 3U, 10U, 90.0f, 50.0f));
  for (uint8_t i = 0U; i < 40U; ++i)
    CHECK(machine_stats_record(&stats, 25U, (uint8_t)(4U + i / 28U), (uint8_t)(i % 28U + 1U), 10.0f, 50.0f));
  for (uint8_t i = 0U; i < STATISTICS_DAYS; ++i)
    CHECK(stats.days[i].month != 3U);
  test_result = 1;
}

void test_done(void) { for (;;) {} }
int main(void)
{
  run_tests();
  if (test_result == 1) { test_result = 0; run_history_client_tests(); }
  test_done();
  return 0;
}

#ifndef MACHINE_HISTORY_H
#define MACHINE_HISTORY_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#define MACHINE_HISTORY_SIZE 16U
#define MACHINE_HISTORY_REQUEST 0xD6U
#define MACHINE_HISTORY_RESPONSE 0xD7U
#define MACHINE_HISTORY_VERSION 1U
#define MACHINE_HISTORY_OP_TIME 0U
#define MACHINE_HISTORY_OP_DAY 1U
#define MACHINE_HISTORY_OK 0U
#define MACHINE_HISTORY_NO_DATA 1U
#define MACHINE_HISTORY_NO_CLOCK 2U
#define MACHINE_HISTORY_CHANNELS 4U
#define MACHINE_HISTORY_DAYS 31U
#define MACHINE_TEMP_INVALID ((int16_t)0x7FFF)

/* Request: kind, version, id, op, yy, mm, dd, hh, mi, ss, six zero bytes.
 * Response: kind, version, id, status, yy, mm, dd, valid mask, four int16
 * daily averages in tenths of a degree (big endian). */
typedef struct
{
  uint8_t id;
  uint8_t op;
  uint8_t status;
  uint8_t year;
  uint8_t month;
  uint8_t day;
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
  uint8_t mask;
  int16_t average[MACHINE_HISTORY_CHANNELS];
} MachineHistory;

static inline bool machine_date_valid(uint8_t year, uint8_t month, uint8_t day)
{
  static const uint8_t days[] = {31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U};
  uint8_t limit;
  if (year > 99U || month < 1U || month > 12U || day < 1U) return false;
  limit = days[month - 1U];
  if (month == 2U && (year % 4U) == 0U) limit = 29U;
  return day <= limit;
}

static inline void machine_date_previous(uint8_t *year, uint8_t *month, uint8_t *day)
{
  static const uint8_t days[] = {31U, 28U, 31U, 30U, 31U, 30U, 31U, 31U, 30U, 31U, 30U, 31U};
  if (*day > 1U)
  {
    --*day;
    return;
  }
  if (*month == 1U)
  {
    *month = 12U;
    *day = 31U;
    if (*year > 0U) --*year;
    return;
  }
  --*month;
  *day = days[*month - 1U];
  if (*month == 2U && (*year % 4U) == 0U) *day = 29U;
}

static inline void machine_history_encode_request(uint8_t *data, const MachineHistory *history)
{
  memset(data, 0, MACHINE_HISTORY_SIZE);
  data[0] = MACHINE_HISTORY_REQUEST;
  data[1] = MACHINE_HISTORY_VERSION;
  data[2] = history->id;
  data[3] = history->op;
  data[4] = history->year;
  data[5] = history->month;
  data[6] = history->day;
  data[7] = history->hour;
  data[8] = history->minute;
  data[9] = history->second;
}

static inline bool machine_history_decode_request(const uint8_t *data, MachineHistory *history)
{
  if (data[0] != MACHINE_HISTORY_REQUEST || data[1] != MACHINE_HISTORY_VERSION ||
      data[3] > MACHINE_HISTORY_OP_DAY || !machine_date_valid(data[4], data[5], data[6]))
    return false;
  for (uint8_t i = 10U; i < MACHINE_HISTORY_SIZE; ++i)
    if (data[i] != 0U) return false;
  if (data[3] == MACHINE_HISTORY_OP_TIME &&
      (data[7] > 23U || data[8] > 59U || data[9] > 59U))
    return false;
  if (data[3] == MACHINE_HISTORY_OP_DAY && (data[7] | data[8] | data[9]) != 0U)
    return false;
  memset(history, 0, sizeof(*history));
  history->id = data[2];
  history->op = data[3];
  history->year = data[4];
  history->month = data[5];
  history->day = data[6];
  history->hour = data[7];
  history->minute = data[8];
  history->second = data[9];
  return true;
}

static inline void machine_history_encode_response(uint8_t *data, const MachineHistory *history)
{
  memset(data, 0, MACHINE_HISTORY_SIZE);
  data[0] = MACHINE_HISTORY_RESPONSE;
  data[1] = MACHINE_HISTORY_VERSION;
  data[2] = history->id;
  data[3] = history->status;
  data[4] = history->year;
  data[5] = history->month;
  data[6] = history->day;
  data[7] = history->mask;
  for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i)
  {
    uint16_t value = (uint16_t)history->average[i];
    data[8U + i * 2U] = (uint8_t)(value >> 8U);
    data[9U + i * 2U] = (uint8_t)value;
  }
}

static inline bool machine_history_decode_response(const uint8_t *data, MachineHistory *history)
{
  if (data[0] != MACHINE_HISTORY_RESPONSE || data[1] != MACHINE_HISTORY_VERSION ||
      data[3] > MACHINE_HISTORY_NO_CLOCK || !machine_date_valid(data[4], data[5], data[6]) ||
      (data[7] & 0xF0U) != 0U)
    return false;
  memset(history, 0, sizeof(*history));
  history->id = data[2];
  history->status = data[3];
  history->year = data[4];
  history->month = data[5];
  history->day = data[6];
  history->mask = data[7];
  for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i)
    history->average[i] = (int16_t)(((uint16_t)data[8U + i * 2U] << 8U) | data[9U + i * 2U]);
  return true;
}

#endif

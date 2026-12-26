#ifndef OUTDOOR_HISTORY_H
#define OUTDOOR_HISTORY_H

#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include "machine_history.h"
#include "machine_packet.h"

/* Four pages at the end of Flash: pages 0-1 hold finished daily averages,
 * pages 2-3 hold hourly checkpoints of the running day. */
#define HIST_PAGE_SIZE 2048U
#define HIST_DAY_PAGE_COUNT 2U
#define HIST_PAGE_COUNT 4U
#define HIST_DAY_SLOT 16U
#define HIST_DAY_SLOTS (HIST_PAGE_SIZE / HIST_DAY_SLOT)
#define HIST_CP_SLOT 32U
#define HIST_CP_SLOTS (HIST_PAGE_SIZE / HIST_CP_SLOT)
#define HIST_DAY_COMMIT 0xC0DEU

typedef struct
{
  uint8_t year, month, day, hour, minute, second;
} HistDateTime;

static bool hist_rtc_valid(void);
static bool hist_rtc_get(HistDateTime *now);
static bool hist_rtc_set(const HistDateTime *now);
static const uint8_t *hist_page(uint8_t page);
static bool hist_erase(uint8_t page);
static bool hist_write(uint8_t page, uint16_t offset, const uint8_t *data, uint16_t length);

typedef struct
{
  bool active;
  bool dirty;
  uint8_t year, month, day;
  uint8_t saved_hour;
  uint16_t sequence;
  int32_t sum[MACHINE_HISTORY_CHANNELS];
  uint16_t count[MACHINE_HISTORY_CHANNELS];
} HistAccumulator;

static HistAccumulator hist_current;
static bool hist_storage_error;
static bool hist_retry_pending;

static uint16_t hist_crc(const uint8_t *data, uint16_t length)
{
  uint16_t crc = 0xFFFFU;
  while (length--)
  {
    crc ^= (uint16_t)(*data++) << 8U;
    for (uint8_t bit = 0U; bit < 8U; ++bit)
      crc = (crc & 0x8000U) ? (uint16_t)((crc << 1U) ^ 0x1021U) : (uint16_t)(crc << 1U);
  }
  return crc;
}

static uint16_t hist_u16(const uint8_t *data) { return (uint16_t)(data[0] | ((uint16_t)data[1] << 8U)); }
static void hist_put16(uint8_t *data, uint16_t value)
{
  data[0] = (uint8_t)value;
  data[1] = (uint8_t)(value >> 8U);
}

static uint16_t hist_day_key(uint8_t year, uint8_t month, uint8_t day)
{
  return (uint16_t)(year * 372U + (month - 1U) * 31U + (day - 1U));
}

static bool hist_blank(const uint8_t *data, uint16_t length)
{
  while (length--)
    if (*data++ != 0xFFU) return false;
  return true;
}

/* Daily record: yy, mm, dd, mask, 4 x int16 LE, crc16 LE, commit LE. */
static bool hist_day_valid(const uint8_t *slot, MachineHistory *out)
{
  if (hist_u16(slot + 14U) != HIST_DAY_COMMIT || hist_u16(slot + 12U) != hist_crc(slot, 12U) ||
      !machine_date_valid(slot[0], slot[1], slot[2]) || (slot[3] & 0xF0U) != 0U)
    return false;
  if (out)
  {
    memset(out, 0, sizeof(*out));
    out->year = slot[0];
    out->month = slot[1];
    out->day = slot[2];
    out->mask = slot[3];
    for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i)
      out->average[i] = (int16_t)hist_u16(slot + 4U + i * 2U);
  }
  return true;
}

static bool hist_newest_day(uint8_t *page, MachineHistory *newest)
{
  bool found = false;
  uint16_t best = 0U;
  for (uint8_t p = 0U; p < HIST_DAY_PAGE_COUNT; ++p)
    for (uint16_t s = 0U; s < HIST_DAY_SLOTS; ++s)
    {
      MachineHistory item;
      if (!hist_day_valid(hist_page(p) + s * HIST_DAY_SLOT, &item)) continue;
      uint16_t key = hist_day_key(item.year, item.month, item.day);
      if (!found || key > best)
      {
        found = true;
        best = key;
        if (page) *page = p;
        if (newest) *newest = item;
      }
    }
  return found;
}

static bool hist_write_day(uint8_t page, uint16_t slot, const MachineHistory *day)
{
  uint8_t data[HIST_DAY_SLOT];
  memset(data, 0xFF, sizeof(data));
  data[0] = day->year;
  data[1] = day->month;
  data[2] = day->day;
  data[3] = day->mask;
  for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i)
    hist_put16(data + 4U + i * 2U, (uint16_t)day->average[i]);
  hist_put16(data + 12U, hist_crc(data, 12U));
  if (!hist_write(page, (uint16_t)(slot * HIST_DAY_SLOT), data, 12U + 2U)) return false;
  hist_put16(data + 14U, HIST_DAY_COMMIT);
  return hist_write(page, (uint16_t)(slot * HIST_DAY_SLOT + 14U), data + 14U, 2U);
}

static bool hist_store_day(const MachineHistory *day)
{
  uint8_t page = 0U;
  MachineHistory newest;
  bool any = hist_newest_day(&page, &newest);
  if (any && hist_day_key(day->year, day->month, day->day) <=
             hist_day_key(newest.year, newest.month, newest.day))
    return hist_day_key(day->year, day->month, day->day) ==
           hist_day_key(newest.year, newest.month, newest.day);
  for (uint16_t s = 0U; s < HIST_DAY_SLOTS; ++s)
    if (hist_blank(hist_page(page) + s * HIST_DAY_SLOT, HIST_DAY_SLOT))
      return hist_write_day(page, s, day);

  /* Full page: copy the newest retained days to the other page first. */
  uint8_t other = (uint8_t)(1U - page);
  MachineHistory keep[MACHINE_HISTORY_DAYS - 1U];
  uint8_t kept = 0U;
  for (uint16_t s = 0U; s < HIST_DAY_SLOTS; ++s)
  {
    MachineHistory item;
    if (!hist_day_valid(hist_page(page) + s * HIST_DAY_SLOT, &item)) continue;
    if (kept == MACHINE_HISTORY_DAYS - 1U)
    {
      memmove(&keep[0], &keep[1], sizeof(keep) - sizeof(keep[0]));
      --kept;
    }
    keep[kept++] = item;
  }
  if (!hist_erase(other)) return false;
  for (uint8_t i = 0U; i < kept; ++i)
    if (!hist_write_day(other, i, &keep[i])) return false;
  if (!hist_write_day(other, kept, day)) return false;
  return hist_erase(page);
}

static bool hist_lookup_day(uint8_t year, uint8_t month, uint8_t day, MachineHistory *out)
{
  for (uint8_t p = 0U; p < HIST_DAY_PAGE_COUNT; ++p)
    for (uint16_t s = 0U; s < HIST_DAY_SLOTS; ++s)
    {
      MachineHistory item;
      if (hist_day_valid(hist_page(p) + s * HIST_DAY_SLOT, &item) &&
          item.year == year && item.month == month && item.day == day)
      {
        *out = item;
        return true;
      }
    }
  return false;
}

static int16_t hist_average(int32_t sum, uint16_t count)
{
  int32_t half = (int32_t)(count / 2U);
  return (int16_t)((sum >= 0 ? sum + half : sum - half) / (int32_t)count);
}

static void hist_finish_day(MachineHistory *day)
{
  memset(day, 0, sizeof(*day));
  day->year = hist_current.year;
  day->month = hist_current.month;
  day->day = hist_current.day;
  for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i)
    if (hist_current.count[i])
    {
      day->mask |= (uint8_t)(1U << i);
      day->average[i] = hist_average(hist_current.sum[i], hist_current.count[i]);
    }
}

static bool hist_accumulator_has_data(void)
{
  for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i)
    if (hist_current.count[i]) return true;
  return false;
}

/* Checkpoint: yy, mm, dd, hour, sequence, 4 x int32 sums, 4 x uint16 counts, crc. */
static bool hist_cp_valid(const uint8_t *slot, HistAccumulator *out)
{
  uint16_t crc = hist_crc(slot, 30U);
  if (crc == 0xFFFFU) crc = 0U;
  if (hist_u16(slot + 30U) != crc || !machine_date_valid(slot[0], slot[1], slot[2]) || slot[3] > 23U)
    return false;
  if (out)
  {
    memset(out, 0, sizeof(*out));
    out->active = true;
    out->year = slot[0];
    out->month = slot[1];
    out->day = slot[2];
    out->saved_hour = slot[3];
    out->sequence = hist_u16(slot + 4U);
    for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i)
    {
      out->sum[i] = (int32_t)((uint32_t)hist_u16(slot + 6U + i * 4U) |
                              ((uint32_t)hist_u16(slot + 8U + i * 4U) << 16U));
      out->count[i] = hist_u16(slot + 22U + i * 2U);
    }
  }
  return true;
}

static bool hist_newest_cp(uint8_t *page, uint16_t *slot, HistAccumulator *out)
{
  bool found = false;
  uint16_t best = 0U;
  for (uint8_t p = HIST_DAY_PAGE_COUNT; p < HIST_PAGE_COUNT; ++p)
    for (uint16_t s = 0U; s < HIST_CP_SLOTS; ++s)
    {
      HistAccumulator item;
      if (!hist_cp_valid(hist_page(p) + s * HIST_CP_SLOT, &item)) continue;
      if (!found || (int16_t)(item.sequence - best) > 0)
      {
        found = true;
        best = item.sequence;
        *page = p;
        *slot = s;
        if (out) *out = item;
      }
    }
  return found;
}

static bool hist_save_checkpoint(uint8_t hour)
{
  uint8_t page = HIST_DAY_PAGE_COUNT;
  uint16_t slot = 0U;
  uint8_t data[HIST_CP_SLOT];
  bool found = hist_newest_cp(&page, &slot, 0);
  bool placed = false;
  if (found)
  {
    for (uint16_t s = (uint16_t)(slot + 1U); s < HIST_CP_SLOTS; ++s)
      if (hist_blank(hist_page(page) + s * HIST_CP_SLOT, HIST_CP_SLOT))
      {
        slot = s;
        placed = true;
        break;
      }
    if (!placed)
    {
      page = (uint8_t)(page == HIST_DAY_PAGE_COUNT ? HIST_DAY_PAGE_COUNT + 1U : HIST_DAY_PAGE_COUNT);
      if (!hist_erase(page)) return false;
      slot = 0U;
      placed = true;
    }
  }
  else
  {
    for (uint8_t p = HIST_DAY_PAGE_COUNT; p < HIST_PAGE_COUNT && !placed; ++p)
      for (uint16_t s = 0U; s < HIST_CP_SLOTS; ++s)
        if (hist_blank(hist_page(p) + s * HIST_CP_SLOT, HIST_CP_SLOT))
        {
          page = p;
          slot = s;
          placed = true;
          break;
        }
    if (!placed)
    {
      if (!hist_erase(HIST_DAY_PAGE_COUNT)) return false;
      page = HIST_DAY_PAGE_COUNT;
      slot = 0U;
    }
  }
  memset(data, 0xFF, sizeof(data));
  data[0] = hist_current.year;
  data[1] = hist_current.month;
  data[2] = hist_current.day;
  data[3] = hour;
  hist_put16(data + 4U, (uint16_t)(hist_current.sequence + 1U));
  for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS; ++i)
  {
    hist_put16(data + 6U + i * 4U, (uint16_t)((uint32_t)hist_current.sum[i]));
    hist_put16(data + 8U + i * 4U, (uint16_t)((uint32_t)hist_current.sum[i] >> 16U));
    hist_put16(data + 22U + i * 2U, hist_current.count[i]);
  }
  uint16_t crc = hist_crc(data, 30U);
  if (crc == 0xFFFFU) crc = 0U;
  hist_put16(data + 30U, crc);
  if (!hist_write(page, (uint16_t)(slot * HIST_CP_SLOT), data, 30U)) return false;
  if (!hist_write(page, (uint16_t)(slot * HIST_CP_SLOT + 30U), data + 30U, 2U)) return false;
  ++hist_current.sequence;
  hist_current.saved_hour = hour;
  hist_current.dirty = false;
  return true;
}

static void hist_start_day(const HistDateTime *now)
{
  uint16_t sequence = hist_current.sequence;
  memset(&hist_current, 0, sizeof(hist_current));
  hist_current.active = true;
  hist_current.sequence = sequence;
  hist_current.year = now->year;
  hist_current.month = now->month;
  hist_current.day = now->day;
  hist_current.saved_hour = now->hour;
}

static bool hist_finalize_current(void)
{
  MachineHistory day;
  if (!hist_current.active || !hist_accumulator_has_data()) return true;
  hist_finish_day(&day);
  if (hist_store_day(&day)) return true;
  hist_storage_error = true;
  return false;
}

/* Restores the running day after a restart; an older day is finished first. */
static void hist_init(void)
{
  uint8_t page;
  uint16_t slot;
  HistDateTime now;
  HistAccumulator saved;
  hist_storage_error = false;
  hist_retry_pending = false;
  memset(&hist_current, 0, sizeof(hist_current));
  if (hist_newest_cp(&page, &slot, &saved)) hist_current = saved;
  if (hist_rtc_valid() && hist_rtc_get(&now))
  {
    if (hist_current.active &&
        (hist_current.year != now.year || hist_current.month != now.month || hist_current.day != now.day))
    {
      if (hist_day_key(now.year, now.month, now.day) >
          hist_day_key(hist_current.year, hist_current.month, hist_current.day) &&
          hist_finalize_current())
        hist_start_day(&now);
      else
      {
        hist_storage_error = true;
        hist_retry_pending = true;
      }
    }
  }
}

static bool hist_poll(void)
{
  HistDateTime now;
  if (hist_retry_pending) return false;
  if (!hist_rtc_valid() || !hist_rtc_get(&now)) return false;
  if (!hist_current.active)
    hist_start_day(&now);
  else if (hist_current.year != now.year || hist_current.month != now.month ||
           hist_current.day != now.day)
  {
    if (hist_day_key(now.year, now.month, now.day) <
        hist_day_key(hist_current.year, hist_current.month, hist_current.day) ||
        !hist_finalize_current())
    {
      hist_storage_error = true;
      hist_retry_pending = true;
      return false;
    }
    hist_start_day(&now);
  }
  if (hist_current.dirty && now.hour != hist_current.saved_hour && !hist_save_checkpoint(now.hour))
  {
    hist_storage_error = true;
    hist_retry_pending = true;
  }
  return true;
}

static void hist_add_sample(const MachinePacket *sample, uint8_t sensor_count)
{
  hist_retry_pending = false;
  if (!hist_poll() || !hist_current.active) return;
  for (uint8_t i = 0U; i < MACHINE_HISTORY_CHANNELS && i < sensor_count; ++i)
  {
    if (!sample->sensor_valid[i] || hist_current.count[i] == 0xFFFFU) continue;
    float tenths = sample->sensor_temperature[i] * 10.0f;
    hist_current.sum[i] += (int32_t)(tenths >= 0.0f ? tenths + 0.5f : tenths - 0.5f);
    ++hist_current.count[i];
    hist_current.dirty = true;
  }
}

/* Builds the response for a received history request in response. */
static void hist_handle_request(const MachineHistory *request, MachineHistory *response)
{
  HistDateTime now;
  memset(response, 0, sizeof(*response));
  response->id = request->id;
  response->year = request->year;
  response->month = request->month;
  response->day = request->day;
  if (request->op == MACHINE_HISTORY_OP_TIME)
  {
    HistDateTime time = {request->year, request->month, request->day,
                         request->hour, request->minute, request->second};
    if ((!hist_rtc_valid() || !hist_rtc_get(&now)) && !hist_rtc_set(&time))
      response->status = MACHINE_HISTORY_NO_CLOCK;
    else
    {
      if (hist_rtc_get(&now))
      {
        response->year = now.year;
        response->month = now.month;
        response->day = now.day;
      }
      response->status = MACHINE_HISTORY_OK;
    }
    return;
  }
  if (!hist_rtc_valid() || !hist_rtc_get(&now))
    response->status = MACHINE_HISTORY_NO_CLOCK;
  else if (hist_current.active &&
           now.year == hist_current.year && now.month == hist_current.month &&
           now.day == hist_current.day && request->year == hist_current.year &&
           request->month == hist_current.month && request->day == hist_current.day &&
           hist_accumulator_has_data())
  {
    hist_finish_day(response);
    response->id = request->id;
    response->status = MACHINE_HISTORY_OK;
  }
  else if (hist_lookup_day(request->year, request->month, request->day, response))
  {
    response->id = request->id;
    response->status = MACHINE_HISTORY_OK;
  }
  else
    response->status = MACHINE_HISTORY_NO_DATA;
}

#endif

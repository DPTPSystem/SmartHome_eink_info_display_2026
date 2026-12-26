#ifndef HISTORY_CLIENT_H
#define HISTORY_CLIENT_H

#include "machine_history.h"
#include "statistics.h"

#define HC_RETRY_MS 500U
#define HC_TIMEOUT_MS 4000U
#define HC_PAUSE_MS 30000U
#define HC_YESTERDAY_RETRY_MS 600000U
#define HC_TODAY_REFRESH_MS 300000U

/* A beltéri RAM-tábla az aktuális és a lezárt napokat is lekéri. */
typedef struct
{
  StatisticsHxDay days[MACHINE_HISTORY_DAYS];
  bool pending, need_time;
  uint8_t id, op, year, month, day;
  uint32_t started, sent, pause_until;
  bool paused, changed;
  bool today_requested, finalize_previous;
  bool yesterday_retry;
  uint8_t today_year, today_month, today_day;
  uint32_t today_sent;
  uint32_t yesterday_retry_at;
} HistoryClient;

static inline uint32_t hc_key(uint8_t year, uint8_t month, uint8_t day)
{
  return ((uint32_t)year << 16U) | ((uint32_t)month << 8U) | day;
}

static inline void hc_init(HistoryClient *c)
{
  memset(c, 0, sizeof(*c));
}

static inline StatisticsHxDay *hc_slot(HistoryClient *c, uint8_t y, uint8_t m, uint8_t d,
                                       bool allocate)
{
  StatisticsHxDay *oldest = &c->days[0];
  for (uint8_t i = 0U; i < MACHINE_HISTORY_DAYS; ++i)
  {
    StatisticsHxDay *slot = &c->days[i];
    if ((slot->mask & STATISTICS_HX_KNOWN) != 0U &&
        slot->year == y && slot->month == m && slot->day == d) return slot;
  }
  if (!allocate) return NULL;
  for (uint8_t i = 0U; i < MACHINE_HISTORY_DAYS; ++i)
  {
    StatisticsHxDay *slot = &c->days[i];
    if ((slot->mask & STATISTICS_HX_KNOWN) == 0U) return slot;
    if (hc_key(slot->year, slot->month, slot->day) <
        hc_key(oldest->year, oldest->month, oldest->day)) oldest = slot;
  }
  return oldest;
}

static inline bool hc_send(HistoryClient *c, uint32_t now, uint8_t *out,
                           uint8_t op, uint8_t y, uint8_t m, uint8_t d,
                           uint8_t hh, uint8_t mi, uint8_t ss)
{
  MachineHistory request = {0};
  request.id = ++c->id;
  request.op = op;
  request.year = y;
  request.month = m;
  request.day = d;
  request.hour = hh;
  request.minute = mi;
  request.second = ss;
  c->op = op;
  c->year = y;
  c->month = m;
  c->day = d;
  c->pending = true;
  c->started = now;
  c->sent = now;
  machine_history_encode_request(out, &request);
  return true;
}

/* Igaz, ha az out puffert most kell elkuldeni (uj vagy ismetelt keres). */
static inline bool hc_next_request(HistoryClient *c, uint32_t now,
                                   uint8_t y, uint8_t m, uint8_t d,
                                   uint8_t hh, uint8_t mi, uint8_t ss, uint8_t *out)
{
  if (!machine_date_valid(y, m, d) || hh > 23U || mi > 59U || ss > 59U) return false;
  if (c->pending)
  {
    MachineHistory request = {0};
    if ((now - c->started) >= HC_TIMEOUT_MS)
    {
      c->pending = false;
      c->paused = true;
      c->pause_until = now + HC_PAUSE_MS;
      return false;
    }
    if ((now - c->sent) < HC_RETRY_MS) return false;
    request.id = c->id;
    request.op = c->op;
    request.year = c->year;
    request.month = c->month;
    request.day = c->day;
    if (c->op == MACHINE_HISTORY_OP_TIME)
    {
      request.hour = hh;
      request.minute = mi;
      request.second = ss;
    }
    machine_history_encode_request(out, &request);
    c->sent = now;
    return true;
  }
  if (c->paused && (int32_t)(now - c->pause_until) < 0) return false;
  c->paused = false;
  if (c->need_time)
    return hc_send(c, now, out, MACHINE_HISTORY_OP_TIME, y, m, d, hh, mi, ss);
  if (!c->today_requested || c->today_year != y || c->today_month != m || c->today_day != d)
  {
    if (c->today_requested) c->finalize_previous = true;
    c->today_requested = true;
    c->today_year = y; c->today_month = m; c->today_day = d;
    c->today_sent = now;
    return hc_send(c, now, out, MACHINE_HISTORY_OP_DAY, y, m, d, 0U, 0U, 0U);
  }
  if ((now - c->today_sent) >= HC_TODAY_REFRESH_MS)
  {
    c->today_sent = now;
    return hc_send(c, now, out, MACHINE_HISTORY_OP_DAY, y, m, d, 0U, 0U, 0U);
  }
  if (c->yesterday_retry && (int32_t)(now - c->yesterday_retry_at) >= 0)
    c->yesterday_retry = false;
  if (c->finalize_previous && !c->yesterday_retry)
  {
    uint8_t ry = y, rm = m, rd = d;
    machine_date_previous(&ry, &rm, &rd);
    return hc_send(c, now, out, MACHINE_HISTORY_OP_DAY, ry, rm, rd, 0U, 0U, 0U);
  }
  /* A legfrissebb elozmenyek legyenek lathatok eloszor. */
  for (uint8_t k = 1U; k < MACHINE_HISTORY_DAYS; ++k)
  {
    if (k == 1U && c->yesterday_retry) continue;
    uint8_t ry = y, rm = m, rd = d;
    for (uint8_t i = 0U; i < k; ++i) machine_date_previous(&ry, &rm, &rd);
    if (hc_slot(c, ry, rm, rd, false) == NULL)
      return hc_send(c, now, out, MACHINE_HISTORY_OP_DAY, ry, rm, rd, 0U, 0U, 0U);
  }
  return false;
}

/* Igaz, ha a valasz a fuggo keresre vonatkozott. Az y/m/d a beltéri mai datum. */
static inline bool hc_handle_response(HistoryClient *c, uint32_t now,
                                      uint8_t y, uint8_t m, uint8_t d,
                                      const uint8_t *data)
{
  MachineHistory response;
  if (!machine_history_decode_response(data, &response)) return false;
  if (!c->pending || response.id != c->id) return false;
  if (c->op == MACHINE_HISTORY_OP_TIME)
  {
    c->pending = false;
    if (response.status == MACHINE_HISTORY_OK) c->need_time = false;
    else
    {
      c->paused = true;
      c->pause_until = now + HC_PAUSE_MS;
    }
    return true;
  }
  if (response.year != c->year || response.month != c->month || response.day != c->day)
    return false;
  c->pending = false;
  if (response.status == MACHINE_HISTORY_NO_CLOCK)
  {
    if (response.year == y && response.month == m && response.day == d)
      c->today_requested = false;
    c->need_time = true;
    return true;
  }
  if (response.year == y && response.month == m && response.day == d &&
      response.status == MACHINE_HISTORY_NO_DATA)
    return true;
  {
    uint8_t py = y, pm = m, pd = d;
    machine_date_previous(&py, &pm, &pd);
    if (response.status == MACHINE_HISTORY_NO_DATA && response.year == py &&
        response.month == pm && response.day == pd)
    {
      /* A tegnapi nap lehet, hogy a kulteri egyseg meg nem zarta le. */
      c->yesterday_retry = true;
      c->yesterday_retry_at = now + HC_YESTERDAY_RETRY_MS;
      return true;
    }
    if (response.year == py && response.month == pm && response.day == pd)
      c->finalize_previous = false;
  }
  {
    StatisticsHxDay *slot = hc_slot(c, response.year, response.month, response.day, true);
    slot->year = response.year;
    slot->month = response.month;
    slot->day = response.day;
    slot->mask = (uint8_t)(STATISTICS_HX_KNOWN |
                           (response.status == MACHINE_HISTORY_OK ? response.mask : 0U));
    for (uint8_t i = 0U; i < STATISTICS_HX_CHANNELS; ++i)
      slot->average[i] = response.average[i];
    c->changed = true;
  }
  return true;
}

static inline bool hc_take_changed(HistoryClient *c)
{
  bool changed = c->changed;
  c->changed = false;
  return changed;
}

#endif

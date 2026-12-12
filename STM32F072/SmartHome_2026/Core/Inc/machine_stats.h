#ifndef MACHINE_STATS_H
#define MACHINE_STATS_H

#include "statistics.h"
#include <string.h>

/* A gephaz (kulteri egyseg AM2320) napi min/max erteke csak RAM-ban el;
 * az outdoor_* mezok a gephaz adatait tartjak. */
typedef struct
{
  Statistics_Day days[STATISTICS_DAYS];
} MachineStats;

static inline void machine_stats_init(MachineStats *s) { memset(s, 0, sizeof(*s)); }

static inline int machine_stats_round(float value)
{
  return (int)(value >= 0.0f ? value + 0.5f : value - 0.5f);
}

static inline bool machine_stats_record(MachineStats *s, uint8_t y, uint8_t m, uint8_t d,
                                        float temperature, float humidity)
{
  Statistics_Day *slot = NULL, *oldest = &s->days[0];
  int t = machine_stats_round(temperature);
  int h = machine_stats_round(humidity);
  if (y > 99U || m < 1U || m > 12U || d < 1U || d > 31U ||
      t < -40 || t > 80 || h < 0 || h > 100) return false;
  for (uint8_t i = 0U; i < STATISTICS_DAYS; ++i)
  {
    Statistics_Day *day = &s->days[i];
    if (day->valid != 0U && day->year == y && day->month == m && day->day == d) slot = day;
    if (day->valid == 0U) { if (oldest->valid != 0U) oldest = day; }
    else if (oldest->valid != 0U &&
             (((uint32_t)day->year << 16) | ((uint32_t)day->month << 8) | day->day) <
             (((uint32_t)oldest->year << 16) | ((uint32_t)oldest->month << 8) | oldest->day))
      oldest = day;
  }
  if (slot == NULL)
  {
    slot = oldest;
    memset(slot, 0, sizeof(*slot));
    slot->year = y;
    slot->month = m;
    slot->day = d;
    slot->valid = STATISTICS_OUTDOOR_VALID;
    slot->outdoor_high = slot->outdoor_low = (int8_t)t;
    slot->outdoor_humidity_high = slot->outdoor_humidity_low = (uint8_t)h;
    return true;
  }
  {
    bool changed = (t > slot->outdoor_high) || (t < slot->outdoor_low) ||
                   (h > slot->outdoor_humidity_high) || (h < slot->outdoor_humidity_low);
    if (t > slot->outdoor_high) slot->outdoor_high = (int8_t)t;
    if (t < slot->outdoor_low) slot->outdoor_low = (int8_t)t;
    if (h > slot->outdoor_humidity_high) slot->outdoor_humidity_high = (uint8_t)h;
    if (h < slot->outdoor_humidity_low) slot->outdoor_humidity_low = (uint8_t)h;
    return changed;
  }
}

#endif

#include "statistics.h"
#include "flash.h"
#include <string.h>

#ifdef DEBUG
#pragma GCC push_options
#pragma GCC optimize ("Os")
#endif

#define STAT_MAGIC 0x5354U
#define STAT_VERSION 2U
#define STAT_COMMIT 0xA55AU
#define STAT_LEGACY_BYTES 70U
#define STAT_HEADER_BYTES 16U
#define STAT_BASE_OFFSET (STAT_LEGACY_BYTES + STAT_HEADER_BYTES)
#define STAT_BASE_BYTES (STATISTICS_DAYS * sizeof(Statistics_Day))
#define STAT_V1_LOG_OFFSET (STAT_BASE_OFFSET + STAT_BASE_BYTES)
#define STAT_LOG_OFFSET (STAT_BASE_OFFSET + 2U * STAT_BASE_BYTES)
#define STAT_V1_ENTRY_BYTES 18U
#define STAT_ENTRY_BYTES 30U

_Static_assert(sizeof(Statistics_Day) == 12U, "Unexpected statistics layout");
_Static_assert(STAT_LOG_OFFSET + 24U * STAT_ENTRY_BYTES <= FLASH_PAGE_SIZE,
               "Daily journal does not fit");

typedef struct
{
  Statistics_Day days[STATISTICS_DAYS];
  Statistics_Day machine[STATISTICS_DAYS];
  uint8_t year, month, day, hour;
} Statistics_State;

static Statistics_State current;
static Statistics_State candidate;
static Statistics_State verified;
static uint32_t active_page;
static uint32_t generation;
static uint16_t active_version;
static bool initialized;

static uint16_t crc_byte(uint16_t crc, uint8_t value)
{
  crc ^= (uint16_t)value << 8U;
  for (uint8_t bit = 0; bit < 8U; bit++)
  {
    crc = (crc & 0x8000U) ? (uint16_t)((crc << 1U) ^ 0x1021U) :
                            (uint16_t)(crc << 1U);
  }
  return crc;
}

static uint16_t crc_bytes(uint16_t crc, const uint8_t *bytes, uint32_t count)
{
  for (uint32_t i = 0U; i < count; i++)
  {
    crc = crc_byte(crc, bytes[i]);
  }
  return crc;
}

static void read_bytes(uint32_t address, uint8_t *bytes, uint32_t length)
{
  for (uint32_t i = 0U; i < length; i += 2U)
  {
    uint16_t word = FlashRead(address + i);
    bytes[i] = (uint8_t)word;
    bytes[i + 1U] = (uint8_t)(word >> 8U);
  }
}

static HAL_StatusTypeDef write_bytes(uint32_t address, const uint8_t *bytes,
                                     uint32_t length)
{
  for (uint32_t i = 0U; i < length; i += 2U)
  {
    uint16_t word = (uint16_t)bytes[i] | ((uint16_t)bytes[i + 1U] << 8U);
    HAL_StatusTypeDef status = FlashWrite(address + i, word);
    if (status != HAL_OK)
    {
      return status;
    }
  }
  return HAL_OK;
}

static bool erased(uint32_t address, uint32_t length)
{
  for (uint32_t i = 0U; i < length; i += 2U)
  {
    if (FlashRead(address + i) != 0xFFFFU)
    {
      return false;
    }
  }
  return true;
}

static bool ordinal(uint8_t year, uint8_t month, uint8_t day, uint32_t *result)
{
  static const uint8_t lengths[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  uint8_t max_day;
  uint32_t days = 0U;

  if ((year > 99U) || (month < 1U) || (month > 12U))
  {
    return false;
  }
  max_day = lengths[month - 1U];
  if ((month == 2U) && ((year % 4U) == 0U)) max_day++;
  if ((day < 1U) || (day > max_day)) return false;
  for (uint32_t y = 0U; y < year; y++) days += ((y % 4U) == 0U) ? 366U : 365U;
  for (uint8_t m = 1U; m < month; m++)
  {
    days += lengths[m - 1U];
    if ((m == 2U) && ((year % 4U) == 0U)) days++;
  }
  *result = days + day - 1U;
  return true;
}

static bool valid_state_date(const Statistics_State *state, uint32_t *day_number)
{
  return (state->hour <= 23U) &&
         ordinal(state->year, state->month, state->day, day_number);
}

static uint16_t snapshot_crc(uint32_t page, const Statistics_State *state,
                             uint32_t sequence, uint16_t version)
{
  uint16_t crc = 0xFFFFU;
  uint8_t legacy[STAT_LEGACY_BYTES];
  uint8_t metadata[] = {
    (uint8_t)sequence, (uint8_t)(sequence >> 8U),
    (uint8_t)(sequence >> 16U), (uint8_t)(sequence >> 24U),
    state->year, state->month, state->day, state->hour
  };
  read_bytes(page, legacy, sizeof(legacy));
  crc = crc_bytes(crc, legacy, sizeof(legacy));
  crc = crc_bytes(crc, metadata, sizeof(metadata));
  crc = crc_bytes(crc, (const uint8_t *)state->days, sizeof(state->days));
  if (version >= 2U)
    crc = crc_bytes(crc, (const uint8_t *)state->machine, sizeof(state->machine));
  return crc;
}

static bool load_page(uint32_t page, Statistics_State *state, uint32_t *sequence,
                      uint16_t *version)
{
  uint8_t metadata[8];
  uint32_t day_number;
  uint16_t page_version = FlashRead(page + 72U);
  if ((FlashRead(page + 70U) != STAT_MAGIC) ||
      (page_version != 1U && page_version != STAT_VERSION) ||
      (FlashRead(page + 84U) != STAT_COMMIT)) return false;
  memset(state, 0, sizeof(*state));
  read_bytes(page + 74U, metadata, sizeof(metadata));
  *sequence = (uint32_t)metadata[0] | ((uint32_t)metadata[1] << 8U) |
              ((uint32_t)metadata[2] << 16U) | ((uint32_t)metadata[3] << 24U);
  state->year = metadata[4];
  state->month = metadata[5];
  state->day = metadata[6];
  state->hour = metadata[7];
  read_bytes(page + STAT_BASE_OFFSET, (uint8_t *)state->days, sizeof(state->days));
  if (page_version >= 2U)
    read_bytes(page + STAT_BASE_OFFSET + STAT_BASE_BYTES,
               (uint8_t *)state->machine, sizeof(state->machine));
  if (!valid_state_date(state, &day_number) ||
      FlashRead(page + 82U) != snapshot_crc(page, state, *sequence, page_version)) return false;

  uint32_t entry_bytes = page_version == 1U ? STAT_V1_ENTRY_BYTES : STAT_ENTRY_BYTES;
  uint32_t payload_bytes = entry_bytes - 4U;
  for (uint32_t offset = page_version == 1U ? STAT_V1_LOG_OFFSET : STAT_LOG_OFFSET;
       offset + entry_bytes <= FLASH_PAGE_SIZE; offset += entry_bytes)
  {
    uint8_t payload[STAT_ENTRY_BYTES - 4U];
    uint32_t entry_day;
    Statistics_Day entry;
    if (FlashRead(page + offset + payload_bytes + 2U) != STAT_COMMIT) continue;
    read_bytes(page + offset, payload, payload_bytes);
    if (FlashRead(page + offset + payload_bytes) != crc_bytes(0xFFFFU, payload, payload_bytes))
      return false;
    memcpy(&entry, payload, sizeof(entry));
    uint8_t hour = payload[page_version == 1U ? 12U : 24U];
    if (!ordinal(entry.year, entry.month, entry.day, &entry_day) || hour > 23U)
      return false;
    state->days[entry_day % STATISTICS_DAYS] = entry;
    if (page_version >= 2U)
      memcpy(&state->machine[entry_day % STATISTICS_DAYS], payload + 12U, sizeof(entry));
    state->year = entry.year;
    state->month = entry.month;
    state->day = entry.day;
    state->hour = hour;
  }
  *version = page_version;
  return true;
}

static HAL_StatusTypeDef write_snapshot(uint32_t target, uint32_t source,
                                        const Statistics_State *state, uint32_t sequence)
{
  uint8_t legacy[STAT_LEGACY_BYTES];
  uint8_t metadata[] = {
    (uint8_t)sequence, (uint8_t)(sequence >> 8U),
    (uint8_t)(sequence >> 16U), (uint8_t)(sequence >> 24U),
    state->year, state->month, state->day, state->hour
  };
  HAL_StatusTypeDef status;
  read_bytes(source, legacy, sizeof(legacy));
  status = FlashErasePage(target);
  if (status != HAL_OK) return status;
  status = FlashWrite(target + 70U, STAT_MAGIC);
  if (status == HAL_OK) status = FlashWrite(target + 72U, STAT_VERSION);
  if (status == HAL_OK) status = write_bytes(target, legacy, sizeof(legacy));
  if (status == HAL_OK) status = write_bytes(target + 74U, metadata, sizeof(metadata));
  if (status == HAL_OK)
    status = write_bytes(target + STAT_BASE_OFFSET, (const uint8_t *)state->days,
                         sizeof(state->days));
  if (status == HAL_OK)
    status = write_bytes(target + STAT_BASE_OFFSET + STAT_BASE_BYTES,
                         (const uint8_t *)state->machine, sizeof(state->machine));
  if (status == HAL_OK) status = FlashWrite(target + 82U, snapshot_crc(source, state, sequence, STAT_VERSION));
  if (status == HAL_OK) status = FlashWrite(target + 84U, STAT_COMMIT);
  if (status == HAL_OK)
  {
    uint32_t read_sequence;
    uint16_t version;
    if (!load_page(target, &verified, &read_sequence, &version) || version != STAT_VERSION ||
        read_sequence != sequence || memcmp(&verified, state, sizeof(*state)) != 0)
    {
      status = HAL_ERROR;
    }
  }
  return status;
}

HAL_StatusTypeDef Statistics_Init(void)
{
  uint32_t first_seq = 0U, second_seq = 0U;
  uint16_t first_version = 0U, second_version = 0U;
  bool first = load_page(FlashAddr, &current, &first_seq, &first_version);
  bool second = load_page(FLASH_BACKUP_ADDR, &candidate, &second_seq, &second_version);
  initialized = false;

  if (first || second)
  {
    if (second && (!first || ((second_seq != first_seq) &&
                                (uint32_t)(second_seq - first_seq) < 0x80000000U)))
    {
      current = candidate;
      active_page = FLASH_BACKUP_ADDR;
      generation = second_seq;
      active_version = second_version;
    }
    else
    {
      active_page = FlashAddr;
      generation = first_seq;
      active_version = first_version;
    }
    initialized = true;
    return HAL_OK;
  }

  if (!erased(FlashAddr + STAT_LEGACY_BYTES, FLASH_PAGE_SIZE - STAT_LEGACY_BYTES) ||
      (!erased(FLASH_BACKUP_ADDR, FLASH_PAGE_SIZE) &&
       ((FlashRead(FLASH_BACKUP_ADDR + 70U) != STAT_MAGIC) ||
        (FlashRead(FLASH_BACKUP_ADDR + 72U) != STAT_VERSION &&
         FlashRead(FLASH_BACKUP_ADDR + 72U) != 1U) ||
        FlashRead(FLASH_BACKUP_ADDR + 84U) == STAT_COMMIT)))
  {
    return HAL_ERROR;
  }
  memset(&current, 0, sizeof(current));
  active_page = 0U;
  generation = 0U;
  active_version = STAT_VERSION;
  initialized = true;
  return HAL_OK;
}

static void prepare_day(Statistics_State *state, const RTC_DateTypeDef *date,
                        const RTC_TimeTypeDef *time, uint32_t day_number)
{
  for (uint32_t i = 0U; i < STATISTICS_DAYS; i++)
  {
    uint32_t stored_day;
    Statistics_Day *entry = &state->days[i];
    if (!ordinal(entry->year, entry->month, entry->day, &stored_day) ||
        stored_day > day_number || day_number - stored_day >= STATISTICS_DAYS)
      memset(entry, 0, sizeof(*entry));
    entry = &state->machine[i];
    if (!ordinal(entry->year, entry->month, entry->day, &stored_day) ||
        stored_day > day_number || day_number - stored_day >= STATISTICS_DAYS)
      memset(entry, 0, sizeof(*entry));
  }
  Statistics_Day *entry = &state->days[day_number % STATISTICS_DAYS];
  if ((entry->year != date->Year) || (entry->month != date->Month) ||
      (entry->day != date->Date))
  {
    memset(entry, 0, sizeof(*entry));
    entry->year = date->Year;
    entry->month = date->Month;
    entry->day = date->Date;
  }
  entry = &state->machine[day_number % STATISTICS_DAYS];
  if (entry->year != date->Year || entry->month != date->Month || entry->day != date->Date)
  {
    memset(entry, 0, sizeof(*entry));
    entry->year = date->Year;
    entry->month = date->Month;
    entry->day = date->Date;
  }
  state->year = date->Year;
  state->month = date->Month;
  state->day = date->Date;
  state->hour = time->Hours;
}

HAL_StatusTypeDef Statistics_Advance(const RTC_DateTypeDef *date,
                                     const RTC_TimeTypeDef *time)
{
  uint32_t day_number, old_day;
  HAL_StatusTypeDef status;
  if (!initialized || date == NULL || time == NULL || time->Hours > 23U ||
      !ordinal(date->Year, date->Month, date->Date, &day_number)) return HAL_ERROR;
  if (active_page == 0U)
  {
    prepare_day(&current, date, time, day_number);
    status = write_snapshot(FLASH_BACKUP_ADDR, FlashAddr, &current, 1U);
    if (status == HAL_OK) { active_page = FLASH_BACKUP_ADDR; generation = 1U; active_version = STAT_VERSION; }
    return status;
  }
  if (!valid_state_date(&current, &old_day) || day_number < old_day) return HAL_ERROR;
  if (day_number != old_day || active_version != STAT_VERSION)
  {
    candidate = current;
    prepare_day(&candidate, date, time, day_number);
    uint32_t target = (active_page == FlashAddr) ? FLASH_BACKUP_ADDR : FlashAddr;
    status = write_snapshot(target, active_page, &candidate, generation + 1U);
    if (status == HAL_OK)
    {
      current = candidate;
      active_page = target;
      generation++;
      active_version = STAT_VERSION;
    }
    return status;
  }
  if (current.hour == time->Hours) return HAL_OK;

  uint8_t payload[STAT_ENTRY_BYTES - 4U];
  memcpy(payload, &current.days[day_number % STATISTICS_DAYS], sizeof(Statistics_Day));
  memcpy(payload + 12U, &current.machine[day_number % STATISTICS_DAYS], sizeof(Statistics_Day));
  payload[24] = time->Hours;
  payload[25] = 0U;
  for (uint32_t offset = STAT_LOG_OFFSET;
       offset + STAT_ENTRY_BYTES <= FLASH_PAGE_SIZE; offset += STAT_ENTRY_BYTES)
  {
    if (!erased(active_page + offset, STAT_ENTRY_BYTES)) continue;
    status = write_bytes(active_page + offset, payload, sizeof(payload));
    if (status == HAL_OK)
      status = FlashWrite(active_page + offset + sizeof(payload), crc_bytes(0xFFFFU, payload, sizeof(payload)));
    if (status == HAL_OK) status = FlashWrite(active_page + offset + sizeof(payload) + 2U, STAT_COMMIT);
    if (status == HAL_OK) current.hour = time->Hours;
    return status;
  }
  candidate = current;
  candidate.hour = time->Hours;
  uint32_t target = (active_page == FlashAddr) ? FLASH_BACKUP_ADDR : FlashAddr;
  status = write_snapshot(target, active_page, &candidate, generation + 1U);
  if (status == HAL_OK) { current = candidate; active_page = target; generation++; }
  return status;
}

static bool record_measurement(float temperature, float humidity, bool indoor, bool machine)
{
  uint32_t day_number;
  if (!initialized || active_page == 0U ||
      !(temperature >= (indoor ? -50.0f : -40.0f) &&
        temperature <= (indoor ? 90.0f : 80.0f)) ||
      !(humidity >= 0.0f && humidity <= 100.0f) ||
      !valid_state_date(&current, &day_number)) return false;
  int8_t t = (int8_t)(temperature + ((temperature < 0.0f) ? -0.5f : 0.5f));
  uint8_t h = (uint8_t)(humidity + 0.5f);
  Statistics_Day *entry = machine ? &current.machine[day_number % STATISTICS_DAYS] :
                                    &current.days[day_number % STATISTICS_DAYS];
  uint8_t mask = indoor ? STATISTICS_INDOOR_VALID : STATISTICS_OUTDOOR_VALID;
  int8_t *high = indoor ? &entry->indoor_high : &entry->outdoor_high;
  int8_t *low = indoor ? &entry->indoor_low : &entry->outdoor_low;
  uint8_t *hum_high = indoor ? &entry->indoor_humidity_high : &entry->outdoor_humidity_high;
  uint8_t *hum_low = indoor ? &entry->indoor_humidity_low : &entry->outdoor_humidity_low;
  if ((entry->valid & mask) == 0U)
  {
    *high = *low = t;
    *hum_high = *hum_low = h;
    entry->valid |= mask;
    return true;
  }
  bool changed = (t > *high) || (t < *low) || (h > *hum_high) || (h < *hum_low);
  if (t > *high) *high = t;
  if (t < *low) *low = t;
  if (h > *hum_high) *hum_high = h;
  if (h < *hum_low) *hum_low = h;
  return changed;
}

bool Statistics_RecordIndoor(float temperature, float humidity)
{
  return record_measurement(temperature, humidity, true, false);
}

bool Statistics_RecordOutdoor(float temperature, float humidity)
{
  return record_measurement(temperature, humidity, false, false);
}

bool Statistics_RecordMachine(float temperature, float humidity)
{
  return record_measurement(temperature, humidity, false, true);
}

const Statistics_Day *Statistics_GetMachineDays(void) { return current.machine; }

const Statistics_Day *Statistics_GetDays(void)
{
  return initialized ? current.days : NULL;
}

#ifdef DEBUG
#pragma GCC pop_options
#endif

#include "statistics.h"
#include "flash.h"
#include <string.h>

volatile int test_result;
static unsigned programs;
static int fail_program;
static int corrupt_program;
static bool fail_erase;
static uint8_t saved_flash[2U * FLASH_PAGE_SIZE];

#define CHECK(expr) do { if (!(expr)) { test_result = __LINE__; return; } } while (0)

HAL_StatusTypeDef HAL_FLASH_Unlock(void) { return HAL_OK; }
HAL_StatusTypeDef HAL_FLASH_Lock(void) { return HAL_OK; }
HAL_StatusTypeDef HAL_FLASH_Program(uint32_t type, uint32_t address, uint64_t data)
{
  if (type != FLASH_TYPEPROGRAM_HALFWORD) return HAL_ERROR;
  programs++;
  *(volatile uint16_t *)address = (uint16_t)data ^
      ((corrupt_program > 0 && programs == (unsigned)corrupt_program) ? 1U : 0U);
  return ((fail_program > 0) && (programs == (unsigned)fail_program)) ? HAL_ERROR : HAL_OK;
}
HAL_StatusTypeDef HAL_FLASHEx_Erase(FLASH_EraseInitTypeDef *erase, uint32_t *error)
{
  if ((erase->TypeErase != FLASH_TYPEERASE_PAGES) || (erase->NbPages != 1U) ||
      ((erase->PageAddress != FlashAddr) && (erase->PageAddress != FLASH_BACKUP_ADDR)))
    return HAL_ERROR;
  uint32_t limit = fail_erase ? FLASH_PAGE_SIZE / 2U : FLASH_PAGE_SIZE;
  for (uint32_t i = 0U; i < limit; i += 2U)
    *(volatile uint16_t *)(erase->PageAddress + i) = 0xFFFFU;
  *error = 0xFFFFFFFFU;
  return fail_erase ? HAL_ERROR : HAL_OK;
}
void Error_Handler(void) { test_result = -1; for (;;) {} }

static const Statistics_Day *find_day(uint8_t year, uint8_t month, uint8_t day)
{
  const Statistics_Day *days = Statistics_GetDays();
  for (unsigned i = 0U; i < STATISTICS_DAYS; i++)
    if (days[i].year == year && days[i].month == month && days[i].day == day)
      return &days[i];
  return NULL;
}

static uint16_t test_crc(uint16_t crc, const uint8_t *bytes, uint32_t length)
{
  while (length--)
  {
    crc ^= (uint16_t)*bytes++ << 8U;
    for (uint8_t bit = 0U; bit < 8U; ++bit)
      crc = (crc & 0x8000U) ? (uint16_t)((crc << 1U) ^ 0x1021U) : (uint16_t)(crc << 1U);
  }
  return crc;
}

static void put16(uint8_t *p, uint16_t value)
{
  p[0] = (uint8_t)value;
  p[1] = (uint8_t)(value >> 8U);
}

static void run_v1_migration_tests(void)
{
  uint8_t *page = (uint8_t *)FlashAddr;
  uint8_t metadata[8] = {7U, 0U, 0U, 0U, 26U, 12U, 23U, 9U};
  Statistics_Day old_days[STATISTICS_DAYS] = {{0}};
  Statistics_Day older = {26U, 12U, 22U, STATISTICS_INDOOR_VALID, 0, 0, 0, 0, 23, 21, 48, 41};
  Statistics_Day today = {26U, 12U, 23U, STATISTICS_INDOOR_VALID, 0, 0, 0, 0, 24, 20, 50, 40};
  uint8_t journal[14] = {0};
  RTC_DateTypeDef date = {0};
  RTC_TimeTypeDef time = {0};
  uint16_t crc;
  /* v1 snapshot es az azt koveto orankenti naplobejegyzes. */
  memset((void *)FLASH_BACKUP_ADDR, 0xFF, 2U * FLASH_PAGE_SIZE);
  memset(page, 0xA5, 70U);
  old_days[0] = older;
  put16(page + 70U, 0x5354U);
  put16(page + 72U, 1U);
  memcpy(page + 74U, metadata, sizeof(metadata));
  memcpy(page + 86U, old_days, sizeof(old_days));
  crc = test_crc(0xFFFFU, page, 70U);
  crc = test_crc(crc, metadata, sizeof(metadata));
  crc = test_crc(crc, (const uint8_t *)old_days, sizeof(old_days));
  put16(page + 82U, crc);
  put16(page + 84U, 0xA55AU);
  memcpy(journal, &today, sizeof(today));
  journal[12] = 10U;
  memcpy(page + 458U, journal, sizeof(journal));
  put16(page + 472U, test_crc(0xFFFFU, journal, sizeof(journal)));
  put16(page + 474U, 0xA55AU);
  memcpy(saved_flash, (void *)FLASH_BACKUP_ADDR, sizeof(saved_flash));
  CHECK(Statistics_Init() == HAL_OK);
  CHECK(find_day(26U, 12U, 22U) != NULL && find_day(26U, 12U, 23U)->indoor_low == 20);
  date.Year = 26U; date.Month = 12U; date.Date = 23U; time.Hours = 10U;
  fail_erase = true;
  CHECK(Statistics_Advance(&date, &time) == HAL_ERROR);
  fail_erase = false;
  CHECK(Statistics_Init() == HAL_OK && find_day(26U, 12U, 23U)->indoor_high == 24);
  {
    static const int cuts[] = {1, 35, 45, 100, 200, 300, 390, 410};
    for (unsigned i = 0U; i < sizeof(cuts) / sizeof(cuts[0]); ++i)
    {
      memcpy((void *)FLASH_BACKUP_ADDR, saved_flash, sizeof(saved_flash));
      programs = 0U;
      fail_program = cuts[i];
      CHECK(Statistics_Init() == HAL_OK);
      (void)Statistics_Advance(&date, &time);
      fail_program = 0;
      CHECK(Statistics_Init() == HAL_OK && find_day(26U, 12U, 22U) != NULL &&
            find_day(26U, 12U, 23U)->indoor_low == 20);
    }
  }
  memcpy((void *)FLASH_BACKUP_ADDR, saved_flash, sizeof(saved_flash));
  CHECK(Statistics_Init() == HAL_OK);
  CHECK(Statistics_Advance(&date, &time) == HAL_OK);
  CHECK(FlashRead(FlashAddr + 72U) == 1U && FlashRead(FLASH_BACKUP_ADDR + 72U) == 2U);
  CHECK(Statistics_RecordMachine(19.0f, 60.0f));
  time.Hours = 11U;
  CHECK(Statistics_Advance(&date, &time) == HAL_OK);
  CHECK(Statistics_Init() == HAL_OK);
  CHECK(find_day(26U, 12U, 22U) != NULL && find_day(26U, 12U, 23U)->indoor_low == 20);
  const Statistics_Day *machine = Statistics_GetMachineDays();
  bool found = false;
  for (uint8_t i = 0U; i < STATISTICS_DAYS; ++i)
    if (machine[i].year == 26U && machine[i].month == 12U && machine[i].day == 23U)
      found = (machine[i].valid & STATISTICS_OUTDOOR_VALID) != 0U &&
              machine[i].outdoor_high == 19;
  CHECK(found);
  test_result = 1;
}

static void run_tests(void)
{
  RTC_DateTypeDef date = {0};
  RTC_TimeTypeDef time = {0};
  date.Year = 26U; date.Month = 1U; date.Date = 31U; time.Hours = 10U;
  memset((void *)FLASH_BACKUP_ADDR, 0xFF, 2U * FLASH_PAGE_SIZE);
  *(volatile uint16_t *)FlashAddr = 0x1234U;
  *(volatile uint16_t *)(FlashAddr + 200U) = 0U;
  CHECK(Statistics_Init() == HAL_ERROR);
  CHECK(FlashRead(FlashAddr) == 0x1234U && FlashRead(FlashAddr + 200U) == 0U);
  *(volatile uint16_t *)(FlashAddr + 200U) = 0xFFFFU;
  *(volatile uint16_t *)(FLASH_BACKUP_ADDR + 70U) = 0x5354U;
  *(volatile uint16_t *)(FLASH_BACKUP_ADDR + 72U) = 2U;
  *(volatile uint16_t *)(FLASH_BACKUP_ADDR + 84U) = 0xA55AU;
  CHECK(Statistics_Init() == HAL_ERROR);
  CHECK(FlashRead(FLASH_BACKUP_ADDR + 84U) == 0xA55AU);
  memset((void *)FLASH_BACKUP_ADDR, 0xFF, FLASH_PAGE_SIZE);
  CHECK(Statistics_Init() == HAL_OK);
  CHECK(Statistics_Advance(&date, &time) == HAL_OK);
  CHECK(Statistics_RecordOutdoor(-2.6f, 85.4f));
  CHECK(Statistics_RecordOutdoor(3.2f, 60.7f));
  CHECK(!Statistics_RecordOutdoor(0.0f, 70.0f));
  CHECK(Statistics_RecordIndoor(21.3f, 42.2f));
  CHECK(Statistics_RecordMachine(15.1f, 70.0f));
  CHECK(Statistics_RecordMachine(18.9f, 60.0f));
  CHECK(!Statistics_RecordIndoor(21.3f, 42.2f));
  time.Hours = 11U;
  CHECK(Statistics_Advance(&date, &time) == HAL_OK);
  CHECK(Statistics_Init() == HAL_OK);
  const Statistics_Day *entry = find_day(26U, 1U, 31U);
  CHECK(entry != NULL && entry->outdoor_high == 3 && entry->outdoor_low == -3);
  CHECK(entry->outdoor_humidity_high == 85U && entry->outdoor_humidity_low == 61U);
  CHECK(entry->indoor_high == 21 && entry->indoor_low == 21);
  const Statistics_Day *machine = Statistics_GetMachineDays();
  bool found_machine = false;
  for (unsigned i = 0U; i < STATISTICS_DAYS; ++i)
    if (machine[i].year == 26U && machine[i].month == 1U && machine[i].day == 31U)
    {
      CHECK(machine[i].outdoor_high == 19 && machine[i].outdoor_low == 15 &&
            machine[i].outdoor_humidity_high == 70U && machine[i].outdoor_humidity_low == 60U);
      found_machine = true;
    }
  CHECK(found_machine);
  CHECK(FlashRead(FlashAddr) == 0x1234U && FlashRead(FLASH_BACKUP_ADDR) == 0x1234U);
  memcpy(saved_flash, (void *)FLASH_BACKUP_ADDR, sizeof(saved_flash));
  CHECK(Statistics_RecordIndoor(-50.0f, 42.0f));
  CHECK(Statistics_RecordIndoor(90.0f, 42.0f));
  CHECK(!Statistics_RecordIndoor(-50.1f, 42.0f));
  CHECK(!Statistics_RecordIndoor(90.1f, 42.0f));
  CHECK(!Statistics_RecordOutdoor(-40.1f, 42.0f));
  CHECK(!Statistics_RecordOutdoor(80.1f, 42.0f));
  CHECK(entry->indoor_low == -50 && entry->indoor_high == 90);
  CHECK(Statistics_Init() == HAL_OK);

  time.Hours = 12U;
  for (int cut = 1; cut <= 9; cut++)
  {
    memcpy((void *)FLASH_BACKUP_ADDR, saved_flash, sizeof(saved_flash));
    programs = 0U; fail_program = 0;
    CHECK(Statistics_Init() == HAL_OK);
    Statistics_RecordOutdoor(10.0f, 50.0f);
    fail_program = cut;
    (void)Statistics_Advance(&date, &time);
    fail_program = 0;
    CHECK(Statistics_Init() == HAL_OK);
    entry = find_day(26U, 1U, 31U);
    CHECK(entry != NULL && entry->outdoor_low == -3);
    CHECK(entry->outdoor_high == 3 || entry->outdoor_high == 10);
  }
  memcpy((void *)FLASH_BACKUP_ADDR, saved_flash, sizeof(saved_flash));
  CHECK(Statistics_Init() == HAL_OK);
  date.Month = 2U; date.Date = 1U; time.Hours = 0U;
  fail_erase = true;
  CHECK(Statistics_Advance(&date, &time) == HAL_ERROR);
  fail_erase = false;
  CHECK(Statistics_Init() == HAL_OK && find_day(26U, 1U, 31U) != NULL);

  memcpy((void *)FLASH_BACKUP_ADDR, saved_flash, sizeof(saved_flash));
  CHECK(Statistics_Init() == HAL_OK);
  programs = 0U; corrupt_program = 3;
  CHECK(Statistics_Advance(&date, &time) == HAL_ERROR);
  corrupt_program = 0;
  CHECK(Statistics_Init() == HAL_OK && find_day(26U, 1U, 31U) != NULL);

  unsigned cuts = 0U;
  for (int cut = 1; cut < 300; cut++)
  {
    memcpy((void *)FLASH_BACKUP_ADDR, saved_flash, sizeof(saved_flash));
    programs = 0U; fail_program = 0;
    CHECK(Statistics_Init() == HAL_OK);
    fail_program = cut;
    HAL_StatusTypeDef result = Statistics_Advance(&date, &time);
    fail_program = 0;
    CHECK(Statistics_Init() == HAL_OK);
    entry = find_day(26U, 1U, 31U);
    CHECK(entry != NULL && entry->outdoor_low == -3 && entry->indoor_high == 21);
    if (result == HAL_OK) break;
    cuts++;
  }
  CHECK(cuts > 150U);
  memcpy((void *)FLASH_BACKUP_ADDR, saved_flash, sizeof(saved_flash));
  CHECK(Statistics_Init() == HAL_OK);
  CHECK(Statistics_Advance(&date, &time) == HAL_OK);
  CHECK(FlashRead(FlashAddr) == 0x1234U && FlashRead(FLASH_BACKUP_ADDR) == 0x1234U);
  for (unsigned i = 1U; i <= 28U; i++)
  {
    date.Month = 2U; date.Date = (uint8_t)i; time.Hours = 0U;
    CHECK(Statistics_Advance(&date, &time) == HAL_OK);
    Statistics_RecordOutdoor((float)i, 50.0f);
  }
  for (unsigned i = 1U; i <= 4U; i++)
  {
    date.Month = 3U; date.Date = (uint8_t)i;
    CHECK(Statistics_Advance(&date, &time) == HAL_OK);
    Statistics_RecordOutdoor((float)i, 50.0f);
  }
  time.Hours = 1U;
  CHECK(Statistics_Advance(&date, &time) == HAL_OK);
  CHECK(Statistics_Init() == HAL_OK);
  CHECK(find_day(26U, 2U, 1U) == NULL);
  CHECK(find_day(26U, 2U, 2U) != NULL && find_day(26U, 3U, 4U) != NULL);
  date.Month = 2U; date.Date = 28U;
  CHECK(Statistics_Advance(&date, &time) == HAL_ERROR);
  CHECK(find_day(26U, 3U, 4U) != NULL);
  date.Year = 28U; date.Month = 2U; date.Date = 28U;
  CHECK(Statistics_Advance(&date, &time) == HAL_OK);
  Statistics_RecordIndoor(-1.5f, 35.0f);
  date.Date = 29U;
  CHECK(Statistics_Advance(&date, &time) == HAL_OK);
  CHECK(Statistics_Init() == HAL_OK);
  entry = find_day(28U, 2U, 28U);
  CHECK(entry != NULL && entry->indoor_low == -2 &&
        entry->valid == STATISTICS_INDOOR_VALID);
  date.Date = 30U;
  CHECK(Statistics_Advance(&date, &time) == HAL_ERROR);
  CHECK(find_day(28U, 2U, 28U) != NULL);
  test_result = 1;
}
void test_done(void) { __asm volatile ("bkpt 0"); }
int main(void)
{
  run_tests();
  if (test_result == 1) { test_result = 0; run_v1_migration_tests(); }
  test_done();
  return 0;
}

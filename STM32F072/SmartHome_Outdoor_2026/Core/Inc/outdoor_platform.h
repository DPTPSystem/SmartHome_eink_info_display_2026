#ifndef OUTDOOR_PLATFORM_H
#define OUTDOOR_PLATFORM_H

#include "main.h"

/* Real RTC (LSE, backup domain) and Flash access for the history storage. */
#define HIST_FLASH_BASE 0x0801E000UL

static bool outdoor_rtc_ready;

static uint8_t hist_bcd(uint8_t value) { return (uint8_t)(((value / 10U) << 4U) | (value % 10U)); }
static uint8_t hist_bin(uint8_t value) { return (uint8_t)(((value >> 4U) * 10U) + (value & 0x0FU)); }

/* Starts the RTC from the 32.768 kHz crystal without touching a running calendar. */
static bool outdoor_rtc_init(void)
{
  uint32_t start = HAL_GetTick();
  __HAL_RCC_PWR_CLK_ENABLE();
  HAL_PWR_EnableBkUpAccess();
  RCC->BDCR |= RCC_BDCR_LSEON;
  while ((RCC->BDCR & RCC_BDCR_LSERDY) == 0U)
    if ((HAL_GetTick() - start) > 5000U) return false;
  if ((RCC->BDCR & RCC_BDCR_RTCSEL) == 0U)
    RCC->BDCR |= RCC_BDCR_RTCSEL_0;
  else if ((RCC->BDCR & RCC_BDCR_RTCSEL) != RCC_BDCR_RTCSEL_0)
    return false;
  RCC->BDCR |= RCC_BDCR_RTCEN;
  RTC->ISR &= ~RTC_ISR_RSF;
  start = HAL_GetTick();
  while ((RTC->ISR & RTC_ISR_RSF) == 0U)
    if ((HAL_GetTick() - start) > 1000U) return false;
  return true;
}

static bool hist_rtc_valid(void)
{
  return outdoor_rtc_ready && (RTC->ISR & RTC_ISR_INITS) != 0U;
}

static bool hist_rtc_get(HistDateTime *now)
{
  uint32_t time, date;
  if (!outdoor_rtc_ready) return false;
  time = RTC->TR;
  date = RTC->DR;
  now->hour = hist_bin((uint8_t)(time >> 16U));
  now->minute = hist_bin((uint8_t)(time >> 8U));
  now->second = hist_bin((uint8_t)time);
  now->year = hist_bin((uint8_t)(date >> 16U));
  now->month = hist_bin((uint8_t)((date >> 8U) & 0x1FU));
  now->day = hist_bin((uint8_t)date);
  return machine_date_valid(now->year, now->month, now->day) &&
         now->hour < 24U && now->minute < 60U && now->second < 60U;
}

static bool hist_rtc_set(const HistDateTime *now)
{
  uint32_t start = HAL_GetTick();
  bool ok = true;
  if (!outdoor_rtc_ready || now->year == 0U) return false;
  RTC->WPR = 0xCAU;
  RTC->WPR = 0x53U;
  RTC->ISR |= RTC_ISR_INIT;
  while ((RTC->ISR & RTC_ISR_INITF) == 0U)
    if ((HAL_GetTick() - start) > 1000U)
    {
      ok = false;
      break;
    }
  if (ok)
  {
    RTC->CR &= ~RTC_CR_FMT;
    RTC->TR = ((uint32_t)hist_bcd(now->hour) << 16U) | ((uint32_t)hist_bcd(now->minute) << 8U) |
              hist_bcd(now->second);
    RTC->DR = ((uint32_t)hist_bcd(now->year) << 16U) | (1UL << 13U) |
              ((uint32_t)hist_bcd(now->month) << 8U) | hist_bcd(now->day);
  }
  RTC->ISR &= ~RTC_ISR_INIT;
  RTC->WPR = 0xFFU;
  return ok;
}

static const uint8_t *hist_page(uint8_t page)
{
  return (const uint8_t *)(HIST_FLASH_BASE + (uint32_t)page * HIST_PAGE_SIZE);
}

static bool hist_erase(uint8_t page)
{
  FLASH_EraseInitTypeDef erase = {0};
  uint32_t error = 0U;
  bool ok;
  if (HAL_FLASH_Unlock() != HAL_OK) return false;
  erase.TypeErase = FLASH_TYPEERASE_PAGES;
  erase.PageAddress = HIST_FLASH_BASE + (uint32_t)page * HIST_PAGE_SIZE;
  erase.NbPages = 1U;
  ok = HAL_FLASHEx_Erase(&erase, &error) == HAL_OK;
  ok = (HAL_FLASH_Lock() == HAL_OK) && ok;
  return ok;
}

static bool hist_write(uint8_t page, uint16_t offset, const uint8_t *data, uint16_t length)
{
  uint32_t address = HIST_FLASH_BASE + (uint32_t)page * HIST_PAGE_SIZE + offset;
  bool ok = true;
  if (HAL_FLASH_Unlock() != HAL_OK) return false;
  for (uint16_t i = 0U; i < length && ok; i = (uint16_t)(i + 2U))
  {
    uint16_t value = (uint16_t)(data[i] | ((uint16_t)data[i + 1U] << 8U));
    if (*(const volatile uint16_t *)(address + i) != 0xFFFFU) ok = false;
    else if (value != 0xFFFFU)
      ok = HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, address + i, value) == HAL_OK;
  }
  ok = (HAL_FLASH_Lock() == HAL_OK) && ok;
  return ok && memcmp((const void *)address, data, length) == 0;
}

#endif

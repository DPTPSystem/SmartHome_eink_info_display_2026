/**
 * DPTP System - STM32 flash kezelese
 * Date 2023-03-24 Erdliget
 * Email: don_peter@freemail.hu
 * STM32F072 Flash, iras, olvasas
 */

#include "flash.h"
#include <stdbool.h>

#define FLASH_DAY_WORDS 5U
#define FLASH_DAY_BYTES (FLASH_DAY_WORDS * sizeof(uint16_t))

_Static_assert(FLASH_PAGE_SIZE == 0x800U, "Unexpected flash page size");
_Static_assert(FlashAddr == FLASH_BANK1_END + 1U - FLASH_PAGE_SIZE,
               "Data address must be the last flash page");
_Static_assert(FLASH_DATA_DAYS * FLASH_DAY_BYTES <= FLASH_PAGE_SIZE,
               "Weekly data does not fit in the flash page");

static bool flash_address_valid(uint32_t address)
{
  return (address >= FLASH_HEATING_ADDR) && (address <= FLASH_BANK1_END - 1U) &&
         ((address & 1U) == 0U);
}

HAL_StatusTypeDef FlashErase(void)
{
  return FlashErasePage(FlashAddr);
}

HAL_StatusTypeDef FlashErasePage(uint32_t address)
{
  FLASH_EraseInitTypeDef erase = {0};
  uint32_t page_error = 0U;
  HAL_StatusTypeDef status;
  HAL_StatusTypeDef lock_status;

  if ((address != FlashAddr) && (address != FLASH_BACKUP_ADDR) && (address != FLASH_HEATING_ADDR))
  {
    return HAL_ERROR;
  }
  status = HAL_FLASH_Unlock();
  if (status != HAL_OK)
  {
    return status;
  }
  erase.TypeErase = FLASH_TYPEERASE_PAGES;
  erase.PageAddress = address;
  erase.NbPages = 1U;
  status = HAL_FLASHEx_Erase(&erase, &page_error);
  lock_status = HAL_FLASH_Lock();
  return (status == HAL_OK) ? lock_status : status;
}

HAL_StatusTypeDef FlashWrite(uint32_t Addr, uint16_t Data)
{
  HAL_StatusTypeDef status;
  HAL_StatusTypeDef lock_status;

  if (!flash_address_valid(Addr) || (FlashRead(Addr) != 0xFFFFU))
  {
    return HAL_ERROR;
  }
  if (Data == 0xFFFFU)
  {
    return HAL_OK;
  }
  status = HAL_FLASH_Unlock();
  if (status != HAL_OK)
  {
    return status;
  }
  status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, Addr, Data);
  lock_status = HAL_FLASH_Lock();
  return (status == HAL_OK) ? lock_status : status;
}

HAL_StatusTypeDef FlashWriteBlock(uint32_t address, const uint8_t *data, uint16_t length)
{
  if (data == NULL || (length & 1U) != 0U)
  {
    return HAL_ERROR;
  }
  for (uint16_t i = 0U; i < length; i += 2U)
  {
    uint16_t value = (uint16_t)(data[i] | ((uint16_t)data[i + 1U] << 8U));
    HAL_StatusTypeDef status = FlashWrite(address + i, value);
    if (status != HAL_OK)
    {
      return status;
    }
  }
  return HAL_OK;
}

uint16_t FlashRead(uint32_t Addr)
{
  if (!flash_address_valid(Addr))
  {
    Error_Handler();
    return 0U;
  }
  return *(const volatile uint16_t *)Addr;
}

void FlashReadDatas(uint8_t adat[][FLASH_DATA_VALUES_PER_DAY])
{
  if (adat == NULL)
  {
    Error_Handler();
    return;
  }

  for (uint32_t day = 0U; day < FLASH_DATA_DAYS; day++)
  {
    uint32_t address = FlashAddr + day * FLASH_DAY_BYTES;
    uint16_t date = FlashRead(address);

    if (date == 0xFFFFU)
    {
      for (uint32_t index = 0U; index < FLASH_DATA_VALUES_PER_DAY; index++)
      {
        adat[day][index] = 0U;
      }
      continue;
    }

    adat[day][0] = (uint8_t)date;
    for (uint32_t pair = 0U; pair < FLASH_DAY_WORDS - 1U; pair++)
    {
      uint16_t value = FlashRead(address + (pair + 1U) * sizeof(uint16_t));
      adat[day][pair * 2U + 1U] = (uint8_t)(value >> 8U);
      adat[day][pair * 2U + 2U] = (uint8_t)value;
    }
  }
}

HAL_StatusTypeDef FlashWriteDatas(uint8_t adat[][FLASH_DATA_VALUES_PER_DAY])
{
  if (adat == NULL)
  {
    return HAL_ERROR;
  }

  for (uint32_t offset = 0U; offset < FLASH_DATA_DAYS * FLASH_DAY_BYTES;
       offset += sizeof(uint16_t))
  {
    if (FlashRead(FlashAddr + offset) != 0xFFFFU)
    {
      return HAL_ERROR;
    }
  }

  for (uint32_t day = 0U; day < FLASH_DATA_DAYS; day++)
  {
    uint32_t address = FlashAddr + day * FLASH_DAY_BYTES;
    HAL_StatusTypeDef status = FlashWrite(address, adat[day][0]);
    if (status != HAL_OK)
    {
      return status;
    }
    for (uint32_t pair = 0U; pair < FLASH_DAY_WORDS - 1U; pair++)
    {
      uint16_t value = (uint16_t)((uint16_t)adat[day][pair * 2U + 1U] << 8U) |
                       adat[day][pair * 2U + 2U];
      status = FlashWrite(address + (pair + 1U) * sizeof(uint16_t), value);
      if (status != HAL_OK)
      {
        return status;
      }
    }
  }
  return HAL_OK;
}

/**
 * DPTP System - STM32 flash kezelese
 * Date 2023-03-24 Erdliget
 * Email: don_peter@freemail.hu
 * STM32F072 Flash, iras, olvasas
 */

#include "flash.h"

//void FlashErase(void)
//{
//	HAL_FLASH_Unlock();
//	FLASH_PageErase(FlashAddr);
//	HAL_FLASH_Lock();
//}

void FlashErase(void)
{
    FLASH_EraseInitTypeDef EraseInit;
    uint32_t PageError = 0;

    HAL_FLASH_Unlock();

    EraseInit.TypeErase = FLASH_TYPEERASE_PAGES;
    EraseInit.PageAddress = FlashAddr;
    EraseInit.NbPages = 1;

    HAL_StatusTypeDef status =
        HAL_FLASHEx_Erase(&EraseInit, &PageError);

    HAL_FLASH_Lock();
}

void FlashWrite(uint32_t Addr, uint32_t Data)
{
	HAL_FLASH_Unlock();
	HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD, Addr, Data);
	HAL_FLASH_Lock();
}

uint16_t FlashRead(uint32_t Addr)
{
	uint16_t Data = 0;
	Data = *(uint16_t *)Addr;
	return Data;
}

void FlashReadDatas(uint8_t adat[][9])
{
	uint16_t CDS[35] = {0};
	uint16_t FlashTemp = 0;

	for(int i=0; i<35; i++)
	{
		CDS[i] = FlashRead(FlashAddr+(i*2));
		if(CDS[i]==0xFFFF)
			CDS[i] = 0;
	}
	// Be kell tolteni a 7 napot, vagy amiennyit talal a rendszer
	for(int i=0; i<7; i++)
	{
		adat[i][0] = (uint8_t)CDS[(i*5)];

		// Kulso
		FlashTemp = CDS[(i*5)+1];
		adat[i][1] = (uint8_t)(FlashTemp>>8);
		adat[i][2] = (uint8_t)FlashTemp;
		FlashTemp = CDS[(i*5)+2];
		adat[i][3] = (uint8_t)(FlashTemp>>8);
		adat[i][4] = (uint8_t)FlashTemp;

		// Belso
		FlashTemp = CDS[(i*5)+3];
		adat[i][5] = (uint8_t)FlashTemp>>8;
		adat[i][6] = (uint8_t)FlashTemp;
		FlashTemp = CDS[(i*5)+4];
		adat[i][7] = (uint8_t)FlashTemp>>8;
		adat[i][8] = (uint8_t)FlashTemp;
	}
}

// STM32F072 Flash iras
void FWrite(uint32_t Addr, uint16_t Data)
{
	HAL_FLASH_Unlock();

	// TTorleshez
	//FLASH->CR |= FLASH_CR_PER; /* (1) */
	//FLASH->AR = Addr; /* (127) */
	//FLASH->CR |= FLASH_CR_STRT; /* (3) */

	while ((FLASH->SR & FLASH_SR_BSY) != 0) /* (4) */
	{/* For robust implementation, add here time-out management */}

	if ((FLASH->SR & FLASH_SR_EOP) != 0) /* (5) */
	{
		FLASH->SR |= FLASH_SR_EOP; /* (6)*/
	}
	else
	{/* Manage the error cases */}

	FLASH->CR &= ~FLASH_CR_PER; /* (7) */
	HAL_FLASH_Program(TYPEPROGRAM_HALFWORD, Addr, Data);
	HAL_FLASH_Lock();
}

void FlashWriteDatas(uint8_t adat[][9])
{
	uint16_t CDS[35] = {0};
	uint32_t Addr = 0;

	for(int i=0; i<7; i++)
	{
		CDS[(i*5)] = (uint8_t)adat[i][0];

		CDS[(i*5)+1] = (uint16_t)adat[i][1]<<8;
		CDS[(i*5)+1] |= (uint8_t)adat[i][2];

		CDS[(i*5)+2] = (uint16_t)adat[i][3]<<8;
		CDS[(i*5)+2] |= (uint8_t)adat[i][4];

		CDS[(i*5)+3] = (uint16_t)adat[i][5]<<8;
		CDS[(i*5)+3] |= (uint8_t)adat[i][6];

		CDS[(i*5)+4] = (uint16_t)adat[i][7]<<8;
		CDS[(i*5)+4] |= (uint8_t)adat[i][8];
	}

	for(int i=0; i<7; i++)
	{
		FWrite(FlashAddr+Addr, CDS[(i*5)]);
		Addr+=2;
		FWrite(FlashAddr+Addr, CDS[(i*5)+1]);
		Addr+=2;
		FWrite(FlashAddr+Addr, CDS[(i*5)+2]);
		Addr+=2;
		FWrite(FlashAddr+Addr, CDS[(i*5)+3]);
		Addr+=2;
		FWrite(FlashAddr+Addr, CDS[(i*5)+4]);
		Addr+=2;
	}
}




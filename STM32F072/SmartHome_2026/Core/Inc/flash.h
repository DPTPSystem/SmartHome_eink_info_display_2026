#ifndef FLASH_H
#define FLASH_H

#include "main.h"

/* Az utolso harom 2 KB-os lap: 0x0801E800-0x0801FFFF (a legalso a futesoptimalizalone). */
#define FlashAddr 0x0801F800U
#define FLASH_BACKUP_ADDR (FlashAddr - FLASH_PAGE_SIZE)
/* Futesoptimalizalo adatlap (Release): a statisztikai lapok elott. */
#define FLASH_HEATING_ADDR (FLASH_BACKUP_ADDR - FLASH_PAGE_SIZE)
#define FLASH_DATA_DAYS 7U
#define FLASH_DATA_VALUES_PER_DAY 9U

/*
 * Egy nap 10 bajt, a kovetkezo nap a FlashAddr+10 cimen kezdodik:
 * +0: datum napja (2 bajt)
 * +2: kulso legmagasabb, legalacsonyabb homerseklet (1-1 bajt)
 * +4: kulso legmagasabb, legalacsonyabb paratartalom (1-1 bajt)
 * +6: belso legmagasabb, legalacsonyabb homerseklet (1-1 bajt)
 * +8: belso legmagasabb, legalacsonyabb paratartalom (1-1 bajt)
 * A parok elso erteke a 16 bites szo felso bajtja.
 * A het nap 70 bajtot foglal; torolt datum (0xFFFF) ures napot jelol.
 */

/* Iras elott a celteruletnek toroltnek kell lennie; a torles az egesz lapot erinti. */
HAL_StatusTypeDef FlashWrite(uint32_t Addr, uint16_t Data);
uint16_t FlashRead(uint32_t Addr);
HAL_StatusTypeDef FlashErase(void);
HAL_StatusTypeDef FlashErasePage(uint32_t address);
HAL_StatusTypeDef FlashWriteBlock(uint32_t address, const uint8_t *data, uint16_t length);
void FlashReadDatas(uint8_t adat[][FLASH_DATA_VALUES_PER_DAY]);
HAL_StatusTypeDef FlashWriteDatas(uint8_t adat[][FLASH_DATA_VALUES_PER_DAY]);

#endif

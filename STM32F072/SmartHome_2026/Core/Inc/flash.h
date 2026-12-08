#ifndef FLASH_H
#define FLASH_H

#include "main.h"

/*Flash Base address
0x8000000
0x8004000
0x8008000
0x800C000
0x8010000
0x8014000
0x8018000
0x801C000*/
#define FlashAddr	0x801F800						// 2Kbyte (127. page)
// Maximum			0x0800
/**************************************************
 * Flash memoria terkep
 * Sajat adatok
 * FlashAddr	= hanyadika	( 2 byte )
 * FlashAddr+2	= legmagasabb ho, legalacsonyabb ho (kulso) ( 2 byte )
 * FlashAddr+4	= legmagasabb Para, legalacsonyabb Para (kulso) ( 2 byte )
 * FlashAddr+6	= legmagasabb ho, legalacsonyabb ho (belso) ( 2 byte )
 * FlashAddr+8	= legmagasabb Para, legalacsonyabb Para (belso) ( 2 byte )
 * ...stb
 */

void FlashWrite(uint32_t Addr, uint32_t Data);
uint16_t FlashRead(uint32_t Addr);
void FlashErase(void);
void FlashReadDatas(uint8_t adat[][9]);
void FlashWriteDatas(uint8_t adat[][9]);

#endif

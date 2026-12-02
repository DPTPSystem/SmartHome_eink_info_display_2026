#ifndef EPD_UC8179_FONT_5X7_H
#define EPD_UC8179_FONT_5X7_H

#include <stdbool.h>
#include <stdint.h>

bool EPD_UC8179_Font5x7_IsSupported(uint32_t codepoint);
uint8_t EPD_UC8179_Font5x7_GetRow(uint32_t codepoint, uint8_t row);

#endif

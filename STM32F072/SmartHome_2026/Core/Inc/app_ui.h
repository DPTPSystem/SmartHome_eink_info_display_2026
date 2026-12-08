#ifndef APP_UI_H
#define APP_UI_H

#include "epd_uc8179.h"
#include "gt911.h"
#include "stm32f0xx_hal.h"

EPD_UC8179_Status AppUI_Init(EPD_UC8179 *display, RTC_HandleTypeDef *rtc);
void AppUI_SetIndoor(bool valid, float temperature, float humidity);
void AppUI_SetOutdoor(bool valid, float temperature, float humidity, float voltage);
EPD_UC8179_Status AppUI_SetFloor(uint8_t index, bool valid, float temperature);
EPD_UC8179_Status AppUI_ProcessTouchFrame(
    uint8_t point_count,
    const GT911_TouchPoint points[GT911_MAX_TOUCHES]);
EPD_UC8179_Status AppUI_Update(void);

#endif

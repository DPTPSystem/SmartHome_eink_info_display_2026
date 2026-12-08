#ifndef APP_UI_H
#define APP_UI_H

#include "epd_uc8179.h"
#include "gt911.h"
#include "stm32f0xx_hal.h"

EPD_UC8179_Status AppUI_Init(EPD_UC8179 *display, RTC_HandleTypeDef *rtc);
EPD_UC8179_Status AppUI_ProcessTouchFrame(
    uint8_t point_count,
    const GT911_TouchPoint points[GT911_MAX_TOUCHES]);
EPD_UC8179_Status AppUI_Update(void);

#endif

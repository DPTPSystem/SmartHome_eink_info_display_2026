#ifndef APP_UI_H
#define APP_UI_H

#include "epd_uc8179.h"
#include "gt911.h"
#include "stm32f0xx_hal.h"
#include "statistics_config.h"
#include "statistics.h"

#define APP_UI_FLOOR_SENSOR_MAX 8U

typedef enum
{
  APP_UI_STATISTICS_OFF = STATISTICS_OFF,
  APP_UI_STATISTICS_DEMO = STATISTICS_DEMO,
  APP_UI_STATISTICS_LIVE = STATISTICS_LIVE
} AppUI_StatisticsMode;

typedef enum
{
  APP_UI_ERROR_NRF_INIT = 0,
  APP_UI_ERROR_NRF_TX,
  APP_UI_ERROR_NRF_RX,
  APP_UI_ERROR_NRF_LISTEN,
  APP_UI_ERROR_TOUCH_INIT,
  APP_UI_ERROR_TOUCH_READ,
  APP_UI_ERROR_AM2320,
  APP_UI_ERROR_DS18B20,
  APP_UI_ERROR_STATISTICS,
  APP_UI_ERROR_COUNT
} AppUI_PeripheralError;

EPD_UC8179_Status AppUI_Init(EPD_UC8179 *display, RTC_HandleTypeDef *rtc);
void AppUI_SetPeripheralError(AppUI_PeripheralError error, bool active);
void AppUI_SetIndoor(bool valid, float temperature, float humidity);
void AppUI_SetOutdoor(bool valid, float temperature, float humidity, float voltage);
void AppUI_SetMachine(bool am_valid, float temperature, float humidity, float voltage,
                      const bool sensor_valid[4], const float sensor_temperature[4]);
void AppUI_StatisticsChanged(void);
void AppUI_SetStatisticsSources(const StatisticsHxDay *hx, const Statistics_Day *machine);
AppUI_StatisticsMode AppUI_GetStatisticsMode(void);
bool AppUI_IsLedEnabled(void);
uint8_t AppUI_GetFloorSensorCount(void);
#ifndef DEBUG
bool AppUI_TakeMachineControl(uint8_t *operation, uint8_t *interval, uint8_t *sensors);
void AppUI_SetMachineControlResult(bool valid, uint8_t interval, uint8_t sensors);
#endif
EPD_UC8179_Status AppUI_SetFloor(uint8_t index, bool valid, float temperature);
EPD_UC8179_Status AppUI_ProcessTouchFrame(
    uint8_t point_count,
    const GT911_TouchPoint points[GT911_MAX_TOUCHES]);
EPD_UC8179_Status AppUI_Update(void);

#endif

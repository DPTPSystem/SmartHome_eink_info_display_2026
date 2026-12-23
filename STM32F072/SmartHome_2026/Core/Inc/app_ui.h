#ifndef APP_UI_H
#define APP_UI_H

#include "epd_uc8179.h"
#include "gt911.h"
#include "stm32f0xx_hal.h"
#include "statistics_config.h"
#include "statistics.h"
#ifndef DEBUG
#include "heating_optimizer.h"
#endif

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
  APP_UI_ERROR_RTC,
  APP_UI_ERROR_COUNT
} AppUI_PeripheralError;

EPD_UC8179_Status AppUI_Init(EPD_UC8179 *display, RTC_HandleTypeDef *rtc);
void AppUI_SetPeripheralError(AppUI_PeripheralError error, bool active);
void AppUI_SetIndoor(bool valid, float temperature, float humidity);
void AppUI_SetOutdoor(bool valid, float temperature, float humidity, float voltage);
void AppUI_SetMachine(bool am_valid, float temperature, float humidity, float voltage,
                      const bool sensor_valid[4], const float sensor_temperature[4]);
void AppUI_RecordMachineReception(void);
void AppUI_StatisticsChanged(void);
void AppUI_SetStatisticsSources(const StatisticsHxDay *hx, const Statistics_Day *machine);
AppUI_StatisticsMode AppUI_GetStatisticsMode(void);
bool AppUI_IsLedEnabled(void);
uint8_t AppUI_GetFloorSensorCount(void);
void AppUI_SetIndoorOffset(int16_t offset);
bool AppUI_TakeIndoorOffset(int16_t *offset);
#ifndef DEBUG
bool AppUI_TakeMachineControl(uint8_t *operation, uint8_t *interval, uint8_t *sensors);
void AppUI_SetMachineControlResult(bool valid, uint8_t interval, uint8_t sensors);

#define APP_UI_HEATING_SET_TARGET  1U
#define APP_UI_HEATING_SET_ENABLED 2U
#define APP_UI_HEATING_CLEAR       3U
#define APP_UI_HEATING_SET_SUPPLY  4U

typedef struct
{
  bool enabled;
  bool recommendation;
  uint8_t recommended_c;
  uint8_t current_c;
  uint8_t confidence;
  uint16_t valid_hours;
  int16_t target;
  uint8_t supply_setpoint_c;
  const char *reason;
  HoDefrostState defrost_state;
} AppUI_HeatingView;

void AppUI_SetHeating(const AppUI_HeatingView *view);
bool AppUI_TakeHeatingAction(uint8_t *action, int16_t *value);
#endif
EPD_UC8179_Status AppUI_SetFloor(uint8_t index, bool valid, float temperature);
EPD_UC8179_Status AppUI_ProcessTouchFrame(
    uint8_t point_count,
    const GT911_TouchPoint points[GT911_MAX_TOUCHES]);
EPD_UC8179_Status AppUI_Update(void);

#endif

#ifndef STATISTICS_H
#define STATISTICS_H

#include "stm32f0xx_hal.h"
#include <stdbool.h>

#define STATISTICS_DAYS 31U
#define STATISTICS_OUTDOOR_VALID 0x01U
#define STATISTICS_INDOOR_VALID 0x02U

/* Homerseklet es paratartalom egesz ertek; az ev 2000-tol szamit. */
typedef struct
{
  uint8_t year, month, day, valid;
  int8_t outdoor_high, outdoor_low;
  uint8_t outdoor_humidity_high, outdoor_humidity_low;
  int8_t indoor_high, indoor_low;
  uint8_t indoor_humidity_high, indoor_humidity_low;
} Statistics_Day;

/* Kulteri hocserelo napi atlag tizedfokban; a mask also 4 bitje a ervenyes
 * csatornakat jelzi, a 0x10 bit azt, hogy a nap le volt kerdezve. */
#define STATISTICS_HX_CHANNELS 4U
#define STATISTICS_HX_KNOWN 0x10U
typedef struct
{
  uint8_t year, month, day, mask;
  int16_t average[STATISTICS_HX_CHANNELS];
} StatisticsHxDay;

HAL_StatusTypeDef Statistics_Init(void);
HAL_StatusTypeDef Statistics_Advance(const RTC_DateTypeDef *date,
                                     const RTC_TimeTypeDef *time);
bool Statistics_RecordIndoor(float temperature, float humidity);
bool Statistics_RecordOutdoor(float temperature, float humidity);
bool Statistics_RecordMachine(float temperature, float humidity);
const Statistics_Day *Statistics_GetMachineDays(void);
/* A bejegyzesek gyuruben vannak, nem datum szerint rendezve. */
const Statistics_Day *Statistics_GetDays(void);

#endif

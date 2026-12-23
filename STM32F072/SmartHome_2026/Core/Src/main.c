/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
  /* GT911 touch , pin out, STM32_T01-es adapter
  *  STM32F072B-DISCO
  *  +-------------------+-------------------+---------------------------|
  *  | STM32_T01         | GT911 Touch       | STM32F072B                |
  *  +-------------------+-------------------+---------------------------|
  *  | PIN8              | GND               | GND                       |
  *  | PIN7              | PB14 - INT        | PA12 - INT                |
  *  | PIN6              | PB12 - RST        | PA15 - RST                |
  *  | PIN5              | PB10 - SDA i2c    | PB7  - SDA i2c1           |
  *  | PIN4              | PE10 - SCL i2c    | PB6  - SCK i2c1           |
  *  | PIN3              | PE8  - IO,not used+---------------------------|
  *  | PIN2              | PB1  - IO,not used|
  *  | PIN1              | PC5  - IO,not used|
  *  +-------------------+-------------------+

  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "epd_uc8179.h"
#include "epd_uc8179_port_stm32f0.h"
#include "gt911.h"
#include "am2320.h"
#include "ds18b20.h"
#include "nRF24L01.h"
#include "machine_packet.h"
#include "machine_control.h"
#include "heating_optimizer.h"
#ifndef DEBUG
#include "history_client.h"
#include "machine_stats.h"
#endif
#include <string.h>
#include "app_ui.h"
#include "flash.h"
#include "statistics.h"
#include "statistics_config.h"

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* nRF24L01 nyugtazas */
#define NRF_ACK_INTERVAL_MS 100U
#define NRF_ACK_WINDOW_MS 1800U
#define PERIPHERAL_RETRY_MS 5000U
#define MACHINE_COMMAND_INTERVAL_MS 500U
#define MACHINE_COMMAND_TIMEOUT_MS 60000U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
I2C_HandleTypeDef hi2c1;

RTC_HandleTypeDef hrtc;

SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi2;

/* USER CODE BEGIN PV */
/* E-papir kijelzo es GT911 erintopanel */
static EPD_UC8179 epd_display;
static GT911_Device touch_panel;
static bool statistics_ready;
static bool statistics_retry_pending;
static uint32_t statistics_last_retry;
static HeatingOptimizer heating;
static uint8_t heating_blob[HO_BLOB_MAX];
#ifndef DEBUG
static HistoryClient history_client;
static MachineStats machine_stats;
static bool heating_sequence_valid;
static uint8_t heating_sequence;

static bool heating_new_packet(uint8_t sequence)
{
  if (heating_sequence_valid && heating_sequence == sequence) return false;
  heating_sequence_valid = true;
  heating_sequence = sequence;
  return true;
}

static bool heating_now(HoTime *t)
{
  RTC_TimeTypeDef time = {0};
  RTC_DateTypeDef date = {0};
  if (HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN) != HAL_OK ||
      HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN) != HAL_OK)
    return false;
  t->year = date.Year;
  t->month = date.Month;
  t->day = date.Date;
  t->hour = time.Hours;
  t->minute = time.Minutes;
  return true;
}

static void heating_publish(void)
{
  HeatingOptimizerResult result;
  AppUI_HeatingView view;
  ho_result(&heating, &result);
  view.enabled = heating.enabled != 0U;
  view.recommendation = result.recommendation_available;
  view.recommended_c = (uint8_t)result.recommended_supply_c;
  view.current_c = (uint8_t)result.current_supply_c;
  view.confidence = result.confidence;
  view.valid_hours = result.valid_hours;
  view.target = heating.target;
  view.supply_setpoint_c = heating.supply_setpoint_c;
  view.reason = ho_reason_text(result.reason);
  view.defrost_state = result.defrost_state;
  AppUI_SetHeating(&view);
}

static int16_t heating_tenths(float value)
{
  return (int16_t)(value * 10.0f + (value >= 0.0f ? 0.5f : -0.5f));
}
#endif

static void heating_save(void)
{
  uint16_t length = ho_serialize(&heating, heating_blob);
  if (FlashErasePage(FLASH_HEATING_ADDR) != HAL_OK ||
      FlashWriteBlock(FLASH_HEATING_ADDR, heating_blob, length) != HAL_OK)
  {
    Error_Handler();
  }
  heating.save_needed = false;
}

/* nRF24L01 kulso allomas */
uint8_t RxData[RF_PAYLOAD];
uint8_t TxData[RF_PAYLOAD];
static uint8_t outdoor_data[RF_PAYLOAD];
_Static_assert(MACHINE_PACKET_SIZE == RF_PAYLOAD, "Radio payload size mismatch");

// Nap(datum), kulso legmagasabb ho, kulso legalacsonyabb ho, kulso lemgasabb para, kulso legalacsonyabb para
// belso legmagasabb ho, belso legalacsonyabb ho, belso lemgasabb para, belso legalacsonyabb para
uint8_t LastWeekData[FLASH_DATA_DAYS][FLASH_DATA_VALUES_PER_DAY] = {0};
/*{	// 63byte
		{27, 8, 5, 56, 62},
		{21, 7, 2, 45, 80},
		{22, 9, 5, 50, 75},
		{23, 25, 10, 65, 65},
		{24, 26, 16, 45, 56},
		{25, 18, 11, 58, 59},
		{26, 21, 11, 30, 68}
};*/	// 7 nap, legalacsonyabb es legmagasabb homerseklete
uint8_t NewnRFData = 0;	// Ha erkezik uj kulso adat
uint8_t LowTemp = 50, HighTemp = 0;		// Kulso
uint8_t LowHum = 99, HighHum = 0;		  // Kulso
uint8_t BLowTemp = 50, BHighTemp = 0;	// Belso
uint8_t BLowHum = 99, BHighHum = 0;		// Belso

// Complete data storage, max 2048 byte, (127. page)

uint8_t SaveFlag = 1;
uint8_t StatRefressh = 1;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_SPI1_Init(void);
static void MX_RTC_Init(void);
static void MX_I2C1_Init(void);
static void MX_SPI2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* RTC naptar megoerzese az orajelforras valtasa elott */
static bool is_valid_rtc_calendar(const RTC_TimeTypeDef *time,
                                  const RTC_DateTypeDef *date)
{
  return (time->Hours <= 23U) && (time->Minutes <= 59U) &&
         (date->Year <= 99U) && (date->Month >= 1U) && (date->Month <= 12U) &&
         (date->Date >= 1U) && (date->Date <= 31U) &&
         (date->WeekDay >= RTC_WEEKDAY_MONDAY) &&
         (date->WeekDay <= RTC_WEEKDAY_SUNDAY);
}

static bool capture_existing_rtc(RTC_TimeTypeDef *time, RTC_DateTypeDef *date)
{
  if (__HAL_RCC_GET_RTC_SOURCE() != RCC_RTCCLKSOURCE_LSI)
  {
    return false;
  }

  hrtc.Instance = RTC;
  if (HAL_RTC_GetTime(&hrtc, time, RTC_FORMAT_BIN) != HAL_OK)
  {
    return false;
  }
  if (HAL_RTC_GetDate(&hrtc, date, RTC_FORMAT_BIN) != HAL_OK)
  {
    return false;
  }

  return is_valid_rtc_calendar(time, date);
}

/* nRF24L01 kulso allomas adatainak dekodolasa */
static bool decode_outdoor_packet(const uint8_t *data, float *temperature,
                                  float *humidity, float *voltage)
{
  uint16_t raw_humidity = (uint16_t)(((uint16_t)data[0] << 8U) | data[1]);
  uint16_t raw_temperature = (uint16_t)(((uint16_t)data[2] << 8U) | data[3]);
  uint16_t hundredths = (uint16_t)(((uint16_t)data[7] << 8U) | data[8]);
  int16_t temperature_tenths = (int16_t)(raw_temperature & 0x7FFFU);
  if ((raw_temperature & 0x8000U) != 0U)
  {
    temperature_tenths = (int16_t)-temperature_tenths;
  }
  if ((raw_humidity > 1000U) || (temperature_tenths < -400) ||
      (temperature_tenths > 800) || (data[6] > 9U) || (hundredths > 99U))
  {
    return false;
  }
  *temperature = (float)temperature_tenths / 10.0f;
  *humidity = (float)raw_humidity / 10.0f;
  *voltage = (float)data[6] + (float)hundredths / 100.0f;
  return true;
}

static bool update_statistics_clock(const RTC_DateTypeDef *date,
                                    const RTC_TimeTypeDef *time)
{
  HAL_StatusTypeDef status;
  uint32_t now = HAL_GetTick();
  if (AppUI_GetStatisticsMode() != APP_UI_STATISTICS_LIVE) return false;
  if (statistics_retry_pending &&
      ((now - statistics_last_retry) < PERIPHERAL_RETRY_MS))
  {
    AppUI_SetPeripheralError(APP_UI_ERROR_STATISTICS, true);
    return false;
  }
  if (!statistics_ready)
  {
    status = Statistics_Init();
    if (status != HAL_OK)
    {
      statistics_retry_pending = true;
      statistics_last_retry = HAL_GetTick();
      AppUI_SetPeripheralError(APP_UI_ERROR_STATISTICS, true);
      return false;
    }
    statistics_ready = true;
    if (FlashRead(FlashAddr) != 0xFFFFU)
    {
      FlashReadDatas(LastWeekData);
    }
    AppUI_StatisticsChanged();
  }
  status = Statistics_Advance(date, time);
  statistics_retry_pending = (status != HAL_OK);
  if (statistics_retry_pending)
  {
    statistics_last_retry = HAL_GetTick();
  }
  AppUI_SetPeripheralError(APP_UI_ERROR_STATISTICS, status != HAL_OK);
  return status == HAL_OK;
}

static void set_heartbeat_led_enabled(bool enabled)
{
  GPIO_InitTypeDef gpio = {0};
  gpio.Pin = LED_Pin;
  gpio.Mode = enabled ? GPIO_MODE_OUTPUT_PP : GPIO_MODE_ANALOG;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  if (enabled) HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);
  HAL_GPIO_Init(LED_GPIO_Port, &gpio);
}

/* DS18B20 padloszenzorok */
static const struct
{
  GPIO_TypeDef *port;
  uint16_t pin;
} floor_sensors[] =
{
  {ds18b20_1_GPIO_Port, ds18b20_1_Pin},
  {ds18b20_2_GPIO_Port, ds18b20_2_Pin},
  {ds18b20_3_GPIO_Port, ds18b20_3_Pin},
  {ds18b20_4_GPIO_Port, ds18b20_4_Pin},
  {ds18b20_5_GPIO_Port, ds18b20_5_Pin},
  {ds18b20_6_GPIO_Port, ds18b20_6_Pin},
  {ds18b20_7_GPIO_Port, ds18b20_7_Pin},
  {ds18b20_8_GPIO_Port, ds18b20_8_Pin}
};
static uint8_t floor_started;
static uint8_t floor_configured_count = APP_UI_FLOOR_SENSOR_MAX;
static uint32_t floor_conversion_start;
static bool floor_conversion_pending;

static void start_floor_sensors(void)
{
  floor_started = 0U;
  floor_conversion_pending = false;
  for (uint8_t index = 0U; index < floor_configured_count; index++)
  {
    uint8_t bit = (uint8_t)(1U << index);
    if (DS18B20_StartConversion(floor_sensors[index].port, floor_sensors[index].pin))
    {
      floor_started |= bit;
    }
  }
  if (floor_configured_count == 0U) return;
  floor_conversion_start = HAL_GetTick();
  floor_conversion_pending = true;
}

static void poll_floor_sensors(void)
{
  bool sensor_error = false;
  uint8_t count = AppUI_GetFloorSensorCount();
  if (count != floor_configured_count)
  {
    for (uint8_t index = count; index < floor_configured_count; index++)
    {
      if (AppUI_SetFloor(index, false, 0.0f) != EPD_UC8179_OK)
      {
        Error_Handler();
      }
    }
    floor_configured_count = count;
    AppUI_SetPeripheralError(APP_UI_ERROR_DS18B20, false);
    start_floor_sensors();
  }
  if (!floor_conversion_pending ||
      (floor_started != 0U && (HAL_GetTick() - floor_conversion_start) < 800U))
    return;

  floor_conversion_pending = false;
  for (uint8_t index = 0U; index < floor_configured_count; index++)
  {
    uint8_t bit = (uint8_t)(1U << index);
    float temperature = 0.0f;
    bool present = (floor_started & bit) != 0U;
    bool valid = present &&
                 DS18B20_ReadTemperature(floor_sensors[index].port,
                                        floor_sensors[index].pin, &temperature);
    if (present && !valid &&
        DS18B20_Start(floor_sensors[index].port, floor_sensors[index].pin) == 1U)
    {
      sensor_error = true;
    }
    if (AppUI_SetFloor(index, valid, temperature) != EPD_UC8179_OK)
    {
      Error_Handler();
    }
  }
  AppUI_SetPeripheralError(APP_UI_ERROR_DS18B20, sensor_error);
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
  /* E-papir kijelzo */
  EPD_UC8179_Port epd_port;

  /* RTC es idozites */
  RTC_TimeTypeDef previous_rtc_time = {0};
  RTC_DateTypeDef previous_rtc_date = {0};
  RTC_TimeTypeDef measurement_time = {0};
  RTC_DateTypeDef measurement_date = {0};
  bool restore_rtc_calendar;
  uint32_t last_rtc_poll;
  uint32_t last_touch_poll;
  uint32_t last_led_toggle;
  bool heartbeat_led_enabled = true;
  bool statistics_was_live = false;

  /* nRF24L01 nyugtazas */
  uint32_t last_nrf_receive = 0U;
  uint32_t last_nrf_ack = 0U;
  uint32_t last_nrf_retry;
  bool nrf_ack_pending = false;
  bool nrf_ready;
#ifndef DEBUG
  MachineControl machine_command = {0};
  uint16_t machine_command_id = 0U;
  uint32_t machine_command_started = 0U;
  uint32_t machine_command_sent = 0U;
  bool machine_command_pending = false;
#endif

  /* GT911 erintopanel */
  GT911_TouchPoint touch_points[GT911_MAX_TOUCHES];
  uint8_t touch_point_count;
  bool touch_frame_ready;
  uint32_t last_touch_retry;
  bool touch_ready;

  /* AM2320 belso szenzor */
  float RawTemperature = 0.0, Temperature = 0.0, Humidity = 0.0;
  Am2320_HandleTypeDef Am2320_;

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  restore_rtc_calendar = capture_existing_rtc(&previous_rtc_time,
                                              &previous_rtc_date);
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_RTC_Init();
  MX_I2C1_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */
  /* GT911 erintopanel */
  touch_ready = (GT911_Init(&touch_panel,
                            &hi2c1,
                            RST_GPIO_Port,
                            RST_Pin,
                            INT_GPIO_Port,
                            INT_Pin) == GT911_OK);
  last_touch_retry = HAL_GetTick();
  AppUI_SetPeripheralError(APP_UI_ERROR_TOUCH_INIT, !touch_ready);

  /* AM2320 belso szenzor */
  Am2320_ = am2320_Init(&hi2c1, 0x5C << 1);

  /* nRF24L01 kulso allomas */
  nrf_ready = NRF24_Init();
  last_nrf_retry = HAL_GetTick();
  AppUI_SetPeripheralError(APP_UI_ERROR_NRF_INIT, !nrf_ready);

  /* RTC naptar visszaallitasa */
  if (restore_rtc_calendar)
  {
    if (HAL_RTC_SetTime(&hrtc, &previous_rtc_time, RTC_FORMAT_BIN) != HAL_OK)
    {
      Error_Handler();
    }
    if (HAL_RTC_SetDate(&hrtc, &previous_rtc_date, RTC_FORMAT_BIN) != HAL_OK)
    {
      Error_Handler();
    }
  }

  /* E-papir kijelzo */
  epd_port = EPD_UC8179_STM32F0_GetPort();
  if (EPD_UC8179_Init(&epd_display, &epd_port) != EPD_UC8179_OK)
  {
    Error_Handler();
  }

  if (!ho_deserialize(&heating, (const uint8_t *)FLASH_HEATING_ADDR, FLASH_PAGE_SIZE) &&
      FlashRead(FLASH_HEATING_ADDR) != 0xFFFFU)
  {
    Error_Handler();
  }
  AppUI_SetIndoorOffset(heating.indoor_offset);

  /* AM2320 belso szenzor es statisztika */
  // A nem elerheto vagy hibas szenzor helyen -- jelenik meg.
  bool indoor_valid =
      am2320_GetTemperatureAndHumidity(&Am2320_, &RawTemperature, &Humidity) == 0U;
  if (indoor_valid) Temperature = ho_compensate_indoor(RawTemperature, heating.indoor_offset);
  AppUI_SetIndoor(indoor_valid, Temperature, Humidity);
  AppUI_SetPeripheralError(APP_UI_ERROR_AM2320, !indoor_valid);
  if (indoor_valid && (Temperature >= 0.0f))
  {
    BLowTemp = BHighTemp = (uint8_t)Temperature;	// Belso
    BLowHum = BHighHum = (uint8_t)Humidity;
  }
  /* DS18B20 padloszenzorok */
  start_floor_sensors();

  // 220, 204-es poziciora kerul az akkumulator ertek megjelenitese

  // Padlo szenzorok lekerdezese, a 444-es y pozicioba kerulnek
  // 8 darab padlo szenzor lekerdezese
  /*
  1, Padlo alatti szenzor a 37-es x pozicion
  2, Konyha a 120-es x pozicion
  3, Ebedlo a 203-es x pozicion
  4, Nappali a 286-es x pozicion
  5, Kanape a 369-es x pozicion
  6, Eloszoba a 452-es x pozicion
  7, Szoba a 535-es x pozicion
  8, Furdoszoba a 618-es x pozicion
  9, Gepeszkamra a 702-es x pozicion (ez utobbi adat nRF-en erkezik)
  */
  // Temperature = DS18B20(ds18b20_1_GPIO_Port, ds18b20_1_Pin);
  // Temperature = DS18B20(ds18b20_2_GPIO_Port, ds18b20_2_Pin);
  // Temperature = DS18B20(ds18b20_3_GPIO_Port, ds18b20_3_Pin);
  // Temperature = DS18B20(ds18b20_4_GPIO_Port, ds18b20_4_Pin);
  // Temperature = DS18B20(ds18b20_5_GPIO_Port, ds18b20_5_Pin);
  // Temperature = DS18B20(ds18b20_6_GPIO_Port, ds18b20_6_Pin);
  // Temperature = DS18B20(ds18b20_7_GPIO_Port, ds18b20_7_Pin);
  // Temperature = DS18B20(ds18b20_8_GPIO_Port, ds18b20_8_Pin);

  /**
	 * Statisztika kialakitasa
	 * Keret kezdo pozicioja 399, 6 (x, y)
   * Keret vége poziciója 793, 6 (x, y)
   * Keret also kezdo poziciója 399, 233 (x, y)
   * Keret also vege poziciója 793, 233 (x, y)
   * Teljes keret poziciója 399, 6 - 793, 233 (x, y)
   * Keret szelessege 793 - 399 = 394 (x irany)
   * Keret magassaga 233 - 6 = 227 (y irany)
   * Keret terulete 394 * 227 = 89438 (x * y)
   * Kerettol valo kotelezo tavolsag 5 pixel (x es y iranyban)
	 */

  if ((HAL_RTC_GetTime(&hrtc, &measurement_time, RTC_FORMAT_BIN) != HAL_OK) ||
      (HAL_RTC_GetDate(&hrtc, &measurement_date, RTC_FORMAT_BIN) != HAL_OK))
  {
    Error_Handler();
  }
  if (AppUI_GetStatisticsMode() == APP_UI_STATISTICS_LIVE &&
      update_statistics_clock(&measurement_date, &measurement_time) && indoor_valid)
  {
    if (Statistics_RecordIndoor(Temperature, Humidity))
    {
      AppUI_StatisticsChanged();
    }
  }
  if (AppUI_Init(&epd_display, &hrtc) != EPD_UC8179_OK)
  {
    Error_Handler();
  }
  last_rtc_poll = HAL_GetTick();
  last_touch_poll = last_rtc_poll;
  last_led_toggle = last_rtc_poll;
#ifndef DEBUG
  hc_init(&history_client);
  machine_stats_init(&machine_stats);
  AppUI_SetStatisticsSources(history_client.days, machine_stats.days);
  heating_publish();
#endif

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */

  while (1)
  {
    uint32_t now = HAL_GetTick();

    /* Nyomogomb */
    if (!HAL_GPIO_ReadPin(GOMB_GPIO_Port, GOMB_Pin))
    {
      while (!HAL_GPIO_ReadPin(GOMB_GPIO_Port, GOMB_Pin));
    }

    /* nRF24L01 ujrainicializalas, adatvetel es nyugtazas */
    if (!nrf_ready && ((now - last_nrf_retry) >= PERIPHERAL_RETRY_MS))
    {
      RadioReset();
      nrf_ready = NRF24_Init();
      last_nrf_retry = HAL_GetTick();
      AppUI_SetPeripheralError(APP_UI_ERROR_NRF_INIT, !nrf_ready);
      if (nrf_ready)
      {
        AppUI_SetPeripheralError(APP_UI_ERROR_NRF_LISTEN, false);
      }
    }
    if (nrf_ready && !HAL_GPIO_ReadPin(nRF_IRQ_GPIO_Port, nRF_IRQ_Pin))
    {
      if (!NRF24_Receive(RxData))
      {
        AppUI_SetPeripheralError(APP_UI_ERROR_NRF_RX, true);
        nrf_ready = false;
        nrf_ack_pending = false;
        last_nrf_retry = HAL_GetTick();
      }
#ifndef DEBUG
      else if (RxData[0] == MACHINE_CONTROL_RESPONSE)
      {
        MachineControl response;
        bool valid = machine_control_decode(RxData, MACHINE_CONTROL_RESPONSE, &response);
        AppUI_SetPeripheralError(APP_UI_ERROR_NRF_RX, !valid);
        if (valid && machine_command_pending && response.id == machine_command.id &&
            response.operation == machine_command.operation)
        {
          bool accepted = machine_command.operation == MACHINE_CONTROL_READ ||
                          (response.interval == machine_command.interval &&
                           response.sensors == machine_command.sensors);
          machine_command_pending = false;
          AppUI_SetMachineControlResult(accepted, response.interval, response.sensors);
        }
      }
      else if (RxData[0] == MACHINE_HISTORY_RESPONSE)
      {
        RTC_TimeTypeDef history_time = {0};
        RTC_DateTypeDef history_date = {0};
        if ((HAL_RTC_GetTime(&hrtc, &history_time, RTC_FORMAT_BIN) == HAL_OK) &&
            (HAL_RTC_GetDate(&hrtc, &history_date, RTC_FORMAT_BIN) == HAL_OK) &&
            hc_handle_response(&history_client, HAL_GetTick(), history_date.Year,
                               history_date.Month, history_date.Date, RxData) &&
            hc_take_changed(&history_client))
          AppUI_StatisticsChanged();
      }
#endif
      else
      {
        MachinePacket machine;
        bool is_machine = RxData[0] == MACHINE_PACKET_MAGIC;
        bool valid = !is_machine || machine_packet_decode(RxData, &machine);
        AppUI_SetPeripheralError(APP_UI_ERROR_NRF_RX, !valid);
        if (valid)
        {
          memset(TxData, 0, sizeof(TxData));
          if (is_machine)
          {
            AppUI_RecordMachineReception();
            AppUI_SetMachine(machine.am_valid, machine.temperature, machine.humidity,
                             machine.voltage, machine.sensor_valid, machine.sensor_temperature);
#ifndef DEBUG
            if (machine.am_valid && (AppUI_GetStatisticsMode() == APP_UI_STATISTICS_LIVE))
            {
              RTC_TimeTypeDef machine_time = {0};
              RTC_DateTypeDef machine_date = {0};
              if ((HAL_RTC_GetTime(&hrtc, &machine_time, RTC_FORMAT_BIN) == HAL_OK) &&
                  (HAL_RTC_GetDate(&hrtc, &machine_date, RTC_FORMAT_BIN) == HAL_OK) &&
                  machine_stats_record(&machine_stats, machine_date.Year, machine_date.Month,
                                       machine_date.Date, machine.temperature, machine.humidity))
                AppUI_StatisticsChanged();
            }
            {
              HoTime heating_time;
              if (heating_now(&heating_time) && heating_new_packet(machine.sequence))
              {
                HoSample heating_sample;
                for (uint8_t i = 0U; i < 4U; ++i)
                {
                  heating_sample.ds_valid[i] = machine.sensor_valid[i];
                  heating_sample.ds[i] = machine.sensor_valid[i] ?
                                         heating_tenths(machine.sensor_temperature[i]) : 0;
                }
                heating_sample.indoor_valid = indoor_valid;
                heating_sample.indoor = indoor_valid ? heating_tenths(Temperature) : 0;
                ho_add_sample(&heating, &heating_time, &heating_sample);
                heating_publish();
              }
            }
#endif
            machine_packet_ack(TxData, machine.sequence);
          }
          else
          {
            memcpy(outdoor_data, RxData, sizeof(outdoor_data));
            NewnRFData = 1U;
            SaveFlag = 1U;
            if (AppUI_GetStatisticsMode() == APP_UI_STATISTICS_LIVE)
            {
              RTC_TimeTypeDef sample_time = {0};
              RTC_DateTypeDef sample_date = {0};
              float sample_temperature, sample_humidity, sample_voltage;
              if ((HAL_RTC_GetTime(&hrtc, &sample_time, RTC_FORMAT_BIN) != HAL_OK) ||
                  (HAL_RTC_GetDate(&hrtc, &sample_date, RTC_FORMAT_BIN) != HAL_OK))
              {
                Error_Handler();
              }
              if (update_statistics_clock(&sample_date, &sample_time) &&
                  decode_outdoor_packet(RxData, &sample_temperature, &sample_humidity, &sample_voltage))
              {
                if (Statistics_RecordOutdoor(sample_temperature, sample_humidity))
                  AppUI_StatisticsChanged();
              }
            }
          }
          last_nrf_receive = HAL_GetTick();
          if (!nrf_ack_pending)
          {
            last_nrf_ack = last_nrf_receive - NRF_ACK_INTERVAL_MS;
            nrf_ack_pending = true;
          }
        }
      }
    }

    // A kulso egyseg csak a ket adas es a varakozasok utan figyeli a nyugtat.
    now = HAL_GetTick();
    if (nrf_ack_pending && ((now - last_nrf_receive) >= NRF_ACK_WINDOW_MS))
    {
      nrf_ack_pending = false;
    }
    if (nrf_ready && nrf_ack_pending && ((now - last_nrf_ack) >= NRF_ACK_INTERVAL_MS))
    {
      TxData[0] = 1U;
      if (!NRF24_Transmit(TxData))
      {
        AppUI_SetPeripheralError(APP_UI_ERROR_NRF_TX, true);
        nrf_ready = false;
      }
      else
      {
        AppUI_SetPeripheralError(APP_UI_ERROR_NRF_TX, false);
        nrf_ready = NRF24_Listen();
        AppUI_SetPeripheralError(APP_UI_ERROR_NRF_LISTEN, !nrf_ready);
      }
      if (!nrf_ready)
      {
        nrf_ack_pending = false;
        last_nrf_retry = HAL_GetTick();
      }
      last_nrf_ack = HAL_GetTick();
    }

    /* GT911 erintopanel */
    if (!touch_ready && ((now - last_touch_retry) >= PERIPHERAL_RETRY_MS))
    {
      touch_ready = (GT911_Init(&touch_panel, &hi2c1, RST_GPIO_Port, RST_Pin,
                                INT_GPIO_Port, INT_Pin) == GT911_OK);
      last_touch_retry = HAL_GetTick();
      AppUI_SetPeripheralError(APP_UI_ERROR_TOUCH_INIT, !touch_ready);
    }
    if (touch_ready && ((now - last_touch_poll) >= 20U))
    {
      last_touch_poll = now;
      if (GT911_ReadFrame(&touch_panel,
                          &touch_frame_ready,
                          &touch_point_count,
                          touch_points) != GT911_OK)
      {
        AppUI_SetPeripheralError(APP_UI_ERROR_TOUCH_READ, true);
        touch_ready = false;
        last_touch_retry = HAL_GetTick();
        if (AppUI_ProcessTouchFrame(0U, touch_points) != EPD_UC8179_OK)
        {
          Error_Handler();
        }
      }
      else
      {
        AppUI_SetPeripheralError(APP_UI_ERROR_TOUCH_READ, false);
        if (touch_frame_ready &&
            (AppUI_ProcessTouchFrame(touch_point_count,
                                     touch_points) != EPD_UC8179_OK))
        {
          Error_Handler();
        }
      }
    }
    {
      int16_t offset;
      if (AppUI_TakeIndoorOffset(&offset) && ho_set_indoor_offset(&heating, offset))
      {
        if (indoor_valid)
        {
          Temperature = ho_compensate_indoor(RawTemperature, heating.indoor_offset);
          AppUI_SetIndoor(true, Temperature, Humidity);
        }
#ifndef DEBUG
        heating_publish();
#endif
      }
    }
#ifndef DEBUG
    {
      uint8_t operation, interval, sensors;
      if (AppUI_TakeMachineControl(&operation, &interval, &sensors))
      {
        machine_command.id = ++machine_command_id;
        machine_command.operation = operation;
        machine_command.interval = interval;
        machine_command.sensors = sensors;
        machine_command_started = HAL_GetTick();
        machine_command_sent = machine_command_started - MACHINE_COMMAND_INTERVAL_MS;
        machine_command_pending = true;
      }
      now = HAL_GetTick();
      if (machine_command_pending &&
          (now - machine_command_started) >= MACHINE_COMMAND_TIMEOUT_MS)
      {
        machine_command_pending = false;
        AppUI_SetMachineControlResult(false, 0U, 0U);
      }
      if (nrf_ready && machine_command_pending && !nrf_ack_pending &&
          (now - machine_command_sent) >= MACHINE_COMMAND_INTERVAL_MS)
      {
        uint8_t command[RF_PAYLOAD];
        machine_control_encode(command, MACHINE_CONTROL_REQUEST, &machine_command);
        if (!NRF24_Transmit(command))
        {
          AppUI_SetPeripheralError(APP_UI_ERROR_NRF_TX, true);
          nrf_ready = false;
        }
        else
        {
          AppUI_SetPeripheralError(APP_UI_ERROR_NRF_TX, false);
          if (heartbeat_led_enabled)
          {
            HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
            HAL_Delay(40U);
            HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
          }
          nrf_ready = NRF24_Listen();
          AppUI_SetPeripheralError(APP_UI_ERROR_NRF_LISTEN, !nrf_ready);
        }
        if (!nrf_ready) last_nrf_retry = HAL_GetTick();
        machine_command_sent = HAL_GetTick();
      }
      {
        uint8_t heating_action;
        int16_t heating_value;
        static uint32_t heating_poll = 0U;
        if (AppUI_TakeHeatingAction(&heating_action, &heating_value))
        {
          if (heating_action == APP_UI_HEATING_SET_TARGET) ho_set_target(&heating, heating_value);
          else if (heating_action == APP_UI_HEATING_SET_SUPPLY) ho_set_supply_setpoint(&heating, heating_value);
          else if (heating_action == APP_UI_HEATING_SET_ENABLED) ho_set_enabled(&heating, heating_value != 0);
          else if (heating_action == APP_UI_HEATING_CLEAR) ho_clear_learning(&heating);
          heating_publish();
        }
        if ((HAL_GetTick() - heating_poll) >= 60000U)
        {
          HoTime heating_time;
          heating_poll = HAL_GetTick();
          if (heating_now(&heating_time))
          {
            ho_poll(&heating, &heating_time);
            heating_publish();
          }
        }
      }
      {
        static uint32_t history_poll = 0U;
        now = HAL_GetTick();
        if (nrf_ready && !machine_command_pending && !nrf_ack_pending &&
            (now - history_poll) >= 100U)
        {
          RTC_TimeTypeDef history_time = {0};
          RTC_DateTypeDef history_date = {0};
          uint8_t request[RF_PAYLOAD];
          history_poll = now;
          if ((HAL_RTC_GetTime(&hrtc, &history_time, RTC_FORMAT_BIN) == HAL_OK) &&
              (HAL_RTC_GetDate(&hrtc, &history_date, RTC_FORMAT_BIN) == HAL_OK) &&
              hc_next_request(&history_client, now, history_date.Year, history_date.Month,
                              history_date.Date, history_time.Hours, history_time.Minutes,
                              history_time.Seconds, request))
          {
            if (!NRF24_Transmit(request))
            {
              AppUI_SetPeripheralError(APP_UI_ERROR_NRF_TX, true);
              nrf_ready = false;
            }
            else
            {
              AppUI_SetPeripheralError(APP_UI_ERROR_NRF_TX, false);
              nrf_ready = NRF24_Listen();
              AppUI_SetPeripheralError(APP_UI_ERROR_NRF_LISTEN, !nrf_ready);
            }
            if (!nrf_ready) last_nrf_retry = HAL_GetTick();
          }
        }
      }
    }
#endif
    if (heating.save_needed) heating_save();
    poll_floor_sensors();
    /* RTC, szenzorok es kijelzo frissitese */
    if ((now - last_rtc_poll) >= 1000U)
    {
      RTC_TimeTypeDef current_time = {0};
      RTC_DateTypeDef current_date = {0};
      last_rtc_poll = now;
      if ((HAL_RTC_GetTime(&hrtc, &current_time, RTC_FORMAT_BIN) != HAL_OK) ||
          (HAL_RTC_GetDate(&hrtc, &current_date, RTC_FORMAT_BIN) != HAL_OK))
      {
        Error_Handler();
      }
      bool live = (AppUI_GetStatisticsMode() == APP_UI_STATISTICS_LIVE);
      bool statistics_current = live && update_statistics_clock(&current_date, &current_time);
      if (live && !statistics_was_live && statistics_current && indoor_valid &&
          Statistics_RecordIndoor(Temperature, Humidity))
      {
        AppUI_StatisticsChanged();
      }
      statistics_was_live = statistics_current;
      if ((current_time.Hours != measurement_time.Hours) ||
          (current_time.Minutes != measurement_time.Minutes) ||
          (current_date.Year != measurement_date.Year) ||
          (current_date.Month != measurement_date.Month) ||
          (current_date.Date != measurement_date.Date))
      {
        measurement_time = current_time;
        measurement_date = current_date;
        /* AM2320 belso szenzor */
        indoor_valid =
            am2320_GetTemperatureAndHumidity(&Am2320_, &RawTemperature, &Humidity) == 0U;
        if (indoor_valid) Temperature = ho_compensate_indoor(RawTemperature, heating.indoor_offset);
        AppUI_SetIndoor(indoor_valid, Temperature, Humidity);
        AppUI_SetPeripheralError(APP_UI_ERROR_AM2320, !indoor_valid);
        if (statistics_current && indoor_valid)
        {
          if (Statistics_RecordIndoor(Temperature, Humidity))
          {
            AppUI_StatisticsChanged();
          }
        }

        /* DS18B20 padloszenzorok */
        start_floor_sensors();

        /* nRF24L01 kulso meres */
        if (NewnRFData != 0U)
        {
          float outdoor_temperature = 0.0f;
          float outdoor_humidity = 0.0f;
          float outdoor_voltage = 0.0f;
          bool outdoor_valid = decode_outdoor_packet(outdoor_data, &outdoor_temperature,
                                                     &outdoor_humidity, &outdoor_voltage);
          AppUI_SetOutdoor(outdoor_valid, outdoor_temperature, outdoor_humidity,
                           outdoor_voltage);
          NewnRFData = 0U;
        }
      }
      if (AppUI_Update() != EPD_UC8179_OK)
      {
        Error_Handler();
      }
    }
    /* Allapotjelzo LED */
    if (heartbeat_led_enabled != AppUI_IsLedEnabled())
    {
      heartbeat_led_enabled = AppUI_IsLedEnabled();
      set_heartbeat_led_enabled(heartbeat_led_enabled);
      last_led_toggle = now;
    }
    if (heartbeat_led_enabled && ((now - last_led_toggle) >= 200U))
    {
      last_led_toggle = now;
      HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    }
    HAL_Delay(10U);

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Configure LSE Drive Capability
  */
  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_HIGH);
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI|RCC_OSCILLATORTYPE_HSI48
                              |RCC_OSCILLATORTYPE_LSE;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSI48State = RCC_HSI48_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI48;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_I2C1|RCC_PERIPHCLK_RTC;
  PeriphClkInit.I2c1ClockSelection = RCC_I2C1CLKSOURCE_HSI;
  PeriphClkInit.RTCClockSelection = RCC_RTCCLKSOURCE_LSE;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x2000090E;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }
  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }
  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief RTC Initialization Function
  * @param None
  * @retval None
  */
static void MX_RTC_Init(void)
{

  /* USER CODE BEGIN RTC_Init 0 */

  /* USER CODE END RTC_Init 0 */

  RTC_TimeTypeDef sTime = {0};
  RTC_DateTypeDef sDate = {0};

  /* USER CODE BEGIN RTC_Init 1 */

  /* USER CODE END RTC_Init 1 */
  /** Initialize RTC Only
  */
  hrtc.Instance = RTC;
  hrtc.Init.HourFormat = RTC_HOURFORMAT_24;
  hrtc.Init.AsynchPrediv = 127;
  hrtc.Init.SynchPrediv = 255;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }

  /* USER CODE BEGIN Check_RTC_BKUP */

  /* USER CODE END Check_RTC_BKUP */

  /** Initialize RTC and set the Time and Date
  */
  // sTime.Hours = 0x10;
  // sTime.Minutes = 0x0;
  // sTime.Seconds = 0x0;
  // sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
  // sTime.StoreOperation = RTC_STOREOPERATION_RESET;
  // if (HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BCD) != HAL_OK)
  // {
  //   Error_Handler();
  // }
  // sDate.WeekDay = RTC_WEEKDAY_SATURDAY;
  // sDate.Month = RTC_MONTH_DECEMBER;
  // sDate.Date = 0x5;
  // sDate.Year = 0x26;

  // if (HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BCD) != HAL_OK)
  // {
  //   Error_Handler();
  // }
  /* USER CODE BEGIN RTC_Init 2 */

  /* USER CODE END RTC_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 7;
  hspi1.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 7;
  hspi2.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi2.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, SPI_CE_Pin|ds18b20_7_Pin|ds18b20_8_Pin|RST_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, EinkRST_Pin|EinkDC_Pin|ds18b20_1_Pin|ds18b20_2_Pin
                          |ds18b20_3_Pin|ds18b20_4_Pin|ds18b20_5_Pin|ds18b20_6_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(nRF_CE_GPIO_Port, nRF_CE_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(nRF_CSN_GPIO_Port, nRF_CSN_Pin, GPIO_PIN_SET);

  /*Configure GPIO pin : LED_Pin */
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : GOMB_Pin nRF_IRQ_Pin */
  GPIO_InitStruct.Pin = GOMB_Pin|nRF_IRQ_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : SPI_CE_Pin ds18b20_7_Pin ds18b20_8_Pin nRF_CSN_Pin
                           RST_Pin */
  GPIO_InitStruct.Pin = SPI_CE_Pin|ds18b20_7_Pin|ds18b20_8_Pin|nRF_CSN_Pin
                          |RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pins : EinkRST_Pin EinkDC_Pin nRF_CE_Pin ds18b20_1_Pin
                           ds18b20_2_Pin ds18b20_3_Pin ds18b20_4_Pin ds18b20_5_Pin
                           ds18b20_6_Pin */
  GPIO_InitStruct.Pin = EinkRST_Pin|EinkDC_Pin|nRF_CE_Pin|ds18b20_1_Pin
                          |ds18b20_2_Pin|ds18b20_3_Pin|ds18b20_4_Pin|ds18b20_5_Pin
                          |ds18b20_6_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : EinkBUSY_Pin */
  GPIO_InitStruct.Pin = EinkBUSY_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(EinkBUSY_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pin : INT_Pin */
  GPIO_InitStruct.Pin = INT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(INT_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOC_CLK_ENABLE();
  GPIO_InitStruct.Pin = LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);

  while (1)
  {
    for (uint8_t pulse = 0U; pulse < 3U; pulse++)
    {
      HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
      HAL_Delay(120U);
      HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
      HAL_Delay(120U);
    }
    HAL_Delay(800U);
  }
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */


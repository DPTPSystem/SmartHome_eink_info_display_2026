#include "epd_uc8179_port_stm32f0.h"

#include "main.h"

extern SPI_HandleTypeDef hspi1;

static bool stm32f0_write(void *context,
                          bool data_mode,
                          const uint8_t *buffer,
                          uint16_t length)
{
  SPI_HandleTypeDef *spi = (SPI_HandleTypeDef *)context;
  HAL_StatusTypeDef status;

  if ((spi == NULL) || (buffer == NULL) || (length == 0U))
  {
    return false;
  }

  HAL_GPIO_WritePin(SPI_CE_GPIO_Port, SPI_CE_Pin, GPIO_PIN_RESET);
  HAL_GPIO_WritePin(EinkDC_GPIO_Port, EinkDC_Pin, data_mode ? GPIO_PIN_SET : GPIO_PIN_RESET);
  status = HAL_SPI_Transmit(spi, (uint8_t *)buffer, length, 100U);
  HAL_GPIO_WritePin(SPI_CE_GPIO_Port, SPI_CE_Pin, GPIO_PIN_SET);

  return status == HAL_OK;
}

static bool stm32f0_is_busy(void *context)
{
  (void)context;
  return HAL_GPIO_ReadPin(EinkBUSY_GPIO_Port, EinkBUSY_Pin) == GPIO_PIN_RESET;
}

static void stm32f0_set_reset(void *context, bool high)
{
  (void)context;
  HAL_GPIO_WritePin(EinkRST_GPIO_Port, EinkRST_Pin, high ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void stm32f0_delay_ms(void *context, uint32_t milliseconds)
{
  (void)context;
  HAL_Delay(milliseconds);
}

EPD_UC8179_Port EPD_UC8179_STM32F0_GetPort(void)
{
  EPD_UC8179_Port port = {0};

  port.context = &hspi1;
  port.write = stm32f0_write;
  port.is_busy = stm32f0_is_busy;
  port.set_reset = stm32f0_set_reset;
  port.delay_ms = stm32f0_delay_ms;

  return port;
}

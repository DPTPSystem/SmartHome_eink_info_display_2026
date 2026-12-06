#include "gt911.h"

#include <stddef.h>

#define GT911_REG_COORDINATE_STATUS 0x814EU
#define GT911_REG_COORDINATE_DATA   0x814FU
#define GT911_COORDINATE_BYTES      8U
#define GT911_I2C_TIMEOUT_MS        100U

static const uint8_t gt911_i2c_addresses[] = {0x5DU, 0x14U};

static void configure_interrupt_pin(GT911_Device *device,
                                    uint32_t mode,
                                    uint32_t pull)
{
  GPIO_InitTypeDef gpio = {0};

  gpio.Pin = device->interrupt_pin;
  gpio.Mode = mode;
  gpio.Pull = pull;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(device->interrupt_port, &gpio);
}

static bool clear_coordinate_status(GT911_Device *device)
{
  uint8_t clear = 0U;

  return HAL_I2C_Mem_Write(device->i2c,
                           device->i2c_address,
                           GT911_REG_COORDINATE_STATUS,
                           I2C_MEMADD_SIZE_16BIT,
                           &clear,
                           sizeof(clear),
                           GT911_I2C_TIMEOUT_MS) == HAL_OK;
}

GT911_Status GT911_Init(GT911_Device *device,
                        I2C_HandleTypeDef *i2c,
                        GPIO_TypeDef *reset_port,
                        uint16_t reset_pin,
                        GPIO_TypeDef *interrupt_port,
                        uint16_t interrupt_pin)
{
  GPIO_InitTypeDef gpio = {0};

  if ((device == NULL) || (i2c == NULL) || (reset_port == NULL) ||
      (reset_pin == 0U) || (interrupt_port == NULL) ||
      (interrupt_pin == 0U))
  {
    return GT911_INVALID_ARGUMENT;
  }

  device->i2c = i2c;
  device->reset_port = reset_port;
  device->reset_pin = reset_pin;
  device->interrupt_port = interrupt_port;
  device->interrupt_pin = interrupt_pin;
  device->i2c_address = 0U;
  device->initialized = false;

  gpio.Pin = reset_pin;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(reset_port, &gpio);
  HAL_GPIO_WritePin(reset_port, reset_pin, GPIO_PIN_RESET);
  HAL_Delay(10U);

  HAL_GPIO_WritePin(interrupt_port, interrupt_pin, GPIO_PIN_SET);
  gpio.Pin = interrupt_pin;
  gpio.Mode = GPIO_MODE_OUTPUT_PP;
  gpio.Pull = GPIO_NOPULL;
  gpio.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(interrupt_port, &gpio);
  HAL_Delay(2U);

  HAL_GPIO_WritePin(reset_port, reset_pin, GPIO_PIN_SET);
  HAL_Delay(5U);

  configure_interrupt_pin(device, GPIO_MODE_INPUT, GPIO_NOPULL);
  HAL_Delay(50U);

  for (uint8_t index = 0U;
       index < (uint8_t)(sizeof(gt911_i2c_addresses) /
                         sizeof(gt911_i2c_addresses[0]));
       index++)
  {
    const uint16_t address =
        (uint16_t)((uint16_t)gt911_i2c_addresses[index] << 1U);

    if (HAL_I2C_IsDeviceReady(i2c, address, 2U, 25U) == HAL_OK)
    {
      device->i2c_address = address;
      device->initialized = true;
      return GT911_OK;
    }
  }

  return GT911_NOT_FOUND;
}

GT911_Status GT911_ReadFrame(GT911_Device *device,
                             bool *frame_ready,
                             uint8_t *point_count,
                             GT911_TouchPoint points[GT911_MAX_TOUCHES])
{
  uint8_t status = 0U;
  uint8_t raw_points[GT911_MAX_TOUCHES * GT911_COORDINATE_BYTES];
  uint8_t count;
  HAL_StatusTypeDef read_result = HAL_OK;
  bool clear_result;

  if ((device == NULL) || (frame_ready == NULL) || (point_count == NULL) ||
      (points == NULL))
  {
    return GT911_INVALID_ARGUMENT;
  }
  if (!device->initialized)
  {
    return GT911_NOT_INITIALIZED;
  }

  *frame_ready = false;
  *point_count = 0U;

  if (HAL_I2C_Mem_Read(device->i2c,
                       device->i2c_address,
                       GT911_REG_COORDINATE_STATUS,
                       I2C_MEMADD_SIZE_16BIT,
                       &status,
                       sizeof(status),
                       GT911_I2C_TIMEOUT_MS) != HAL_OK)
  {
    return GT911_IO_ERROR;
  }
  if ((status & 0x80U) == 0U)
  {
    return GT911_OK;
  }

  count = status & 0x0FU;
  if (count > GT911_MAX_TOUCHES)
  {
    return clear_coordinate_status(device) ?
        GT911_INVALID_FRAME : GT911_IO_ERROR;
  }

  if (count > 0U)
  {
    read_result = HAL_I2C_Mem_Read(device->i2c,
                                   device->i2c_address,
                                   GT911_REG_COORDINATE_DATA,
                                   I2C_MEMADD_SIZE_16BIT,
                                   raw_points,
                                   (uint16_t)(count * GT911_COORDINATE_BYTES),
                                   GT911_I2C_TIMEOUT_MS);
  }
  clear_result = clear_coordinate_status(device);
  if ((read_result != HAL_OK) || !clear_result)
  {
    return GT911_IO_ERROR;
  }

  for (uint8_t index = 0U; index < count; index++)
  {
    uint8_t offset = (uint8_t)(index * GT911_COORDINATE_BYTES);

    points[index].id = raw_points[offset];
    points[index].x = (uint16_t)raw_points[offset + 1U] |
                      ((uint16_t)raw_points[offset + 2U] << 8U);
    points[index].y = (uint16_t)raw_points[offset + 3U] |
                      ((uint16_t)raw_points[offset + 4U] << 8U);
    points[index].size = (uint16_t)raw_points[offset + 5U] |
                         ((uint16_t)raw_points[offset + 6U] << 8U);
  }

  *point_count = count;
  *frame_ready = true;
  return GT911_OK;
}

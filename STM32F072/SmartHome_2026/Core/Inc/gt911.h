#ifndef GT911_H
#define GT911_H

#include <stdbool.h>
#include <stdint.h>

#include "stm32f0xx_hal.h"

#define GT911_MAX_TOUCHES 5U

typedef enum
{
  GT911_OK = 0,
  GT911_INVALID_ARGUMENT,
  GT911_NOT_INITIALIZED,
  GT911_NOT_FOUND,
  GT911_IO_ERROR,
  GT911_INVALID_FRAME
} GT911_Status;

typedef struct
{
  uint16_t x;
  uint16_t y;
  uint16_t size;
  uint8_t id;
} GT911_TouchPoint;

typedef struct
{
  I2C_HandleTypeDef *i2c;
  GPIO_TypeDef *reset_port;
  uint16_t reset_pin;
  GPIO_TypeDef *interrupt_port;
  uint16_t interrupt_pin;
  uint16_t i2c_address;
  bool initialized;
} GT911_Device;

GT911_Status GT911_Init(GT911_Device *device,
                        I2C_HandleTypeDef *i2c,
                        GPIO_TypeDef *reset_port,
                        uint16_t reset_pin,
                        GPIO_TypeDef *interrupt_port,
                        uint16_t interrupt_pin);
GT911_Status GT911_ReadFrame(GT911_Device *device,
                             bool *frame_ready,
                             uint8_t *point_count,
                             GT911_TouchPoint points[GT911_MAX_TOUCHES]);

#endif

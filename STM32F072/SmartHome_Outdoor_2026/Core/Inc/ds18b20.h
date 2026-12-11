#ifndef DS18B20_H
#define DS18B20_H

#include "main.h"
#include <stdbool.h>

void Delay_Us(unsigned int uS);
/* DS18B20 + */
float DS18B20(GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_Pin_x);
bool DS18B20_StartConversion(GPIO_TypeDef *port, uint16_t pin);
bool DS18B20_ReadTemperature(GPIO_TypeDef *port, uint16_t pin, float *temperature);
void Set_Pin_Output (GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
void Set_Pin_Input (GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
uint8_t DS18B20_Start (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin);
void DS18B20_Write (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin, uint8_t data);
uint8_t DS18B20_Read (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin);
/* DS18B20 + END*/

#endif

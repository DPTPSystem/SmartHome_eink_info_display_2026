/*
 * ds18b20.c
 *
 *  Created on: 2023. márc. 26.
 *      Author: DPTP
 */

#include "ds18b20.h"

void Delay_Us(unsigned int uS)
{
	uint32_t remaining = uS * (SystemCoreClock / 1000000U);
	uint32_t reload = SysTick->LOAD + 1U;
	uint32_t previous = SysTick->VAL;
	while (remaining != 0U)
	{
		uint32_t current = SysTick->VAL;
		uint32_t elapsed = previous >= current ? previous - current :
		                   previous + reload - current;
		if (elapsed >= remaining) break;
		remaining -= elapsed;
		previous = current;
	}
}
/* DS18B20 + */
float DS18B20(GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_Pin_x)
{
	uint8_t Temp_byte1, Temp_byte2;
	uint16_t TEMP;
	//uint8_t Presence;

	DS18B20_Start (ds18b20_GPIOx, ds18b20_Pin_x);
	HAL_Delay (1);
	DS18B20_Write (ds18b20_GPIOx, ds18b20_Pin_x, 0xCC);  // skip ROM
	DS18B20_Write (ds18b20_GPIOx, ds18b20_Pin_x, 0x44);  // convert t
	HAL_Delay (800);

	DS18B20_Start (ds18b20_GPIOx, ds18b20_Pin_x);
	HAL_Delay(1);
	DS18B20_Write (ds18b20_GPIOx, ds18b20_Pin_x, 0xCC);  // skip ROM
	DS18B20_Write (ds18b20_GPIOx, ds18b20_Pin_x, 0xBE);  // Read Scratch-pad

	Temp_byte1 = DS18B20_Read(ds18b20_GPIOx, ds18b20_Pin_x);
	Temp_byte2 = DS18B20_Read(ds18b20_GPIOx, ds18b20_Pin_x);
	TEMP = (Temp_byte2<<8)|Temp_byte1;
	return ((uint8_t)((float)TEMP/16) == 255 ? 0 : (float)TEMP/16);
}

bool DS18B20_StartConversion(GPIO_TypeDef *port, uint16_t pin)
{
	if (DS18B20_Start(port, pin) != 1U)
	{
		return false;
	}
	DS18B20_Write(port, pin, 0xCC);
	DS18B20_Write(port, pin, 0x44);
	return true;
}

bool DS18B20_ReadTemperature(GPIO_TypeDef *port, uint16_t pin, float *temperature)
{
	uint8_t scratchpad[9];
	uint8_t crc = 0U;
	if (DS18B20_Start(port, pin) != 1U)
	{
		return false;
	}
	DS18B20_Write(port, pin, 0xCC);
	DS18B20_Write(port, pin, 0xBE);
	for (uint8_t i = 0U; i < 9U; i++)
	{
		scratchpad[i] = DS18B20_Read(port, pin);
	}
	for (uint8_t i = 0U; i < 8U; i++)
	{
		uint8_t value = scratchpad[i];
		for (uint8_t bit = 0U; bit < 8U; bit++)
		{
			uint8_t mix = (uint8_t)((crc ^ value) & 1U);
			crc >>= 1U;
			if (mix != 0U)
			{
				crc ^= 0x8CU;
			}
			value >>= 1U;
		}
	}
	int16_t raw = (int16_t)((uint16_t)scratchpad[0] |
	                        ((uint16_t)scratchpad[1] << 8U));
	if ((crc != scratchpad[8]) || (raw < -880) || (raw > 2000))
	{
		return false;
	}
	*temperature = (float)raw / 16.0f;
	return true;
}

void Set_Pin_Output (GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
	uint32_t shift = (uint32_t)__builtin_ctz((unsigned int)GPIO_Pin) * 2U;
	GPIOx->BSRR = (uint32_t)GPIO_Pin << 16U;
	GPIOx->OTYPER &= ~(uint32_t)GPIO_Pin;
	GPIOx->PUPDR &= ~(3UL << shift);
	GPIOx->MODER = (GPIOx->MODER & ~(3UL << shift)) | (1UL << shift);
}

void Set_Pin_Input (GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
	uint32_t shift = (uint32_t)__builtin_ctz((unsigned int)GPIO_Pin) * 2U;
	GPIOx->PUPDR = (GPIOx->PUPDR & ~(3UL << shift)) | (1UL << shift);
	GPIOx->MODER &= ~(3UL << shift);
}

uint8_t DS18B20_Start (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin)
{
	uint8_t Response = 0;
	uint32_t primask = __get_PRIMASK();
	__disable_irq();
	Set_Pin_Output(ds18b20_GPIOx, ds18b20_GPIO_Pin);
	Delay_Us(500U);
	Set_Pin_Input(ds18b20_GPIOx, ds18b20_GPIO_Pin);
	Delay_Us(70U);
	if (HAL_GPIO_ReadPin(ds18b20_GPIOx, ds18b20_GPIO_Pin) == GPIO_PIN_RESET)
		Response = 1U;
	else
		Response = 0xFFU;
	__set_PRIMASK(primask);
	Delay_Us(410U);

	return Response;
}

void DS18B20_Write (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin, uint8_t data)
{
	for (uint8_t i = 0U; i < 8U; i++)
	{
		bool one = (data & (1U << i)) != 0U;
		uint32_t primask = __get_PRIMASK();
		__disable_irq();
		Set_Pin_Output(ds18b20_GPIOx, ds18b20_GPIO_Pin);
		Delay_Us(one ? 3U : 65U);
		Set_Pin_Input(ds18b20_GPIOx, ds18b20_GPIO_Pin);
		__set_PRIMASK(primask);
		Delay_Us(one ? 65U : 5U);
	}
}

uint8_t DS18B20_Read (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin)
{
	uint8_t value = 0U;
	uint32_t shift = (uint32_t)__builtin_ctz((unsigned int)ds18b20_GPIO_Pin) * 2U;
	uint32_t mode_mask = 3UL << shift;

	Set_Pin_Input(ds18b20_GPIOx, ds18b20_GPIO_Pin);
	ds18b20_GPIOx->BSRR = (uint32_t)ds18b20_GPIO_Pin << 16U;
	ds18b20_GPIOx->OTYPER &= ~(uint32_t)ds18b20_GPIO_Pin;

	for (uint8_t i = 0U; i < 8U; i++)
	{
		uint32_t primask = __get_PRIMASK();
		__disable_irq();
		ds18b20_GPIOx->MODER = (ds18b20_GPIOx->MODER & ~mode_mask) | (1UL << shift);
		Delay_Us(2U);
		ds18b20_GPIOx->MODER &= ~mode_mask;
		Delay_Us(3U);
		if (HAL_GPIO_ReadPin(ds18b20_GPIOx, ds18b20_GPIO_Pin) == GPIO_PIN_SET)
		{
			value |= (uint8_t)(1U << i);
		}
		__set_PRIMASK(primask);
		Delay_Us(60U);
	}
	return value;
}
/* DS18B20 + END*/


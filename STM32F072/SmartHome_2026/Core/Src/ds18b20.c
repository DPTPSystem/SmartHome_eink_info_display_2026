/*
 * ds18b20.c
 *
 *  Created on: 2023. márc. 26.
 *      Author: DPTP
 */

#include "ds18b20.h"

void Delay_Us(unsigned int uS)
{
	unsigned int temp = 0;
	temp = uS*4;
	while(temp)
	{
		temp--;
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
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = GPIO_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
	GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
	HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

void Set_Pin_Input (GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.Pin = GPIO_Pin;
	GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
	GPIO_InitStruct.Pull = GPIO_PULLUP;
	HAL_GPIO_Init(GPIOx, &GPIO_InitStruct);
}

uint8_t DS18B20_Start (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin)
{
	uint8_t Response = 0;
	Set_Pin_Output(ds18b20_GPIOx, ds18b20_GPIO_Pin);   // set the pin as output
	HAL_GPIO_WritePin (ds18b20_GPIOx, ds18b20_GPIO_Pin, 0);  // pull the pin low
	Delay_Us (480);   // delay according to datasheet

	Set_Pin_Input(ds18b20_GPIOx, ds18b20_GPIO_Pin);    // set the pin as input
	Delay_Us (80);    // delay according to datasheet

	if (!(HAL_GPIO_ReadPin (ds18b20_GPIOx, ds18b20_GPIO_Pin))) Response = 1;    // if the pin is low i.e the presence pulse is detected
	else Response = -1;

	Delay_Us (480); // 480 us delay totally.

	return Response;
}

void DS18B20_Write (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin, uint8_t data)
{
	Set_Pin_Output(ds18b20_GPIOx, ds18b20_GPIO_Pin);  // set as output

	for (int i=0; i<8; i++)
	{

		if ((data & (1<<i))!=0)  // if the bit is high
		{
			// write 1

			Set_Pin_Output(ds18b20_GPIOx, ds18b20_GPIO_Pin);  // set as output
			HAL_GPIO_WritePin (ds18b20_GPIOx, ds18b20_GPIO_Pin, 0);  // pull the pin LOW
			Delay_Us (10);  // wait for 1 us

			Set_Pin_Input(ds18b20_GPIOx, ds18b20_GPIO_Pin);  // set as input
			Delay_Us (60);  // wait for 60 us
		}

		else  // if the bit is low
		{
			// write 0

			Set_Pin_Output(ds18b20_GPIOx, ds18b20_GPIO_Pin);
			HAL_GPIO_WritePin (ds18b20_GPIOx, ds18b20_GPIO_Pin, 0);  // pull the pin LOW
			Delay_Us (60);  // wait for 60 us

			Set_Pin_Input(ds18b20_GPIOx, ds18b20_GPIO_Pin);
		}
	}
}

uint8_t DS18B20_Read (GPIO_TypeDef *ds18b20_GPIOx, uint16_t ds18b20_GPIO_Pin)
{
	uint8_t value=0;

	Set_Pin_Input(ds18b20_GPIOx, ds18b20_GPIO_Pin);

	for (int i=0;i<8;i++)
	{
		Set_Pin_Output(ds18b20_GPIOx, ds18b20_GPIO_Pin);   // set as output

		HAL_GPIO_WritePin (ds18b20_GPIOx, ds18b20_GPIO_Pin, 0);  // pull the data pin LOW
		Delay_Us (3);  // wait for > 1us

		Set_Pin_Input(ds18b20_GPIOx, ds18b20_GPIO_Pin);  // set as input
		if (HAL_GPIO_ReadPin (ds18b20_GPIOx, ds18b20_GPIO_Pin))  // if the pin is HIGH
		{
			value |= 1<<i;  // read = 1
		}
		Delay_Us (60);  // wait for 60 us
	}
	return value;
}
/* DS18B20 + END*/


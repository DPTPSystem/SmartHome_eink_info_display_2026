     /*
 * am2320.c
 *
 *  Created on: 04.08.2019
 *      Author: SimpleMethod
 *  Updated on: 01.10.2020
 *Copyright 2019 SimpleMethod
 *
 *Permission is hereby granted, free of charge, to any person obtaining a copy of
 *this software and associated documentation files (the "Software"), to deal in
 *the Software without restriction, including without limitation the rights to
 *use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies
 *of the Software, and to permit persons to whom the Software is furnished to do
 *so, subject to the following conditions:
 *
 *The above copyright notice and this permission notice shall be included in all
 *copies or substantial portions of the Software.
 *
 *THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 *IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 *FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 *AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 *LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 *OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 *THE SOFTWARE.
 ******************************************************************************
 */


#include "am2320.h"

Am2320_HandleTypeDef am2320_Init(I2C_HandleTypeDef* i2c_handle,uint8_t device_address) {
	Am2320_HandleTypeDef AM2320_ = {0};
	AM2320_.i2c_handle = i2c_handle;
	AM2320_.device_address = device_address;
	return AM2320_;
}

uint8_t am2320_ReadValue(Am2320_HandleTypeDef *am2320)
{
	uint8_t registers[3] = { 0x03, 0x00, 0x04 };
	HAL_I2C_Master_Transmit(am2320->i2c_handle, am2320->device_address, 0x00, 0, 500);
	HAL_Delay(1);
	if (HAL_I2C_Master_Transmit(am2320->i2c_handle, am2320->device_address,registers, 3, 500) != HAL_OK)
	{
		return 1;
	}
	HAL_Delay(2);
	if (HAL_I2C_Master_Receive(am2320->i2c_handle, am2320->device_address,am2320->data, 8, 500) != HAL_OK)
	{
		return 2;
	}
	if (am2320->data[1] != 0x04 || am2320->data[0] != 0x03)
	{
		return 3;
	}
	uint16_t crc = 0xFFFFU;
	for (uint8_t i = 0; i < 6U; i++)
	{
		crc ^= am2320->data[i];
		for (uint8_t bit = 0; bit < 8U; bit++)
		{
			crc = (crc & 1U) ? (uint16_t)((crc >> 1U) ^ 0xA001U) : (uint16_t)(crc >> 1U);
		}
	}
	if (crc != (uint16_t)(am2320->data[6] | ((uint16_t)am2320->data[7] << 8U)))
	{
		return 4;
	}
	return 0;
}

uint8_t am2320_GetTemperatureAndHumidity(Am2320_HandleTypeDef *am2320, float *temperature,float *humidity) {
	uint8_t result = am2320_ReadValue(am2320);
	if (result != 0U) {
		return result;
	}
	uint16_t raw_temperature = (uint16_t)(am2320->data[5] | ((uint16_t)am2320->data[4] << 8U));
	uint16_t raw_humidity = (uint16_t)(am2320->data[3] | ((uint16_t)am2320->data[2] << 8U));
	int16_t signed_temperature = (int16_t)(raw_temperature & 0x7FFFU);
	if ((raw_temperature & 0x8000U) != 0U) {
		signed_temperature = (int16_t)-signed_temperature;
	}
	if ((signed_temperature < -400) || (signed_temperature > 800) || (raw_humidity > 1000U)) {
		return 5;
	}
	*temperature = (float)signed_temperature / 10.0f;
	*humidity = (float)raw_humidity / 10.0f;
	return 0;
}

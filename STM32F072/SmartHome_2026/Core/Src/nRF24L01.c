/*
  ***************************************************************************************************************
  ***************************************************************************************************************
  ***************************************************************************************************************
  File:		  NRF24L01.c
  Author:     ControllersTech.com
  Updated:    30th APRIL 2021
  ***************************************************************************************************************
  Copyright (C) 2017 ControllersTech.com
  This is a free software under the GNU license, you can redistribute it and/or modify it under the terms
  of the GNU General Public License version 3 as published by the Free Software Foundation.
  This software library is shared with public for educational purposes, without WARRANTY and Author is not liable for any damages caused directly
  or indirectly by this software, read more about this on the GNU General Public License.
  ***************************************************************************************************************
*/

#include "main.h"
#include <stdint.h>
#include "nRF24L01.h"

uint8_t RXAddress[] = {RADIO_ADDRESS_1, RADIO_ADDRESS_2, RADIO_ADDRESS_3, RADIO_ADDRESS_4, RADIO_ADDRESS_5};
//uint8_t status = 0;

extern SPI_HandleTypeDef hspi2;
#define NRF24_SPI &hspi2

#define NRF24_CE_PORT   GPIOB
#define NRF24_CE_PIN    GPIO_PIN_11

#define NRF24_CSN_PORT   GPIOA
#define NRF24_CSN_PIN    GPIO_PIN_11


void CS_Select (void)
{
	HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, GPIO_PIN_RESET);
}

void CS_UnSelect (void)
{
	HAL_GPIO_WritePin(NRF24_CSN_PORT, NRF24_CSN_PIN, GPIO_PIN_SET);
}


void CE_Enable (void)
{
	HAL_GPIO_WritePin(NRF24_CE_PORT, NRF24_CE_PIN, GPIO_PIN_SET);
}

void CE_Disable (void)
{
	HAL_GPIO_WritePin(NRF24_CE_PORT, NRF24_CE_PIN, GPIO_PIN_RESET);
}



// write a single byte to the particular register
void nrf24_WriteReg (uint8_t Reg, uint8_t Data)
{
	uint8_t buf[2];
	buf[0] = Reg|1<<5;
	buf[1] = Data;

	// Pull the CS Pin LOW to select the device
	CS_Select();

	HAL_SPI_Transmit(NRF24_SPI, buf, 2, 1000);

	// Pull the CS HIGH to release the device
	CS_UnSelect();
}

//write multiple bytes starting from a particular register
void nrf24_WriteRegMulti (uint8_t Reg, uint8_t *data, int size)
{
	uint8_t buf[2];
	buf[0] = Reg|1<<5;
//	buf[1] = Data;

	// Pull the CS Pin LOW to select the device
	CS_Select();

	HAL_SPI_Transmit(NRF24_SPI, buf, 1, 100);
	HAL_SPI_Transmit(NRF24_SPI, data, size, 1000);

	// Pull the CS HIGH to release the device
	CS_UnSelect();
}


uint8_t nrf24_ReadReg (uint8_t Reg)
{
	uint8_t data=0;

	// Pull the CS Pin LOW to select the device
	CS_Select();

	HAL_SPI_Transmit(NRF24_SPI, &Reg, 1, 100);
	HAL_SPI_Receive(NRF24_SPI, &data, 1, 100);

	// Pull the CS HIGH to release the device
	CS_UnSelect();

	return data;
}


/* Read multiple bytes from the register */
void nrf24_ReadReg_Multi (uint8_t Reg, uint8_t *data, int size)
{
	// Pull the CS Pin LOW to select the device
	CS_Select();

	HAL_SPI_Transmit(NRF24_SPI, &Reg, 1, 100);
	HAL_SPI_Receive(NRF24_SPI, data, size, 1000);

	// Pull the CS HIGH to release the device
	CS_UnSelect();
}


// send the command to the NRF
void nrfsendCmd (uint8_t cmd)
{
	// Pull the CS Pin LOW to select the device
	CS_Select();

	HAL_SPI_Transmit(NRF24_SPI, &cmd, 1, 100);

	// Pull the CS HIGH to release the device
	CS_UnSelect();
}

void nrf24_reset(uint8_t REG)
{
	if (REG == STATUS)
	{
		nrf24_WriteReg(STATUS, 0x00);
	}

	else if (REG == FIFO_STATUS)
	{
		nrf24_WriteReg(FIFO_STATUS, 0x11);
	}

	else {
	nrf24_WriteReg(CONFIG, 0x08);
	nrf24_WriteReg(EN_AA, 0x3F);
	nrf24_WriteReg(EN_RXADDR, 0x03);
	nrf24_WriteReg(SETUP_AW, 0x03);
	nrf24_WriteReg(SETUP_RETR, 0x03);
	nrf24_WriteReg(RF_CH, 0x02);
	nrf24_WriteReg(RF_SETUP, 0x0E);
	nrf24_WriteReg(STATUS, 0x00);
	nrf24_WriteReg(OBSERVE_TX, 0x00);
	nrf24_WriteReg(CD, 0x00);
	uint8_t rx_addr_p0_def[5] = {0xE7, 0xE7, 0xE7, 0xE7, 0xE7};
	nrf24_WriteRegMulti(RX_ADDR_P0, rx_addr_p0_def, 5);
	uint8_t rx_addr_p1_def[5] = {0xC2, 0xC2, 0xC2, 0xC2, 0xC2};
	nrf24_WriteRegMulti(RX_ADDR_P1, rx_addr_p1_def, 5);
	nrf24_WriteReg(RX_ADDR_P2, 0xC3);
	nrf24_WriteReg(RX_ADDR_P3, 0xC4);
	nrf24_WriteReg(RX_ADDR_P4, 0xC5);
	nrf24_WriteReg(RX_ADDR_P5, 0xC6);
	uint8_t tx_addr_def[5] = {0xE7, 0xE7, 0xE7, 0xE7, 0xE7};
	nrf24_WriteRegMulti(TX_ADDR, tx_addr_def, 5);
	nrf24_WriteReg(RX_PW_P0, 0);
	nrf24_WriteReg(RX_PW_P1, 0);
	nrf24_WriteReg(RX_PW_P2, 0);
	nrf24_WriteReg(RX_PW_P3, 0);
	nrf24_WriteReg(RX_PW_P4, 0);
	nrf24_WriteReg(RX_PW_P5, 0);
	nrf24_WriteReg(FIFO_STATUS, 0x11);
	nrf24_WriteReg(DYNPD, 0);
	nrf24_WriteReg(FEATURE, 0);
	}
}

void RadioReset(void)
{
	//Flush RX TX FIFO
	nrfsendCmd(FLUSH_TX);
	nrfsendCmd(FLUSH_RX);

	CE_Disable();

	//reset int
	nrf24_WriteReg(CONFIG, 0);
	nrf24_WriteReg(STATUS, 0x40);

	CE_Enable();
}

bool NRF24_Init(void)
{
	// disable the chip before configuring the device
	CE_Disable();

	// reset everything
	nrf24_reset (0);

	// Saj�t konfig
	//All enabled
	nrf24_WriteReg(CONFIG, 0);

	//disable auto-ack for all channels
	nrf24_WriteReg(EN_AA, 0);

	// Enable data pipe 0. (ERX_P0)
	//nrf24_WriteReg (EN_RXADDR, 0x01);

	//address width = 5 bytes
	nrf24_WriteReg(SETUP_AW, 0x03);

	//auto retransmit off
	nrf24_WriteReg(SETUP_RETR, 0);
	// Auto Retransmit ON, 1 x 250uS
	//nrf24_WriteReg(SETUP_RETR, 0x01);

	//set channel
	nrf24_WriteReg(RF_CH, RF_CHANNEL);

	//data rate = 250kbps, 0dBm = 26, -12dBm = 22
	nrf24_WriteReg(RF_SETUP, 0x26); // 0010 0110

	//set RX address
	nrf24_WriteRegMulti(RX_ADDR_P0, RXAddress, 5);

	//set TX address
	nrf24_WriteRegMulti(TX_ADDR, RXAddress, 5);

	//16 byte payload
	nrf24_WriteReg(RX_PW_P0, RF_PAYLOAD);

	//PWR_UP = enabled, PRX = enabled
	nrf24_WriteReg(CONFIG, 0x3B);    // 3B - 0 011 1011

	// The radio needs at least 1.5 ms after PWR_UP before register access.
	HAL_Delay(2U);

	if ((nrf24_ReadReg(CONFIG) != 0x3B) ||
	    (nrf24_ReadReg(RF_CH) != RF_CHANNEL))
	{
		CE_Disable();
		return false;
	}

	// Enable the chip after configuring the device
	CE_Enable();
	return true;
}

bool NRF24_Listen(void)
{
	CE_Disable();
	nrf24_WriteReg(CONFIG, 0x3B);
	if (nrf24_ReadReg(CONFIG) != 0x3B)
	{
		return false;
	}
	CE_Enable();
	HAL_Delay(1U);
	return true;
}


// set up the Tx mode

void NRF24_TxMode (uint8_t *Address, uint8_t channel)
{
	// disable the chip before configuring the device
	CE_Disable();

	nrf24_WriteReg (RF_CH, channel);  // select the channel

	nrf24_WriteRegMulti(TX_ADDR, Address, 5);  // Write the TX address


	// power up the device
	uint8_t config = nrf24_ReadReg(CONFIG);
//	config = config | (1<<1);   // write 1 in the PWR_UP bit
	config = config & (0xF2);    // write 0 in the PRIM_RX, and 1 in the PWR_UP, and all other bits are masked
	nrf24_WriteReg (CONFIG, config);

	// Enable the chip after configuring the device
	CE_Enable();
}


/**
 * Fontos!
 * Az SPI sebess�ge mind a vev�, mind az ad�n�l, fontos, hogy egyforma legyen.
 * Adatok v�telez�se szempontj�b�l ez nem �rdekes, de, ha k�ldeni is akarunk adatot
 * mondjuk nyugt�zni, akkor musz�j, hogy azonos sebess�ggel m�k�dj�n az ad� �s a vev� is.
 */
// transmit the data
uint8_t NRF24_Transmit (uint8_t *data)
{
	uint8_t cmdtosend;

	CE_Disable();

	//clear previous ints
	nrf24_WriteReg(STATUS, 0x30);

	//PWR_UP = 1, PTX = enabled
	nrf24_WriteReg(CONFIG, 0x3A); // 0 011 1010

	//clear TX fifo
	//the data sheet says that this is supposed to come up 0 after POR, but that doesn't seem to be the case
	nrfsendCmd(FLUSH_TX);

	// select the device
	CS_Select();

	//fill byte payload
	cmdtosend = W_TX_PAYLOAD;
	if (HAL_SPI_Transmit(NRF24_SPI, &cmdtosend, 1, 1000) != HAL_OK)
	{
		CS_UnSelect();
		CE_Disable();
		return 0;
	}

	// send the payload
	if (HAL_SPI_Transmit(NRF24_SPI, data, RF_PAYLOAD, 1000) != HAL_OK)
	{
		CS_UnSelect();
		CE_Disable();
		return 0;
	}

	// Unselect the device
	CS_UnSelect();

	CE_Enable();
	HAL_Delay(1U);

	uint32_t start = HAL_GetTick();
	do
	{
		uint8_t status = nrf24_ReadReg(STATUS);
		if ((status & (1U << 5U)) != 0U)
		{
			CE_Disable();
			return 1;
		}
		if ((status & (1U << 4U)) != 0U)
		{
			break;
		}
		HAL_Delay(1);
	} while ((HAL_GetTick() - start) < 100U);

	CE_Disable();
	return 0;
}


void NRF24_RxMode (uint8_t *Address, uint8_t channel)
{
	// disable the chip before configuring the device
	CE_Disable();

	nrf24_reset (STATUS);

	nrf24_WriteReg (RF_CH, channel);  // select the channel

	// select data pipe 2
	//uint8_t en_rxaddr = nrf24_ReadReg(EN_RXADDR);
	//en_rxaddr = en_rxaddr | (1<<2);
	//nrf24_WriteReg (EN_RXADDR, en_rxaddr);

	/* We must write the address for Data Pipe 1, if we want to use any pipe from 2 to 5
	 * The Address from DATA Pipe 2 to Data Pipe 5 differs only in the LSB
	 * Their 4 MSB Bytes will still be same as Data Pipe 1
	 *
	 * For Eg->
	 * Pipe 1 ADDR = 0xAABBCCDD11
	 * Pipe 2 ADDR = 0xAABBCCDD22
	 * Pipe 3 ADDR = 0xAABBCCDD33
	 *
	 */
	//nrf24_WriteRegMulti(RX_ADDR_P1, Address, 5);  // Write the Pipe1 address
	//nrf24_WriteReg(RX_ADDR_P2, 0xEE);  // Write the Pipe2 LSB address

	nrf24_WriteReg (RX_PW_P2, 32);   // 32 bit payload size for pipe 2

	//set RX address
	nrf24_WriteRegMulti(RX_ADDR_P0, Address, 5);  // Write the Pipe1 address

	// power up the device in Rx mode
	uint8_t config = nrf24_ReadReg(CONFIG);
	config = config | (1<<1) | (1<<0);
	nrf24_WriteReg (CONFIG, config);

	// Enable the chip after configuring the device
	CE_Enable();
}


uint8_t isDataAvailable (int pipenum)
{
	uint8_t status = nrf24_ReadReg(STATUS);

	if ((status&(1<<6))&&(status&(pipenum<<1)))
	{

		nrf24_WriteReg(STATUS, (1<<6));

		return 1;
	}

	return 0;
}


bool NRF24_Receive (uint8_t *data)
{
	uint8_t cmdtosend = 0;

	// select the device
	CS_Select();

	// payload command
	cmdtosend = R_RX_PAYLOAD;
	if (HAL_SPI_Transmit(NRF24_SPI, &cmdtosend, 1, 100) != HAL_OK)
	{
		CS_UnSelect();
		return false;
	}

	// Receive the payload
	if (HAL_SPI_Receive(NRF24_SPI, data, RF_PAYLOAD, 1000) != HAL_OK)
	{
		CS_UnSelect();
		return false;
	}

	// Unselect the device
	CS_UnSelect();

	HAL_Delay(1);

	//Flush RX FIFO
	cmdtosend = FLUSH_RX;
	nrfsendCmd(cmdtosend);

	CE_Disable();

	//reset int
	nrf24_WriteReg(STATUS, 0x40);

	CE_Enable();

	HAL_Delay(1);
	return true;
}



// Read all the Register data
void NRF24_ReadAll (uint8_t *data)
{
	for (int i=0; i<10; i++)
	{
		*(data+i) = nrf24_ReadReg(i);
	}

	nrf24_ReadReg_Multi(RX_ADDR_P0, (data+10), 5);

	nrf24_ReadReg_Multi(RX_ADDR_P1, (data+15), 5);

	*(data+20) = nrf24_ReadReg(RX_ADDR_P2);
	*(data+21) = nrf24_ReadReg(RX_ADDR_P3);
	*(data+22) = nrf24_ReadReg(RX_ADDR_P4);
	*(data+23) = nrf24_ReadReg(RX_ADDR_P5);

	nrf24_ReadReg_Multi(RX_ADDR_P0, (data+24), 5);

	for (int i=29; i<38; i++)
	{
		*(data+i) = nrf24_ReadReg(i-12);
	}

}


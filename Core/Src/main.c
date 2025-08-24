#include "main.h"
#include <string.h>

#define GPIOA_BASE_ADDR		0x40020000
#define SPI1_BASE_ADDR		0x40013000
#define SPI_CR1				0x00
#define GPIOE_BASE_ADDR		0x40021000
#define SPI_DR				0x0C
#define SPI_SR				0x08


void SPI1_Init()
{
	// Set PA5 as SPI1_CLK, PA6 as SPI1_MISO, PA7 as SPI1_MOSI, PE3 as GPIO Output
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOE_CLK_ENABLE();
	uint32_t *GPIOA_MODER = (uint32_t*)(GPIOA_BASE_ADDR + 0x00);
	uint32_t *GPIOE_MODER = (uint32_t*)(GPIOE_BASE_ADDR + 0x00);
	*GPIOA_MODER &= ~(0b111111 << 10);
	*GPIOA_MODER |= (0b101010 << 10);
	*GPIOE_MODER &= ~(0b11 << 6);
	*GPIOE_MODER |= (0b01 << 6);
	uint32_t *GPIOA_AFRL = (uint32_t*)(GPIOA_BASE_ADDR + 0x20);	// Set AF05
	*GPIOA_AFRL &= ~(0xfff << 20);
	*GPIOA_AFRL |= (0b010101010101 << 20);	// 4*5, 4*6, 4*7

	// Setup SPI1
	__HAL_RCC_SPI1_CLK_ENABLE(); // Enable CLk
	uint32_t *SPI1_CR1 = (uint32_t*)(SPI1_BASE_ADDR + SPI_CR1);
	*SPI1_CR1 |= (1<<2);		// Set mode Master
	*SPI1_CR1 &= ~(0b111 << 3);
	*SPI1_CR1 |= (0b011 << 3);	// Setup baud rate = 16MHz / 16 = 1MHz
	*SPI1_CR1 |= (0b11<<8);		// Enable software slave management for SS (SSM & SSI) = set GPIO for SS
	*SPI1_CR1 |= (1<<6);		// Enable SPI
}

volatile uint16_t Rx_read;

void SPI1_ReadData(uint16_t reg)						// using register
{
	uint32_t *GPIOE_ODR = (uint32_t*)(GPIOE_BASE_ADDR + 0x14);
	uint16_t *SPI1_DR = (uint16_t*)(SPI1_BASE_ADDR + SPI_DR);
	uint16_t *SPI1_SR = (uint16_t*)(SPI1_BASE_ADDR + SPI_SR);
	*GPIOE_ODR &= ~(1<<3);
	while(((*SPI1_SR >> 1) & 1) == 0);
	*SPI1_DR = reg | (1<<7);						// address data + 1-bit 8 = 1: Read (STM reading data from I3G4)
	while(((*SPI1_SR >> 7) & 1) == 1);
	while(((*SPI1_SR >> 0) & 1) == 0);
	Rx_read = *SPI1_DR;
	while(((*SPI1_SR >> 1) & 1) == 0);
	*SPI1_DR = 0x00 ;								// send dummy data to create CLK
	while(((*SPI1_SR >> 7) & 1) == 1);
	while ((*SPI1_SR & 1) == 0);
	Rx_read = *SPI1_DR;
	*GPIOE_ODR |= (1<<3);
//	return Rx_read;
}

void SPI1_WriteData(uint16_t reg, uint16_t data)		// using register
{
	uint32_t *GPIOE_ODR = (uint32_t*)(GPIOE_BASE_ADDR + 0x14);
	*GPIOE_ODR &= ~(1<<3);
	uint16_t *SPI1_DR = (uint16_t*)(SPI1_BASE_ADDR + SPI_DR);
	uint16_t *SPI1_SR = (uint16_t*)(SPI1_BASE_ADDR + SPI_SR);
	while(((*SPI1_SR >> 1) & 1) == 0);
	*SPI1_DR = reg;
	while(((*SPI1_SR >> 7) & 1) == 1);

	Rx_read = *SPI1_DR;
	while(((*SPI1_SR >> 1) & 1) == 0);
	*SPI1_DR = data;
//	while(((*SPI1_SR >> 7) & 1) == 1);
	while(((*SPI1_SR >> 0) & 1) == 1);
	Rx_read = *SPI1_DR;
	*GPIOE_ODR |= (1<<3);
}

int main()
{
	HAL_Init();
	SPI1_Init();
	while(1)
	{
		SPI1_ReadData(0x0F);
//		SPI1_WriteData(0x20, 0x10);
		HAL_Delay(1000);
//		SPI1_ReadData(0x20);
	}
	return 0;
}

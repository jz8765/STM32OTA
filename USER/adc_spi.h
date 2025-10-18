#ifndef  __ADC_SPI_H__
#define  __ADC_SPI_H__

#include "io_spi.h"							//模拟SPI
//#include "F10x_SPI2.h"						//硬件SPI2
/****************************接口定义*********************************/
//1.SPI接口定义

#define SW_SPI		0						//模拟SPI
#define HW_SPI		1						//硬件SPI

#define SPI_MODE	SW_SPI	

/*****************************接口函数*********************************/

void adc_io_Initl(void);					//端口初始化
void spi_cs_cfg(unsigned char Level);		//片选输出
unsigned char adc_Read_Byte(void);			//单字节读函数
void adc_Write_Byte(unsigned char _1Byte);	//单字节写函数

#endif

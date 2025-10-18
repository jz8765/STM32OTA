#ifndef  __IO_SPI_H__
#define  __IO_SPI_H__

#include "delay.h"
/*****************************端口定义*********************************/
//1.端口定义

#define 	NSS			PBout(3)				//片选
#define 	SCK			PBout(7)				//时钟
#define 	SDI			PBout(15)				//输入
#define 	SDO			PBin(14)				//输出

/*****************************接口函数*********************************/

void spi_io_Initl(void);						//初始化SPI端口电平	
void spi_Write_Byte(unsigned char _1Byte);		//单字节写函数
unsigned char spi_Read_Byte(void);				//单字节读函数

#endif

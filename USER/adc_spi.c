/**********************************************************************	 
* 公司名称 : 深圳蜘蛛物联科技有限公司
* 模块名称 : STM32F103
* 系统主频 : 72 MHz
* 淘宝店铺 : 蜘蛛电子
* 淘宝网址 : http://zhizhudianzi.taobao.com
* 版权声明 : 版权所有 未经允许 禁止传播
***********************************************************************/

#include "adc_spi.h"

/**********************************************************************
* 名称 : adc_io_Initl(void)
* 功能 : ADC端口初始化
* 输入 : 无
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_io_Initl(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;   			//GPIO端口设置

	//1.设置IO时钟
	RCC_APB2PeriphClockCmd( RCC_APB2Periph_USART1	//使能USART1，GPIO时钟 
						  | RCC_APB2Periph_GPIOA		
	                      | RCC_APB2Periph_GPIOB
						  | RCC_APB2Periph_GPIOC
						  | RCC_APB2Periph_GPIOD, ENABLE);	
	//2.RDY引脚初始化
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_7;		//RDY
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;	//上拉输入	
  GPIO_Init(GPIOC, &GPIO_InitStructure); 	
	
	//3.SPI接口初始化
#if(SPI_MODE == SW_SPI)								//模拟SPI
	spi_io_Initl();
#elif(SPI_MODE == HW_SPI)							//硬件SPI
	SPI2_Initl();							
#endif		
}
/**********************************************************************
* 名称 : spi_cs_cfg(unsigned char Level)
* 功能 : CS片选输出函数
* 输入 : Level -- 输出电平0或1
* 输出 ：无
* 说明 : 无
***********************************************************************/
void spi_cs_cfg(unsigned char Level)
{
#if(SPI_MODE == SW_SPI)								//模拟SPI
	NSS = Level;
#elif(SPI_MODE == HW_SPI)							//硬件SPI
	SPI2_NSS = Level;
#endif
}
/**********************************************************************
* 名称 : adc_Write_Byte(unsigned char _1Byte)
* 功能 : 单字节写函数
* 输入 : _1Byte -- 单字节数据
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_Write_Byte(unsigned char _1Byte)
{
#if(SPI_MODE == SW_SPI)								//模拟SPI
	spi_Write_Byte(_1Byte);
#elif(SPI_MODE == HW_SPI)							//硬件SPI
	SPI2_ReadWriteByte(_1Byte);
#endif
}
/**********************************************************************
* 名称 : adc_Read_Byte(void)
* 功能 : 单字节读函数
* 输入 : 无
* 输出 ：_1Byte -- 数据
* 说明 : 无
***********************************************************************/
unsigned char adc_Read_Byte(void)
{
#if(SPI_MODE == SW_SPI)								//模拟SPI
	return(spi_Read_Byte());
#elif(SPI_MODE == HW_SPI)							//硬件SPI
	return(SPI2_ReadWriteByte(0xFF));
#endif
}


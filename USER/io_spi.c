/**********************************************************************	 
* 公司名称 : 深圳蜘蛛物联科技有限公司
* 模块名称 : STM32F103
* 系统主频 : 72 MHz
* 淘宝店铺 : 蜘蛛电子
* 淘宝网址 : http://zhizhudianzi.taobao.com
* 版权声明 : 版权所有 未经允许 禁止传播
***********************************************************************/

#include "io_spi.h"

/**********************************************************************
* 名称 : spi_io_Initl(void)
* 功能 : SPI端口初始化
* 输入 : 无
* 输出 ：无
* 说明 : 无
***********************************************************************/
void spi_io_Initl(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;   			//GPIO端口设置

	//1.设置IO时钟
	RCC_APB2PeriphClockCmd( RCC_APB2Periph_USART1	//使能USART1，GPIO时钟 
						  | RCC_APB2Periph_GPIOA		
	                      | RCC_APB2Periph_GPIOB
						  | RCC_APB2Periph_GPIOC
						  | RCC_APB2Periph_GPIOD, ENABLE);	
	
	//2.输出端口定义
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3 		//NSS
								| GPIO_Pin_7		//SCK
								| GPIO_Pin_15;		//SDI
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;//推挽式输出		
    GPIO_Init(GPIOB, &GPIO_InitStructure); 

	//3.输入端口定义
	GPIO_InitStructure.GPIO_Pin =  GPIO_Pin_14;		//SDO
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;	//上拉输入	
    GPIO_Init(GPIOB, &GPIO_InitStructure); 		
	
	//3.设置端口初始电平
	NSS = 1;	
	SCK = 0;										//串行同步时钟的空闲状态为低电平
	SDI = 1;
}
/**********************************************************************
* 名称 : spi_Write_Byte(unsigned char _1Byte)
* 功能 : 单字节写函数
* 输入 : _1Byte -- 单字节数据
* 输出 ：无
* 说明 : 无
***********************************************************************/
void spi_Write_Byte(unsigned char _1Byte)
{
	unsigned char x = 0x00;
	SCK = 0;										//SCK = 0
	for(x = 0;x < 8;x ++)
	{
		if((_1Byte & 0x80) == 0x80)					
			SDI = 1;								//SDI = 1
		else SDI = 0;								//SDI = 0
		
		SCK = 1;			Delay_us(3);			//SCK = 1
		SCK = 0;			Delay_us(3);			//SCK = 0
		_1Byte = _1Byte << 1;	
	}	
}
/**********************************************************************
* 名称 : spi_Read_Byte(void)
* 功能 : 单字节读函数
* 输入 : 无
* 输出 ：_1Byte -- 数据
* 说明 : 无
***********************************************************************/
unsigned char spi_Read_Byte(void)
{
	unsigned char _1Byte = 0x00,x = 0x00;
	SCK = 0;										//SCK = 0
	for(x = 0;x < 8;x ++)
	{
		_1Byte = _1Byte << 1;
		SCK = 1;			Delay_us(3);			//SCK = 1
		if(SDO == 1)								//SDO = 1
			 _1Byte = _1Byte + 0x01;
		else _1Byte = _1Byte & 0xFE;				//SDO = 0
		SCK = 0;			Delay_us(3);			//SCK = 0		
	}
	return(_1Byte);									//返回值
}
	



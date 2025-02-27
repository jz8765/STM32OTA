/*****************************************************************************
  文件: main.c
  作者: Zhengyu https://gzwelink.taobao.com
  版本: V1.0.0
  时间: 20200401
	平台:MINI-STM32F103RCT6

*******************************************************************************/
#include "delay.h"
#include "sys.h"
#include "string.h"
#include "stdio.h"
#include "stdarg.h"

#include "uart.h"
#include "24c08.h"
#include "adc.h"

extern uint16_t Uart3RxLen;
extern uint8_t Uart3Rxbuf[512];

extern uint16_t g_uart1_recv_len;
extern uint16_t g_uart2_recv_len;

//主函数，采用外部8M晶振，72M系统主频，可以在void SetSysClock(void)函数中选择主频率设置
int main(void)
 {	
	int i;
	uint8_t bTmp = 0;
	char temp[24];
	delay_init();	    	//延时函数初始化,通过Systick中断实现1ms延时功能  
	//三个串口初始化
	usart3_init();
	uart1_init(9600);
	uart2_init(9600);
	 
	//EEPROM初始化
	IIC_GPIO_Config_Init();
	IIC_Init();
	//delay_ms(100);
	//AT24C08_WriteOneByte(0,0x33);//0地址写入0x33 
	bTmp = AT24C08_ReadOneByte(0);
	 
	//ADC初始化
	ADC_GPIO_Config_Init();
	ADC_Config_Init();
	
	while(1)
	{
		if(Uart3_RecvFlag()==1)//如果接收到串口数据
		{
			 for(i=0;i<Uart3RxLen;i++)
				{
					USART_SendData(USART3, Uart3Rxbuf[i]);//发送数据
					
					while (RESET == USART_GetFlagStatus(USART3, USART_FLAG_TC));//发送完成判断
				}
		}
		
		
		
		printf("hello %d,%d,ee:%d,vol:%d\n",g_uart1_recv_len, g_uart2_recv_len,bTmp,GetVoltage());
		memset(temp,0,sizeof(temp));
		sprintf(temp,"uart2 recvlen:%d\n",g_uart2_recv_len);
		for(i=0; i< strlen(temp); i++)
		{
			USART_SendData(USART2,temp[i]);
			while (RESET == USART_GetFlagStatus(USART2, USART_FLAG_TC));//发送完成判断
		}
		delay_ms(1000);//等待100ms
	}
 }


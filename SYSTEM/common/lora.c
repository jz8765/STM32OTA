#include "lora.h"
#include "uart.h"
#include "gpio.h"
#include "stdio.h"
#include <string.h>
#include "delay.h"

extern uint16_t g_uart2_recv_len;
extern uint8_t g_uart2_buff[128];

char* SendCmdToLora(char* cmd)
{
	int i = 0;
	if (cmd)
	{
		memset(g_uart2_buff,0,sizeof(g_uart2_buff));
		g_uart2_recv_len = 0;
		printf("send LORA cmd:%s\r\n",cmd);
		GPIO_ResetBits(GPIOC,GPIO_Pin_2);//拉低KEY引脚，进入AT命令设置模式
		for(i=0; i<strlen(cmd);i++)
		{
			USART_SendData(USART2,cmd[i]);
			while (RESET == USART_GetFlagStatus(USART2, USART_FLAG_TC));//发送完成判断
		}
		delay_ms(1000);
		printf("Recv:%s\r\n",(char*)g_uart2_buff);
//		GPIO_SetBits(GPIOC,GPIO_Pin_2);
		return (char*)g_uart2_buff;
	}
	else
	{
		printf("%s:%d\n",__func__,__LINE__);
	}
}



























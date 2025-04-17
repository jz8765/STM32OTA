#include "lora.h"
#include "uart.h"
#include "gpio.h"
#include "stdio.h"
#include <string.h>
#include "delay.h"
#include "config.h"
#include <stdlib.h>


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


//HC-15模块正常工作模式 发送数据
int SendDataToLora(char *SendData)
{
	int i = 0;
	GPIO_SetBits(GPIOC,GPIO_Pin_2); //确保HC-15模块处在正常工作模式 KEY=1
	if (SendData)
	{
		memset(g_uart2_buff,0,sizeof(g_uart2_buff));
		g_uart2_recv_len = 0;
//		printf("send LORA Data:%s\r\n",SendData);
		for(i=0; i<strlen(SendData);i++)
		{
			USART_SendData(USART2,SendData[i]);
			while (RESET == USART_GetFlagStatus(USART2, USART_FLAG_TC));//发送完成判断
		}
		return 0;
	}
	else
	{
		printf("%s:%d\n",__func__,__LINE__);
		return -1;
	}
	
}
//HC-15模块正常工作模式 数据接收
char* ReceDataFromLora(void)
{
  GPIO_SetBits(GPIOC,GPIO_Pin_2); //确保HC-15模块处在正常工作模式 KEY=1
	return (char*)g_uart2_buff;
	
}




/*
恢复出厂设置
参数更新为默认值
返回值：0成功，<0失败
*/
int DefaultLoraDevice(LoraCfg *pLoraCfg)
{
			LoraCfg *pLoraCfgbuf = pLoraCfg;
      uint16_t i = 2;
			char buf[120] = {0};
			char setcmdbuff[120] = {0};
			char responsebuff[120] = {0};

			
			if(pLoraCfgbuf == NULL)
			{
				  return -1;
			}

			//待添加从EEPROM读取组ID，判断是否更新。
			
			
			
			
			while(i)
			{
				SendCmdToLora("AT");//查询模块是否进入了AT模式
				if(strstr((char*)g_uart2_buff,"OK"))
				{
					break;		
				}
				i--;
			}
			if(i == 0 && (strstr((char*)g_uart2_buff,"OK") == NULL))
			{
//				printf("未进入AT模式:%i %s  \r\n",i,(char*)g_uart2_buff);
				return -1;
			}

			sprintf(setcmdbuff, "AT+DEFAULT");	
			strcpy(responsebuff,SendCmdToLora(setcmdbuff));	
			
			sprintf(buf,"OK+DEFAULT");

			
			if(strncmp(buf,responsebuff,strlen(buf)) == 0)
			{
				
				GPIO_SetBits(GPIOC,GPIO_Pin_2);//退出AT模式，保存设置参数
				pLoraCfgbuf->iBitRate = 9600;
				pLoraCfgbuf->PARITYBIT = 0;
				pLoraCfgbuf->Power = 22;
				pLoraCfgbuf->Speed = 3;
				pLoraCfgbuf->STOPBIT = 1;
				pLoraCfgbuf->iChn =28;
//				printf("恢复Lora模块出厂默认值 = %s ",responsebuff);			
				
				//待添加更新设备信息到EEPROM。
				return 0;
			
			}


}


/*
设置LORA无线速率
返回值：0成功，<0失败


*/
int SetLORASpeed(LoraCfg *pLoraCfg)
{
			LoraCfg *pLoraCfgbuf = pLoraCfg;
      uint16_t i = 2;
			int Speedbuf = 0;  //无线信道
			char buf[120] = {0};
			char setcmdbuff[120] = {0};
			char responsebuff[120] = {0};

			
			if(pLoraCfgbuf == NULL)
			{
				  return -1;
			}
			if(pLoraCfgbuf->Speed > 8 || pLoraCfgbuf->Speed < 1)
			{
//				  printf("速度参数设置非法:%i \r\n",pLoraCfgbuf->Speed);
					return -1;
			}
			//待添加从EEPROM读取组ID，判断是否更新。
			Speedbuf = pLoraCfgbuf->Speed;
			
			while(i)
			{
				SendCmdToLora("AT");//查询模块是否进入了AT模式
				if(strstr((char*)g_uart2_buff,"OK"))
				{
					break;		
				}
				i--;
			}
			if(i == 0 && (strstr((char*)g_uart2_buff,"OK") == NULL))
			{
//				printf("未进入AT模式:%i %s  \r\n",i,(char*)g_uart2_buff);
				return -1;
			}

			sprintf(setcmdbuff, "AT+S%i",Speedbuf);	
			strcpy(responsebuff,SendCmdToLora(setcmdbuff));	
			
			sprintf(buf,"OK+S:%i",Speedbuf);

			
			if(strncmp(buf,responsebuff,strlen(buf)) == 0)
			{
//				printf("设置Lora无线速率正常 = %s",responsebuff);
				GPIO_SetBits(GPIOC,GPIO_Pin_2);//退出AT模式，保存设置参数
				
				//暂时未添加设备无线速率信息到EEPROM。
				return 0;
			
			}
			
			
}


/*
读LORA无线速率
速率范围1-8
返回值：0成功，<0失败
*/
int ReadLORASpeed(LoraCfg *pLoraCfg)
{
	
		LoraCfg *pLoraCfgbuf = pLoraCfg;
		uint16_t i = 2;
		char buf[120] = {0};
		char setcmdbuff[120] = {0};
		char responsebuff[120] = {0};
		int len= 0;
		
		
		if(pLoraCfgbuf == NULL)
		{
				return -1;
		}

		while(i)
			{
				SendCmdToLora("AT");//查询模块是否进入了AT模式
				if(strstr((char*)g_uart2_buff,"OK"))
				{
					break;		
				}
				i--;
			}
			if(i == 0 && (strstr((char*)g_uart2_buff,"OK") == NULL))
			{
//				printf("Recv,未进入AT模式:%i %s  \r\n",i,(char*)g_uart2_buff);
				return -1;
			}
			
			sprintf(setcmdbuff, "AT+S?");	
			strcpy(responsebuff,SendCmdToLora(setcmdbuff));	
			
			if(strstr(responsebuff,"OK+S:"))
			{
				pLoraCfgbuf->Speed = atoi(&responsebuff[strlen("OK+S:")]);
				if(pLoraCfgbuf->Speed > 8 || pLoraCfgbuf->Speed < 1)
				{
//					printf("读取速率不正确\r\n");
					return -1;	
				}
			
			}
			GPIO_SetBits(GPIOC,GPIO_Pin_2);//退出AT模式

			return 0;

}



/*
读LORA模块版本
更新版本参数到形参变量
返回值：0成功，<0失败
*/
int ReadLORAVersion(LoraCfg *pLoraCfg)
{
	
		LoraCfg *pLoraCfgbuf = pLoraCfg;
		uint16_t i = 2;
		char buf[120] = {0};
		char setcmdbuff[120] = {0};
		char responsebuff[120] = {0};
		int len= 0;
		
		
		if(pLoraCfgbuf == NULL)
		{
				return -1;
		}

		while(i)
			{
				SendCmdToLora("AT");//查询模块是否进入了AT模式
				if(strstr((char*)g_uart2_buff,"OK"))
				{
					break;		
				}
				i--;
			}
			if(i == 0 && (strstr((char*)g_uart2_buff,"OK") == NULL))
			{
//				printf("Recv,未进入AT模式:%i %s  \r\n",i,(char*)g_uart2_buff);
				return -1;
			}
			
			sprintf(setcmdbuff, "AT+V");	
			strcpy(pLoraCfgbuf->Version,SendCmdToLora(setcmdbuff));	
//			printf("pLoraCfgbuf->Version = %s\r\n",pLoraCfgbuf->Version);
			
			GPIO_SetBits(GPIOC,GPIO_Pin_2);//退出AT模式
	
			return 0;

}



/*
设置LORA无线发射功率 -6~22dBm
返回值：0成功，<0失败


*/
int SetLORAPower(LoraCfg *pLoraCfg)
{
			LoraCfg *pLoraCfgbuf = pLoraCfg;
      uint16_t i = 2;
			int Powerbuf = 0;  //无线功率
			char buf[120] = {0};
			char setcmdbuff[120] = {0};
			char responsebuff[120] = {0};

			
			if(pLoraCfgbuf == NULL)
			{
				  return -1;
			}
			if(pLoraCfgbuf->Power > 22 || pLoraCfgbuf->Power < -6)
			{
//				  printf("功率参数设置非法:%i \r\n",pLoraCfgbuf->Power);
					return -1;
			}
			//待添加从EEPROM读取组ID，判断是否更新。
			Powerbuf = pLoraCfgbuf->Power;
			
			while(i)
			{
				SendCmdToLora("AT");//查询模块是否进入了AT模式
				if(strstr((char*)g_uart2_buff,"OK"))
				{
					break;		
				}
				i--;
			}
			if(i == 0 && (strstr((char*)g_uart2_buff,"OK") == NULL))
			{
//				printf("未进入AT模式:%i %s  \r\n",i,(char*)g_uart2_buff);
				return -1;
			}

			sprintf(setcmdbuff, "AT+P%i",Powerbuf);	
			strcpy(responsebuff,SendCmdToLora(setcmdbuff));	
			
			sprintf(buf,"OK+P:%i",Powerbuf);

			
			if(strncmp(buf,responsebuff,strlen(buf)) == 0)
			{
//				printf("设置Lora无线功率正常 = %s",responsebuff);
				GPIO_SetBits(GPIOC,GPIO_Pin_2);//退出AT模式，保存设置参数
				
				//待添加更新设备信息到EEPROM。
				return 0;
			
			}
			
			
}




/*
读LORA无线发射功率
速率范围-6~22dBm
返回值：0成功，<0失败
*/
int ReadLORAPower(LoraCfg *pLoraCfg)
{
	
		LoraCfg *pLoraCfgbuf = pLoraCfg;
		uint16_t i = 2;
		char buf[120] = {0};
		char setcmdbuff[120] = {0};
		char responsebuff[120] = {0};
		int len= 0;
		
		
		if(pLoraCfgbuf == NULL)
		{
				return -1;
		}

		while(i)
			{
				SendCmdToLora("AT");//查询模块是否进入了AT模式
				if(strstr((char*)g_uart2_buff,"OK"))
				{
					break;		
				}
				i--;
			}
			if(i == 0 && (strstr((char*)g_uart2_buff,"OK") == NULL))
			{
//				printf("Recv,未进入AT模式:%i %s  \r\n",i,(char*)g_uart2_buff);
				return -1;
			}
			
			sprintf(setcmdbuff, "AT+P?");	
			strcpy(responsebuff,SendCmdToLora(setcmdbuff));	
			
			if(strstr(responsebuff,"OK+P:"))
			{
				pLoraCfgbuf->Power = atoi(&responsebuff[strlen("OK+P:")]);
				if(pLoraCfgbuf->Power > 22 || pLoraCfgbuf->Power < -6)
				{
//					printf("读取速率不正确\r\n");
					return -1;	
				}
			
			}
			GPIO_SetBits(GPIOC,GPIO_Pin_2);//退出AT模式
	
			return 0;

}








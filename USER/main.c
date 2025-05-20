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
#include "gpio.h"
#include "4G.h"
#include "transport.h"
#include "MQTTPacket.h"
#include "lora.h"
#include "wdt.h"
#include "ds18b20.h"

extern uint16_t Uart3RxLen;
extern uint8_t Uart3Rxbuf[UART3_BUFF_LEN];
extern uint8_t Uart3Txbuf[UART3_BUFF_LEN];
extern EC20_4G CC_EC20_4G;
extern uint16_t g_uart1_recv_len;
extern uint16_t g_uart2_recv_len;
extern uint8_t g_uart2_buff[128];

extern unsigned long g_Uptime;
extern int EC20_Conn1(char* ip, int port);
extern int MQTT_Ping(void);
extern int MQTTSerialize_publish(unsigned char* buf, int buflen, unsigned char dup, int qos, unsigned char retained, unsigned short packetid,
		MQTTString topicName, unsigned char* payload, int payloadlen);
//主函数，采用外部8M晶振，72M系统主频，可以在void SetSysClock(void)函数中选择主频率设置
unsigned char mqttRecv[512] = {0};
char cMyTopic[64]= "demo/testMq4Iot";

int main(void)
 {	
	int i;
	int iRet = 0;
	uint8_t bTmp = 0;
	float sensorVal = 0;
	int voltage = 0;
	int errCnt = 0;
	unsigned long lastPing,lastReport;
//	unsigned char mqttRecv[512] = {0};
	int sendInterval = 300;
	MQTTString topicString = MQTTString_initializer;
	 
	MQTTCfg mqttCfg = {0};
	
	char temp[64];
	delay_init();	    	//延时函数初始化,通过Systick中断实现1ms延时功能  
	//三个串口初始化
	usart3_init();
	uart1_init(9600);
	uart2_init(9600);
	 
	
	 
	//EEPROM初始化
	IIC_GPIO_Config_Init();
	IIC_Init();
	delay_ms(100);
	//测试程序
	//AT24C08_WriteOneByte(0,0x67);//0地址写入0x33 
	//AT24C08_WriteOneByte(1,0x89);//0地址写入0x33 
	//AT24C08_WriteOneByte(2,0x25);//0地址写入0x33 
	//bTmp = AT24C08_ReadOneByte(0);
	//AT24C08_ReadByte(0,3,(unsigned char*)&temp[0]);
	//printf("Read from eeprom:%x,%x,%x\r\n",temp[0],temp[1],temp[2]);
	ReadServerCfg(&mqttCfg);
	printf("MQTTCFG:\r\n addr:%s\r\n port:%d\r\n username:%s\r\n passwd:%s\r\n",mqttCfg.ServerAddr,mqttCfg.iPort,mqttCfg.UserName,mqttCfg.PassWord);
	//ADC初始化
	ADC_GPIO_Config_Init();
	ADC_Config_Init();
	 
	//GPIO初始化
	GPIO_Config_InitPB4();
	GPIO_Config_InitPB();
	
	GPIO_Config_InitPAInput();
	GPIO_Config_InitPAOutput();
	GPIO_Config_InitPCOutput();
	printf("main start.\r\n");
	WDT_Init();
	printf("WDT Init complete.\r\n");
	
	
	sprintf(temp,"demo/testMq4Iot");
	topicString.cstring = temp;
	
	
	while(1)
	{
		FeedDog();
		retry:
		sensorVal = GetLiquidDepth();
		printf("depth1:%f\r\n",sensorVal);
		
		/*
		if (0 == CC_EC20_4G.MQTT_ConnectState)
		{
			iRet = Init_4G();
			printf("Init_4G:%d\r\n",iRet);
			if (iRet < 9)
			{
				printf("init error, retry.\r\n");
				goto retry;
			}
			EC20_Conn1("mqtt-cn-em941r50s01.mqtt.aliyuncs.com", 1883);
			MQTT_Connect("GID_Demo@@@client_user000002",600,0,"GID_Demo@@@client_user000002","123456",0,NULL,NULL);
		}
		else
		{
			//if (g_Uptime%10 == 0)
			//	printf("Uptime:%ld\r\n",g_Uptime);
			if (g_Uptime%10 == 0)
			{
				TemperatuerResult();
			}
			if ((g_Uptime%65 == 0) && (g_Uptime != lastPing))
			{
				MQTT_Ping();
				printf("MQTT Ping......\r\n");
				lastPing = g_Uptime;
				if (errCnt++ >= 5)
				{
					printf("Error:Mqtt disconnect....\r\n");
					//todo:硬复位4G模块
					CC_EC20_4G.MQTT_ConnectState = 0;
				}
			}
			if ((0 == g_Uptime%sendInterval) && (g_Uptime != lastReport))
			{
				PublishLiquidInfo(0.1,(char*)"demo/testMq4Iot");
				lastReport = g_Uptime;
			}
			iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);
			if (iRet >= 0)
			{
				printf("MQTTPacket result:%d\r\n",iRet);
				if (iRet == 13)
				{
					errCnt = 0;
					
				}
				
			}
		}
		
		*/
		//GPIO和串口的测试用代码
		/*
		voltage = GetVoltage();
		printf("hello %d,%d,ee:%d,vol:%d,pa1:%d, pa0:%d, pa5:%d, PC3:%d\r\n",g_uart1_recv_len, g_uart2_recv_len,bTmp,voltage,ReadPA1(),ReadPA0(),ReadPA5(),ReadPC3());
		printf("GPIO TESTING....%s\r\n",g_uart2_buff);
		if (voltage > 100)
		{
			GPIO_SetBits(GPIOB,GPIO_Pin_0);
			GPIO_SetBits(GPIOB,GPIO_Pin_1);
			GPIO_SetBits(GPIOB,GPIO_Pin_2);
			GPIO_SetBits(GPIOB,GPIO_Pin_4);//PB4输出高
			GPIO_SetBits(GPIOB,GPIO_Pin_5);
			GPIO_SetBits(GPIOB,GPIO_Pin_6);
			GPIO_SetBits(GPIOB,GPIO_Pin_7);
			GPIO_SetBits(GPIOB,GPIO_Pin_8);
			GPIO_SetBits(GPIOB,GPIO_Pin_9);
			GPIO_SetBits(GPIOB,GPIO_Pin_12);
			GPIO_SetBits(GPIOB,GPIO_Pin_13);
			GPIO_SetBits(GPIOB,GPIO_Pin_14);
			GPIO_SetBits(GPIOB,GPIO_Pin_15);
			GPIO_SetBits(GPIOA,GPIO_Pin_6);
			GPIO_SetBits(GPIOA,GPIO_Pin_7);
			GPIO_SetBits(GPIOA,GPIO_Pin_8);
			GPIO_SetBits(GPIOA,GPIO_Pin_11);
			GPIO_SetBits(GPIOA,GPIO_Pin_12);
			
			
			GPIO_SetBits(GPIOC,GPIO_Pin_1);
			GPIO_SetBits(GPIOC,GPIO_Pin_3);
			GPIO_SetBits(GPIOC,GPIO_Pin_13);
		}
		else
		{
			GPIO_ResetBits(GPIOB,GPIO_Pin_0);
			GPIO_ResetBits(GPIOB,GPIO_Pin_1);
			GPIO_ResetBits(GPIOB,GPIO_Pin_2);
			GPIO_ResetBits(GPIOB,GPIO_Pin_4);//PB4输出低
			GPIO_ResetBits(GPIOB,GPIO_Pin_5);
			GPIO_ResetBits(GPIOB,GPIO_Pin_6);
			GPIO_ResetBits(GPIOB,GPIO_Pin_7);
			GPIO_ResetBits(GPIOB,GPIO_Pin_8);
			GPIO_ResetBits(GPIOB,GPIO_Pin_9);
			GPIO_ResetBits(GPIOB,GPIO_Pin_12);
			GPIO_ResetBits(GPIOB,GPIO_Pin_13);
			GPIO_ResetBits(GPIOB,GPIO_Pin_14);
			GPIO_ResetBits(GPIOB,GPIO_Pin_15);
			GPIO_ResetBits(GPIOA,GPIO_Pin_6);
			GPIO_ResetBits(GPIOA,GPIO_Pin_7);
			GPIO_ResetBits(GPIOA,GPIO_Pin_8);
			GPIO_ResetBits(GPIOA,GPIO_Pin_11);
			GPIO_ResetBits(GPIOA,GPIO_Pin_12);
			
			
			GPIO_ResetBits(GPIOC,GPIO_Pin_1);
			GPIO_ResetBits(GPIOC,GPIO_Pin_3);
			GPIO_ResetBits(GPIOC,GPIO_Pin_13);
			
		}
		FeedDog();
		if (ReadPC3() == 1)
		{
			//SendCmdToLora("AT");
			
			printf("Send data to LORA\r\n");
			memset(temp,0,sizeof(temp));
			sprintf(temp,"uart2 recvlen:%d\r\n",g_uart2_recv_len);
			for(i=0; i< strlen(temp); i++)
			{
				USART_SendData(USART2,temp[i]);
				while (RESET == USART_GetFlagStatus(USART2, USART_FLAG_TC));//发送完成判断
			}
		}
		*/
		
		delay_ms(100);//等待100ms
	}
 }


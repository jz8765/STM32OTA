#include "4G.h"
#include "uart.h"
#include "sys.h"
#include <stdio.h>
#include <string.h>
#include <delay.h>
#include "MQTTPacket.h"

extern int transport_sendPacketBuffer(/*int sock, */unsigned char* buf, int buflen);
extern uint8_t Uart3Txbuf[UART3_BUFF_LEN];//发送缓冲

char* SendATCmd(char* cmdBuff, int timeout, char* expStr)
{
	char* recv = NULL;
	if(cmdBuff)
	{
		printf("send cmd:%s",cmdBuff);
		Uart3Recv_Clear();//发送前清除一下接收缓存
		usart3_send((unsigned char*)cmdBuff, strlen(cmdBuff));
		recv = usart3_recv(timeout, expStr);
	}
	else
	{
		return NULL;
	}
	if(recv)
	{
		printf("recv cmd:%s",recv);
	}
	return recv;
}

extern uint16_t Uart3ParseBegin;
uint16_t Init_4G(void)
{
	/*
	初始化状态：
	0：未初始化
	1：AT交互正常
	*/
	int initState = 0;
	char cmdBuff[512] = {0};
	char* recv = NULL;
	Uart3ParseBegin = 0;
	
	GPIO_ResetBits(GPIOC,GPIO_Pin_0);//PC.0控制4G模块是否供电
	delay_ms(300);
	GPIO_SetBits(GPIOC,GPIO_Pin_0);
	delay_ms(5000);
	
	sprintf(cmdBuff, "AT\r\n");
	recv = SendATCmd(cmdBuff,3000,"OK");
	if (NULL != recv)
	{
		initState = 1;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	
	sprintf(cmdBuff, "AT+CPIN?\r\n");
	recv = SendATCmd(cmdBuff,3000,"+CPIN: READY");
	if (NULL != recv)
	{
		initState = 2;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	
	sprintf(cmdBuff, "AT+CREG?\r\n");
	recv = SendATCmd(cmdBuff,3000,"+CREG: 0,1");
	if (NULL != recv)
	{
		initState = 3;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	
	sprintf(cmdBuff, "AT+QICSGP=1,1,\"CMNET\",\"\",\"\",1\r\n");
	recv = SendATCmd(cmdBuff,3000, "OK");
	if (NULL != recv)
	{
		initState = 4;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	
	sprintf(cmdBuff, "AT+QICLOSE=0\r\n");
	recv = SendATCmd(cmdBuff,3000,"OK");
	if (NULL != recv)
	{
		initState = 5;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	
	sprintf(cmdBuff, "AT+COPS?\r\n");
	recv = SendATCmd(cmdBuff,3000,"+COPS: 0,0");
	if (NULL != recv)
	{
		initState = 6;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	
	sprintf(cmdBuff, "AT+CCID\r\n");
	recv = SendATCmd(cmdBuff,3000,"+CCID: ");
	if (NULL != recv)
	{
		initState = 7;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	
	
	sprintf(cmdBuff, "AT+QICLOSE=0\r\n");
	recv = SendATCmd(cmdBuff,3000,"OK");
	if (NULL != recv)
	{
		initState = 8;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	
	sprintf(cmdBuff, "AT+QIACT?\r\n");
	recv = SendATCmd(cmdBuff,3000, "OK");
	if (NULL != recv)
	{
		initState = 9;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
	printf("initState:%d\r\n",initState);

	return initState;
}

//向某个 topic发送消息
int PublishMsg(char* topic, char* msg)
{
	int iLen = 0;
	MQTTString topicString = MQTTString_initializer;
	topicString.cstring = topic;
	iLen = MQTTSerialize_publish(Uart3Txbuf, UART3_BUFF_LEN, 0, 0, 0, 0, topicString, (unsigned char*)msg, strlen(msg));
	transport_sendPacketBuffer(Uart3Txbuf,iLen);
	return 0;
}


int PublishLiquidInfo(float val, char* topic)
{
	char msgBuf[256] = {0};
	//TODO:读取设备ID
	snprintf(msgBuf,sizeof(msgBuf),"{\"ID\":\"GID_Demo@@@client_user000022\",\"upload_time\":\"5\",\"wake_time\":\"5\",\"version\":\"1.0\",\"params\":{\"Liquid\":{\"value\":%f},\"BAT\":{\"value\":100},\"RSSI\":{\"value\":31}}}",val);
	PublishMsg(topic,msgBuf);
}
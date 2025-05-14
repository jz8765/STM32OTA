#include "4G.h"
#include "uart.h"
#include "sys.h"
#include <stdio.h>
#include <string.h>
#include <delay.h>
#include "MQTTPacket.h"
#include "transport.h"
#include "myrtc.h"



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
	recv = SendATCmd(cmdBuff,6000,"+CREG: 0,1");
	if (NULL != recv)
	{
		initState = 3;
	}
	else
	{
		return initState;
	}
	delay_ms(400);
//		sprintf(cmdBuff, "AT+CSQ?\r\n");
//	recv = SendATCmd(cmdBuff,3000,"+CREG: 0,1");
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
	printf("MQTTSerialize_publish  = %s UART3_BUFF_LEN = %d strlen(msg) = %d\r\n",msg,UART3_BUFF_LEN,strlen(msg));
	transport_sendPacketBuffer(Uart3Txbuf,iLen);
	return 0;
}
//向某个 topic发送消息,增加了报文长度形参
int PublishMsg2(char* topic, char* msg,int len)
{
	int iLen = 0;
	MQTTString topicString = MQTTString_initializer;
	topicString.cstring = topic;
	iLen = MQTTSerialize_publish(Uart3Txbuf, UART3_BUFF_LEN, 0, 0, 0, 0, topicString, (unsigned char*)msg, len);
	printf("MQTTSerialize_publish  = %s UART3_BUFF_LEN = %d len = %d iLen = %d\r\n",msg,UART3_BUFF_LEN,len,iLen);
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
/*
功能：登录服务器
参数：topic 订阅主题
			LogMessage 登录报文
			result 登录结果
*/
int LoginOnServer(char* topic,MqttMessageStruct *LogMessage,int *pLogResult)
{
		int iRet;
		char msgBuf[256] = {0};
		DevInfo DevInfobuff = {0};
		MqttMessageStruct Messagebuf;
		MqttMessageStruct Messagebuf1;
		ParseMqttcmdStruct parsebuf;
		int ilen = 0;
		myrtc_struct myrtc_time;
		

		if(LogMessage == NULL)
		{
				return -1;
		}
		Messagebuf.cBegin = LogMessage->cBegin;
		Messagebuf.iMessageID = LogMessage->iMessageID;
		Messagebuf.iFunctionCode = LogMessage->iFunctionCode;
		memcpy(Messagebuf.deviceNO,LogMessage->deviceNO,strlen(LogMessage->deviceNO)+1);		
		Messagebuf.uiTimeStamp =LogMessage->uiTimeStamp;
		
		Messagebuf.cTotalPackagesNum = LogMessage->cTotalPackagesNum;
		Messagebuf.cCurrentPackageNum = LogMessage->cCurrentPackageNum;
		memcpy(Messagebuf.cJsonMessage,LogMessage->cJsonMessage,strlen(LogMessage->cJsonMessage)+1);
		Messagebuf.CRC16 = 0;
		
		
		MyRTC_ReadTime(&myrtc_time);
		Messagebuf.uiTimeStamp = myrtc_time.rtc_time_stamp;

		MessageOrderToMQTT(&Messagebuf,msgBuf,&ilen);


		PublishMsg2(topic,msgBuf,ilen);
		
		iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);
		if (iRet >= 0)
		{	
			
				Parse_Message_From_Server((char*)mqttRecv,sizeof(mqttRecv),&Messagebuf1);
				if(strncmp(Messagebuf1.deviceNO,Messagebuf.deviceNO,strlen(Messagebuf.deviceNO)) == 0 || Messagebuf1.iFunctionCode == Messagebuf.iFunctionCode)
				{
						Parse_Mqttcmd((uint8_t*)Messagebuf1.cJsonMessage,Messagebuf1.iFunctionCode,&parsebuf);
						*pLogResult = parsebuf.Result;
				}
				return 0;		
		}
		return 0;
}


void Open_4G_Device(void)
{
		GPIO_WriteBit(GPIOC, GPIO_Pin_0,Bit_SET);

}


void Reset_4G_Device(void)
{
		GPIO_WriteBit(GPIOC, GPIO_Pin_0,Bit_RESET);
		delay_ms(100);
		GPIO_WriteBit(GPIOC, GPIO_Pin_0,Bit_SET);
}

//处理接收到的报文
int Processing_Message(char*Message,int len)
{
	MqttMessageStruct MessageBuff;
	
	if(Message == NULL)
	{
		return -1;
	
	}
	
	Parse_Message_From_Server(Message,len,&MessageBuff);
	
	if(MessageBuff.cBegin == MESSAGEHEAD)
	{
		
	//待添加处理逻辑
	
	}
	
	
	
}	

int Send_HeartBeat(char* topic,int *pHeardBeatResult)
{
	  char RequestJson[64];
	  char msgBuf[128] = {0};
	  DevInfo DevInfobuff = {0};
	  MqttMessageStruct Messagebuf;
	  myrtc_struct myrtc_time;
	  int ilen = 0;
		int iRet =0;
		MqttMessageStruct Messagebuf1;
		ParseMqttcmdStruct parsebuf;
	 
		if(pHeardBeatResult == NULL)
		{
				return -1;
		}
		
		Messagebuf.cBegin = MESSAGEHEAD;
		Messagebuf.iMessageID = 1;
		Messagebuf.iFunctionCode = HEARTBEAT;
	  ReadDevInfo(&DevInfobuff);
		memcpy(Messagebuf.deviceNO,DevInfobuff.cDeviceId,strlen(DevInfobuff.cDeviceId)+1);		
		
		
		Messagebuf.cTotalPackagesNum = 1;
		Messagebuf.cCurrentPackageNum = 1;
	  RequestJsonData(HEARTBEAT,RequestJson);
		memcpy(Messagebuf.cJsonMessage,RequestJson,strlen(RequestJson)+1);
		Messagebuf.CRC16 = 0;
	  MyRTC_ReadTime(&myrtc_time);
    Messagebuf.uiTimeStamp =myrtc_time.rtc_time_stamp;
	
	  MessageOrderToMQTT(&Messagebuf,msgBuf,&ilen);
		
    PublishMsg2(topic,msgBuf,ilen);
		
		iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);
		if (iRet >= 0)
		{	
			
				Parse_Message_From_Server((char*)mqttRecv,sizeof(mqttRecv),&Messagebuf1);
				if(strncmp(Messagebuf1.deviceNO,Messagebuf.deviceNO,strlen(Messagebuf.deviceNO)) == 0 || Messagebuf1.iFunctionCode == Messagebuf.iFunctionCode)
				{
						Parse_Mqttcmd((uint8_t*)Messagebuf1.cJsonMessage,Messagebuf1.iFunctionCode,&parsebuf);
						*pHeardBeatResult = parsebuf.Result;
				}
				return 0;		
		}



}

/*
功能：变送器发送请求获取配置信息
参数：topic 订阅主题
			pGetInfoResult 获取的参数信息
*/
int Send_Get_Deviceinfo_Req(char* topic,ParseMqttcmdStruct *pGetInfoResult)
{
	  char RequestJson[64];
	  char msgBuf[128] = {0};
	  DevInfo DevInfobuff = {0};
	  MqttMessageStruct Messagebuf;
	  myrtc_struct myrtc_time;
	  int ilen = 0;
		int iRet =0;
		int i = 0;
		MqttMessageStruct Messagebuf1;
		ParseMqttcmdStruct parsebuf;
		
		
		if(pGetInfoResult == NULL)
		{
				return -1;
		}
	 
		Messagebuf.cBegin = MESSAGEHEAD;
		Messagebuf.iMessageID = 1;
		Messagebuf.iFunctionCode = GET_DEVICE_INFO;
	  ReadDevInfo(&DevInfobuff);
		memcpy(Messagebuf.deviceNO,DevInfobuff.cDeviceId,strlen(DevInfobuff.cDeviceId)+1);		
		
		
		Messagebuf.cTotalPackagesNum = 1;
		Messagebuf.cCurrentPackageNum = 1;
	  RequestJsonData(GET_DEVICE_INFO,RequestJson);
		memcpy(Messagebuf.cJsonMessage,RequestJson,strlen(RequestJson)+1);
		Messagebuf.CRC16 = 0;
	  MyRTC_ReadTime(&myrtc_time);
    Messagebuf.uiTimeStamp =myrtc_time.rtc_time_stamp;
	
	  MessageOrderToMQTT(&Messagebuf,msgBuf,&ilen);
		
    PublishMsg2(topic,msgBuf,ilen);
		
		iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);
		if (iRet >= 0)
		{	
			
				Parse_Message_From_Server((char*)mqttRecv,sizeof(mqttRecv),&Messagebuf1);
				if(strncmp(Messagebuf1.deviceNO,Messagebuf.deviceNO,strlen(Messagebuf.deviceNO)) == 0 || Messagebuf1.iFunctionCode == Messagebuf.iFunctionCode)
				{
						Parse_Mqttcmd((uint8_t*)Messagebuf1.cJsonMessage,Messagebuf1.iFunctionCode,&parsebuf);
						if(parsebuf.Result == 1)
						{
									pGetInfoResult->interval = parsebuf.interval;
									for(i = 0; i < 10; i++)
									{
										memcpy(pGetInfoResult->subdevNO[i],parsebuf.subdevNO[i],strlen(parsebuf.subdevNO[i]));
									
									}
									
						}
				}
				return 0;		
		}



}


/*
功能：主变送器发送自身和从设备数据信息到服务器

*/
int Send_Date_Req(char* topic,int *pReportDateResult)
{
	  char RequestJson[64];
	  char msgBuf[128] = {0};
	  DevInfo DevInfobuff = {0};
	  MqttMessageStruct Messagebuf;
	  myrtc_struct myrtc_time;
	  int ilen = 0;
		int iRet =0;
		MqttMessageStruct Messagebuf1;
		ParseMqttcmdStruct parsebuf;
	 
		Messagebuf.cBegin = MESSAGEHEAD;
		Messagebuf.iMessageID = 1;
		Messagebuf.iFunctionCode = DATA_REPORT;
	  ReadDevInfo(&DevInfobuff);
		memcpy(Messagebuf.deviceNO,DevInfobuff.cDeviceId,strlen(DevInfobuff.cDeviceId)+1);		
		
		
		Messagebuf.cTotalPackagesNum = 1;
		Messagebuf.cCurrentPackageNum = 1;
	  RequestJsonData(DATA_REPORT,RequestJson);
		memcpy(Messagebuf.cJsonMessage,RequestJson,strlen(RequestJson)+1);
		Messagebuf.CRC16 = 0;
	  MyRTC_ReadTime(&myrtc_time);
    Messagebuf.uiTimeStamp =myrtc_time.rtc_time_stamp;
	
	  MessageOrderToMQTT(&Messagebuf,msgBuf,&ilen);
		
    PublishMsg2(topic,msgBuf,ilen);
		
		iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);
		if (iRet >= 0)
		{	
			
				Parse_Message_From_Server((char*)mqttRecv,sizeof(mqttRecv),&Messagebuf1);
				if(strncmp(Messagebuf1.deviceNO,Messagebuf.deviceNO,strlen(Messagebuf.deviceNO)) == 0 || Messagebuf1.iFunctionCode == Messagebuf.iFunctionCode)
				{
						Parse_Mqttcmd((uint8_t*)Messagebuf1.cJsonMessage,Messagebuf1.iFunctionCode,&parsebuf);
						*pReportDateResult = parsebuf.Result;
				}
				return 0;		
		}



}



























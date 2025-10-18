#include "4G.h"
#include "uart.h"
#include "sys.h"
#include <stdio.h>
#include <string.h>
#include <delay.h>
#include "MQTTPacket.h"
#include "transport.h"
#include "myrtc.h"
#include "wdt.h"


extern int transport_sendPacketBuffer(/*int sock, */unsigned char* buf, int buflen);
extern uint8_t Uart3Txbuf[UART3_BUFF_LEN];//发送缓冲
char gGetinfoFlag = 1;//设备从服务器获取配置使能标志位。1 可以获取，0禁止获取。
extern unsigned char mqttRecv[5];
#define SINGLE_SUB_MSGID 1003

char* SendATCmd(char* cmdBuff, int timeout, char* expStr)
{
	char* recv = NULL;
	if(cmdBuff)
	{
		//printf("send cmd:%s",cmdBuff);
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
		//printf("recv cmd:%s",recv);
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
	vTaskDelay(300);
	FeedDog();
	GPIO_SetBits(GPIOC,GPIO_Pin_0);
	printf("4G init start 1\r\n");
	vTaskDelay(1000);//延时5秒等待模块上电后稳定，否则会出现AT+CPIN?指令无响应
	FeedDog();
	printf("4G init start 2\r\n");
	vTaskDelay(1000);
	FeedDog();
	printf("4G init start 3\r\n");
	vTaskDelay(1000);
	FeedDog();
	printf("4G init start 4\r\n");
	vTaskDelay(1000);
	FeedDog();
	printf("4G init start 5\r\n");
	vTaskDelay(1000);
	FeedDog();
	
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
	//FeedDog();
	//vTaskDelay(400);
	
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
	//vTaskDelay(400);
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
	//vTaskDelay(400);
	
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
	//vTaskDelay(400);
	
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
	//FeedDog();
	//vTaskDelay(400);
	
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
	//vTaskDelay(400);
	
		FeedDog();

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
	//vTaskDelay(400);
	FeedDog();
	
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
	//vTaskDelay(400);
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
	if(iLen <= 0)
	{
			return -1;
	}
	printf("MQTTSerialize_publish  = %s UART3_BUFF_LEN = %d len = %d iLen = %d\r\n",msg,UART3_BUFF_LEN,len,iLen);
	transport_sendPacketBuffer(Uart3Txbuf,iLen);
	return 0;
}

int Subscribe(char* topic)
{
	MQTTString topicString = MQTTString_initializer;
	int ret = 0;
	int req_qos = 0;
	
	topicString.cstring = (char*)topic;
	ret = MQTTSerialize_subscribe(Uart3Txbuf, UART3_BUFF_LEN, 0, SINGLE_SUB_MSGID, 1, &topicString, &req_qos);
	ret = transport_sendPacketBuffer(Uart3Txbuf, ret);
	return ret;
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
		vTaskDelay(100);
		GPIO_WriteBit(GPIOC, GPIO_Pin_0,Bit_SET);
}

//处理接收到的报文
int Processing_Message(char* topic)
{
	MqttMessageStruct MessageBuff;
	char Responsebuff[128];
	int iRet;
	MqttMessageStruct Messagebuf;
	myrtc_struct myrtc_time;
	int ilen = 0;
	char msgBuf[256] = {0};
	DevInfo DevInfobuff = {0};
	int i,j =0;
	
	
	iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);

	if (iRet <= 0)
	{printf("处理接收到的报文= %d\r\n",iRet);
				return -1;							
						
	}

	Parse_Message_From_Server((char*)mqttRecv,512,&MessageBuff);
	
	if(MessageBuff.cBegin != MESSAGEHEAD)
	{
		return -1;
	
	}
	if(MessageBuff.cTotalPackagesNum < MessageBuff.cCurrentPackageNum)
	{
		  //回复result 0  
			return -1;
	
	}
	if(MessageBuff.cTotalPackagesNum > MessageBuff.cCurrentPackageNum)//多包处理
	{
		//1、循环接收多个报文 2、存储报文 3、解析报文 4、处理报文 5、动作且回复 6、异常处理   实现多个报文协议后实现此处逻辑
		
		
	
	}
	if(MessageBuff.cTotalPackagesNum == MessageBuff.cCurrentPackageNum)//一个包处理
	{
			ReadDevInfo(&DevInfobuff);
			if(strncmp(DevInfobuff.cDeviceId,MessageBuff.deviceNO,strlen(MessageBuff.deviceNO)) == 0)
			{
					memcpy(Messagebuf.deviceNO,DevInfobuff.cDeviceId,strlen(DevInfobuff.cDeviceId)+1);
				  j = 1;
			}
			else{
					for(i = 0; i < 10 ; i++)
					{
						if(strncmp(DevInfobuff.cSlaveDeviceId[i],MessageBuff.deviceNO,strlen(MessageBuff.deviceNO)) == 0)
						{
								memcpy(Messagebuf.deviceNO,DevInfobuff.cDeviceId,strlen(DevInfobuff.cDeviceId)+1);
								j = 1;
								break;		
						}

					}
			
			}
			if(j != 1)
			{
					return -1;
			}



				ResponseJsonData(MessageBuff.cJsonMessage,MessageBuff.iFunctionCode,Responsebuff);
				Messagebuf.cBegin = MESSAGEHEAD;
				Messagebuf.iMessageID = 1;
				Messagebuf.iFunctionCode = MessageBuff.iFunctionCode+10000;
				
						
				
				
				Messagebuf.cTotalPackagesNum = 1;
				Messagebuf.cCurrentPackageNum = 1;
				memcpy(Messagebuf.cJsonMessage,Responsebuff,strlen(Responsebuff)+1);
				Messagebuf.CRC16 = 0;
				
				
				MyRTC_ReadTime(&myrtc_time);
				Messagebuf.uiTimeStamp = myrtc_time.rtc_time_stamp;

				MessageOrderToMQTT(&Messagebuf,msgBuf,&ilen);
				PublishMsg2(topic,msgBuf,ilen);

	}
	
	
		return 0;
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
		
		if(topic == NULL)
		{
				return -1;
		
		}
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
						else{
								return -1;
						}
				}
						
		}
		else{
				return -1;
		}

		return 0;

}

int GetQOS()
{
	char* respond = SendATCmd("AT+CSQ\r\n",3000,"CSQ");
	int i = 0;
	int len = strlen(respond);
	int iQOS = 0;
	//printf("CSQ RESPOND:%s\r\n",respond);
	for(i=0; i<len; i++)
	{
		if (respond[i] == ',')
			break;
		if ((respond[i] >= '0') && (respond[i]<= '9'))
		{
			iQOS = iQOS*10+respond[i]-'0';
		}
	}
	//printf("GetQOS:%d\r\n",iQOS);
	return iQOS;
}

int PublishMQTTMsg(char* topic, unsigned char* pData, int iDataLen)
{
	//topic:equip_req
	char cmdBuff[128] = {0};
	snprintf(cmdBuff,sizeof(cmdBuff),"AT+QMTPUBEX=0,0,0,0,\"%s\",%d\r\n",topic,iDataLen);
	if (NULL != SendATCmd(cmdBuff,3000,">"))
	{
		usart3_send(pData,iDataLen);
		return 0;
	}
	else
	{
		printf("%s:%d Publish MQTT Msg error.\r\n",__func__,__LINE__);
		return -1;
	}
}



























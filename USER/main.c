/*****************************************************************************
  ????: main.c
  ×÷??: Zhengyu https://gzwelink.taobao.com
  °?±?: V1.0.0
  ?±??: 20200401
	???¨:MINI-STM32F103RCT6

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
#include "oled.h"
#include "cJSON.h"
#include "protocol.h"
#include "relay.h"
#include "led.h"
#include "myrtc.h"
#include "switching.h"

extern uint16_t Uart3RxLen;
extern uint8_t Uart3Rxbuf[UART3_BUFF_LEN];
extern uint8_t Uart3Txbuf[UART3_BUFF_LEN];
extern EC20_4G CC_EC20_4G;
extern uint16_t g_uart1_recv_len;
extern uint16_t g_uart2_recv_len;
extern uint8_t g_uart2_buff[128];
extern char gGetinfoFlag;

extern unsigned long g_Uptime;
extern int EC20_Conn1(char* ip, int port);
extern int MQTT_Ping(void);
extern int MQTTSerialize_publish(unsigned char* buf, int buflen, unsigned char dup, int qos, unsigned char retained, unsigned short packetid,
		MQTTString topicName, unsigned char* payload, int payloadlen);
extern int flag;
uint16_t flag10ms = 0 ;			
uint16_t flag10mscount =0;		
uint16_t flag100ms =0;			
uint16_t flag100mscount=0;			
uint16_t flag1s=0;			
uint16_t flag1scount=0;			
uint16_t flag110s=0;			
//主函数，采用外部8M晶振，72M系统主频，可以在void SetSysClock(void)函数中选择主频率设置
unsigned char mqttRecv[512] = {0};
char cMyTopic[64];
MQTTCfg  gMqttCfg = {0};
DevInfo  gDevInfo = {0}; 
LiquidAlarmInfo gLiquidAlarmInfoBuff = {0};
int Task_Processing(void);
int Slave_Task_Processing(void);

int main(void)
 {	
	float fDepthValue =0;
	float  fTemp18B20 =0;
//调试用
//	 	DevInfo DevInfobuff ={"e_100_000059",121,1,10,"Y011253A0001","Y011253A0002","Y011253A0003","Y011253A0004","Y011253A0005","Y011253A0006","Y011253A0007","Y011253A0008","Y011253A0009","Y011253A0010","GID_Equip"};
//    DevInfo DevInfobuff_read;
//	  MQTTCfg pMqttCfg = {"mqtt-cn-em941r50s01.mqtt.aliyuncs.com",1883,"e_100_000059","123456","demo/testMq4Iot","GID_Equip"};
//	  MQTTCfg rMqttCfg;
//		LiquidAlarmInfo pInfo = {5,4,2};
//		LoraCfg pLoraCfg;
//调试用	 */

	delay_init();	    	//延时函数初始化,通过Systick中断实现1ms延时功能  
	//三个串口初始化
	usart3_init();
	uart1_init(9600);
	uart2_init(9600);

	
	 
	//EEPROM初始化
	IIC_GPIO_Config_Init();
	IIC_Init();

	//ADC初始化
	ADC_GPIO_Config_Init();
	ADC_Config_Init();

	//GPIO初始化
	GPIO_Config_InitPB4();
	GPIO_Config_InitPB();

	GPIO_Config_InitPAInput();
	GPIO_Config_InitPAOutput();
	GPIO_Config_InitPCOutput();
	OLED_Init();
	OLED_ShowString(20, 24, "易 点 消 防", OLED_8X16);
	OLED_Update();
	Init18B20_GPIO();
	MyRTC_Init();
	
	printf("main start.\r\n");
	WDT_Init();
	printf("WDT Init complete.\r\n");
	
	


//WriteDevInfo(&DevInfobuff);
//WriteServerCfg(&pMqttCfg);
//WriteLiquidAlarmInfo(&pInfo);
	ReadDevInfo(&gDevInfo);
	ReadServerCfg(&gMqttCfg);
	ReadLiquidAlarmInfo(&gLiquidAlarmInfoBuff);
//	ReadLORAChn(&pLoraCfg);
	gFlagMaster = gDevInfo.iIsMaster;
	memcpy(cMyTopic,gMqttCfg.ServerTopic,strlen(gMqttCfg.ServerTopic));
	
	printf("主cDeviceId = %s\r\n",gDevInfo.cDeviceId);
	printf("主iReportInterval = %d\r\n",gDevInfo.iReportInterval);
	printf("主iIsMaster = %d\r\n",gDevInfo.iIsMaster);
	printf("主cSlaveNum = %d\r\n",gDevInfo.cSlaveNum);
  printf("主cMqttGroup = %s\r\n",gDevInfo.cMqttGroup);


	printf("11ServerAddr = %s\r\n",gMqttCfg.ServerAddr);
	printf("11iPort = %d\r\n",gMqttCfg.iPort);
	printf("11UserName = %s\r\n",gMqttCfg.UserName);
	printf("11PassWord = %s\r\n",gMqttCfg.PassWord);
	printf("11ServerTopic = %s\r\n",gMqttCfg.ServerTopic);
	printf("11MqttGroup = %s\r\n",gMqttCfg.MqttGroup);


	printf("iDownThreshold = %d\r\n",gLiquidAlarmInfoBuff.iDownThreshold);
	printf("iRange = %d\r\n",gLiquidAlarmInfoBuff.iRange);
	printf("iUpThreshold = %d\r\n",gLiquidAlarmInfoBuff.iUpThreshold);

    OLED_Clear();
		for(int i = 0; i < 4; i++)
		{
				fDepthValue = GetLiquidDepth();
				fTemp18B20 = DS18B20_Get_Temp();
								 
		}	
		OLED_ShowString(0, 0, "深度", OLED_8X16);
		OLED_ShowString(34, 0, ":", OLED_8X16);
		OLED_ShowFloatNum(42, 0, fDepthValue, 3, 3,OLED_8X16);
		OLED_ShowString(110, 0, "cm", OLED_8X16);
		
		OLED_ShowString(0, 18, "温度：", OLED_8X16);
		OLED_ShowString(34, 18, ":", OLED_8X16);
		OLED_ShowFloatNum(42, 18, fTemp18B20, 3, 3,OLED_8X16);
		OLED_ShowString(110, 18, "℃", OLED_8X16);
		
		OLED_ShowString(0, 36, "状态", OLED_8X16);
		OLED_ShowString(34, 36, ":", OLED_8X16);
		OLED_ShowString(44, 36, "未连接", OLED_8X16);
		
		OLED_Update();

	while(1)
	{
		FeedDog();

		if(gFlagMaster)
		{		
			Task_Processing();		
		}
		else
		{
			//从设备处理逻辑：1、定时采集数据 2、数据上报给主设备 3、接收主设备下发的命令并处理
			Slave_Task_Processing();
		}
		
	}

 }


 
 
 /*

主设备 1、连接服务器  2、数据交互 3、定时采集数据包括从机 4、与从机交互 5、心跳保持
 
 */
int Task_Processing(void)
 {
      int i,j = 0;
	    char cClientID[64];
	    int iRet = 0;
	    int times = 10;
 	    unsigned long lastPing,lastReport;
	 	  static int errCnt = 0;
	   	MqttMessageStruct  MessageBuff;
	    DevInfo DevInfobuff;
	    static int LogResult =-1;
	    int HeardBeatResult = -1;
			myrtc_struct myrtc_time;
	 	  int sendInterval = 120;
			ParseMqttcmdStruct GetInfoResult;
	 	  float depthVal = 0;
	    float temperature = 0;
	    SwitchingStruct Switch_CmdBuff;
	    LiquidAlarmInfo LiquiInfo;
	    char cJsonMessagebuff[128] = {0};
	 
	 		char msgBuf[256];
			MqttMessageStruct Messagebuf;
			int ilen = 0;
			ParseMqttcmdStruct parsebuf;

			sendInterval = gDevInfo.iReportInterval;
			sprintf(cClientID,"%s@@@%s",gDevInfo.cMqttGroup,gDevInfo.cDeviceId);
			if(0 == CC_EC20_4G.MQTT_ConnectState)
			{
					do{
							iRet = Init_4G();
							printf("Init_4G:%d\r\n",iRet);
							times--;
							if( times == 0)
							{
								goto leave;
							}
					}while(iRet < 9);
					if(EC20_Conn1(gMqttCfg.ServerAddr, gMqttCfg.iPort) == 1)
					{
						 OLED_ShowString(44, 36, "已连接", OLED_8X16);						
						 OLED_Update();
						 printf("EC20_Conn1l连接成功\r\n");
						 FeedDog();
					}
					else{
							OLED_ShowString(44, 36, "未连接", OLED_8X16);						
							OLED_Update();	
							FeedDog();						
					}			
					if(MQTT_Connect(cClientID,600,0,cClientID,gMqttCfg.PassWord,0,NULL,NULL) < 0)
					{
						goto leave;			
					}
					
					//连接成功，先发一次数据
					Messagebuf.cBegin = MESSAGEHEAD;
					Messagebuf.iMessageID = 1;
					Messagebuf.iFunctionCode = DATA_REPORT;
					memcpy(Messagebuf.deviceNO,gDevInfo.cDeviceId,strlen(gDevInfo.cDeviceId)+1);		
										
									
					Messagebuf.cTotalPackagesNum = 1;
					Messagebuf.cCurrentPackageNum = 1;

					if(RequestJsonData(DATA_REPORT,cJsonMessagebuff) == -1)
					{
							return -1;
					}

					memcpy(Messagebuf.cJsonMessage,cJsonMessagebuff,strlen((const char*)cJsonMessagebuff)+1);
					Messagebuf.CRC16 = 0;
					MyRTC_ReadTime(&myrtc_time);
					Messagebuf.uiTimeStamp =myrtc_time.rtc_time_stamp;
					if(MessageOrderToMQTT(&Messagebuf,msgBuf,&ilen) == 0)
					{
							if(PublishMsg2(cMyTopic,msgBuf,ilen) != 0)
							{
									printf("first send data fail\r\n");
									return -1;
							}
					}		
					
			}
				
//	 		 ReadDevInfo(&DevInfobuff);
//	     if(LogResult != 1)
//			 {          printf("！！！！！！！！！！开始！！！！！！！！！！\r\n");
//									MessageBuff.cBegin = MESSAGEHEAD;
//									MessageBuff.iMessageID = 12345678;
//									MessageBuff.iFunctionCode = LOGON;
//									memcpy(MessageBuff.deviceNO,DevInfobuff.cDeviceId,strlen(DevInfobuff.cDeviceId)+1);																				
//									MessageBuff.cTotalPackagesNum = 1;
//									MessageBuff.cCurrentPackageNum = 1;
//									RequestJsonData(LOGON,temp);
//									memcpy(MessageBuff.cJsonMessage,temp,strlen(temp)+1);
//									MessageBuff.CRC16 = 0;
//									MyRTC_ReadTime(&myrtc_time);
//									MessageBuff.uiTimeStamp =myrtc_time.rtc_time_stamp;
//								  LoginOnServer(cMyTopic,&MessageBuff,&LogResult);
//									if(LogResult == 1)
//									{
//											printf("！！！！！！！！！！登录服务器成功！！！！！！！！！！\r\n");
//									}
//									else{
//											printf("！！！！！！！！！！登录服务器失败！！！！！！！！！！\r\n");
//											Reset_4G_Device();
////							        CC_EC20_4G.MQTT_ConnectState = 0;
////										  LogResult = -1; 
////											return -1;
//											
//									}												
//																
//									LogResult = 1; 
//			 }

////登录成功后获取设备信息
//			    if(LogResult == 1 && gGetinfoFlag == 1 )
//					{
//							if(Send_Get_Deviceinfo_Req(cMyTopic,&GetInfoResult) == 0)
//							{
//								sendInterval = GetInfoResult.interval;
//								for(i = 0; i < GetInfoResult.cTotalSub; i++)
//								{
//									memcpy(DevInfobuff.cSlaveDeviceId[i],GetInfoResult.subdevNO[i],strlen(GetInfoResult.subdevNO[i]));
//									WriteDevInfo(&DevInfobuff);
//									//待添加液位，压力信息给从机
//									
//									
//								}
//								gGetinfoFlag = 0;
//								
//							}
//							else{
//								gGetinfoFlag = 1;
//									
//							}
//							
//					
//					}
	 
	 
					if (g_Uptime%11 == 0&& g_Uptime != lastPing && flag == 1)
					{   
						  lastPing = g_Uptime;
							flag = 0;
						  printf("g_Uptime = %ld  lastPing= %ld !!!11s!!!!!!!!!!!!!!!!\r\n",g_Uptime,lastPing);
//							Flag_Open_Led1min -= 10;
//							if(Flag_Open_Led1min == 0)//1分钟后熄灭LED
//							{
//								Close_Led();
//							
//							}
						OLED_ShowFloatNum(42, 0, GetLiquidDepth(), 3, 3,OLED_8X16);
						OLED_ShowFloatNum(42, 18, DS18B20_Get_Temp(), 3, 3,OLED_8X16);
						OLED_Update();
						
					}
					if ((g_Uptime%65 == 0) && (g_Uptime != lastPing)&& flag == 1)//65
					{
						lastPing = g_Uptime;
						flag = 0;
						printf("g_Uptime = %ld  lastPing= %ld !!!65S!!!!!!!!!!!!!!!!\r\n",g_Uptime,lastPing);
						MQTT_Ping();
						iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);
						if (iRet >= 0)
						{		
								printf("MQTT Ping！！！！！！！！！！！！！......errCnt = %d\r\n",errCnt);
								errCnt = 0;	
						}
						printf("MQTT Ping......errCnt = %d\r\n",errCnt);
						if (errCnt++ >= 5)
						{
							printf("Error:Mqtt disconnect....\r\n");
							//todo:硬复位4G模块
							while(g_Uptime-lastPing <4);
						}
					}
						
//						printf("MQTT Ping......!!!!!!!!!!!!!!!!\r\n");	
//						printf("errCnt!!!!!!!!!!!!!!!! = %d\r\n",errCnt);
						
//						if (errCnt >= 5)
//						{
//							printf("Error:Mqtt disconnect....\r\n");
//							Reset_4G_Device();
//							CC_EC20_4G.MQTT_ConnectState = 0;
//						}

//					if ((g_Uptime%65 == 0) && (g_Uptime != lastPing)&& flag == 1)//65
//					{
//						lastPing = g_Uptime;
//						flag = 0;
//						printf("g_Uptime = %ld  lastPing= %ld !!!时间65S!!!!!!!!!!!!!!!!\r\n",g_Uptime,lastPing);
//						//发送心跳
//						Send_HeartBeat(cMyTopic,&HeardBeatResult);
//						if(HeardBeatResult != 1 && MQTT_Ping() == 0)
//						{
//								errCnt++; 
//						}	
//						
////						printf("MQTT Ping......!!!!!!!!!!!!!!!!\r\n");	
////						printf("errCnt!!!!!!!!!!!!!!!! = %d\r\n",errCnt);
//						
////						if (errCnt >= 5)
////						{
////							printf("Error:Mqtt disconnect....\r\n");
////							Reset_4G_Device();
////							CC_EC20_4G.MQTT_ConnectState = 0;
////						}

//					}
//					if ((0 == g_Uptime%85) && (g_Uptime != lastReport)&& flag == 1)
//					{  
//							lastPing = g_Uptime;
//							flag = 0;
//						  printf("g_Uptime = %ld  lastPing= %ld !!!时间85S!!!!!!!!!!!!!!!!\r\n",g_Uptime,lastPing);
//									//定时采集数据
//							ReadLiquidAlarmInfo(&LiquiInfo);
//							depthVal = GetLiquidDepth();
//							Switching_Operate(&Switch_CmdBuff);
//							temperature = DS18B20_Get_Temp();
//							printf("！！！！！！！！！！！！depthVal = %f  temp = %f....\r\n",depthVal,temperature);
//							if(LiquiInfo.iUpThreshold < depthVal || LiquiInfo.iDownThreshold > depthVal)
//							{
//									//发送报警协议
//										
//									//指示灯亮
//									Flag_Open_Led1min -= 10;
//									if(Flag_Open_Led1min == 0)//1分钟后熄灭LED
//									{
//											Close_Led();
//											
//									}
//							}
//									
//					}
					if ((0 == g_Uptime%sendInterval) && (g_Uptime != lastReport)&& flag == 1)
					{
							 lastPing = g_Uptime;
						   flag = 0;
						   printf("g_Uptime = %ld  lastPing= %ld !!!上报报数据 data send!!!!!!!!!!!!!!!!\r\n",g_Uptime,lastPing);

								Messagebuf.cBegin = MESSAGEHEAD;
								Messagebuf.iMessageID = 1;
								Messagebuf.iFunctionCode = DATA_REPORT;
								FeedDog();	
								memcpy(Messagebuf.deviceNO,gDevInfo.cDeviceId,strlen(gDevInfo.cDeviceId)+1);		
									
								
								Messagebuf.cTotalPackagesNum = 1;
								Messagebuf.cCurrentPackageNum = 1;
								if(RequestJsonData(DATA_REPORT,cJsonMessagebuff) == -1)
								{
										printf("RequestJsonData error \r\n");
										return -1;
								}

								memcpy(Messagebuf.cJsonMessage,cJsonMessagebuff,strlen((const char*)cJsonMessagebuff)+1);
								Messagebuf.CRC16 = 0;
								MyRTC_ReadTime(&myrtc_time);
								Messagebuf.uiTimeStamp =myrtc_time.rtc_time_stamp;	
								if(MessageOrderToMQTT(&Messagebuf,msgBuf,&ilen) == 0)
								{
										if(PublishMsg2(cMyTopic,msgBuf,ilen) != 0)
										{
												printf("send data fail\r\n");
												return -1;
										}
										
										iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);
					
										if (iRet >= 0)
										{		
												printf("MQTTPacket result:%d\r\n",iRet);
												errCnt = 0;

												if(Parse_Message_From_Server((char*)mqttRecv,sizeof(mqttRecv),&MessageBuff) == -1)
												{
														printf("Parse_Message_From_Server 接收到无效的报文 \r\n");
														return -1;
												}
												if(strncmp(MessageBuff.deviceNO,Messagebuf.deviceNO,strlen(Messagebuf.deviceNO)) == 0 || MessageBuff.iFunctionCode == Messagebuf.iFunctionCode)
												{
														Parse_Mqttcmd((uint8_t*)MessageBuff.cJsonMessage,MessageBuff.iFunctionCode,&parsebuf);
												}
										}
										
										
										
								}	
												

					}
	
//					Processing_Message(cMyTopic);

		return 0;
leave:		
			for(i=0; i<4000; i++)
			{ 

				for(j=0; j<6000; j++)
					;
			}
      return -1;
				
 }
 
 
 
//从设备处理逻辑：1、定时采集数据 2、数据上报给主设备 3、接收主设备下发的命令并处理
 /*
	1、定时采集数据
	2、主机下发上传数据命令，上传最新数据
	3、监控报警，超阈值报警
	4、与主机保持心跳
  5、存储自身配置信息
  
	
 
 */
int Slave_Task_Processing(void)
{
	char RecevBuff[128];
	MqttMessageStruct ParseMessageBuff;
	char Responsebuff[128];
	MqttMessageStruct Messagebuf;
	char MessageOrder[128];
	int len =0;
	DevInfo DevInfobuff;
	myrtc_struct myrtc_time;
	unsigned long lastPing;
	int sendInterval = 300;
	float depthVal = 0;
	float temp = 0;
	SwitchingStruct Switch_CmdBuff;
	LiquidAlarmInfo LiquiInfo;
	
/*
		生产调试逻辑待实现！！！！！！！！！！！
*/	 
	
	//设置液位值 等参数的写入配置
	
	

			memcpy(RecevBuff,ReceDataFromLora(),128);
			if(RecevBuff[0] == MESSAGEHEAD)//接收报文
			{
					Parse_Message_From_Server(RecevBuff,sizeof(RecevBuff),&ParseMessageBuff);//主机下发的报文
//				  ReadDevInfo(&DevInfobuff);
					if(ParseMessageBuff.cTotalPackagesNum == 1 && strncmp(gDevInfo.cDeviceId,ParseMessageBuff.deviceNO,strlen(gDevInfo.cDeviceId)) == 0)//单包
					{
							if(GET_DATA_BY_POLLING == ParseMessageBuff.iFunctionCode)
							{
									ResponseJsonData(ParseMessageBuff.cJsonMessage,(GET_DATA_BY_POLLING+10000),Responsebuff);//从设备采集数据，转换成JSON格式
									
								  Messagebuf.cBegin = MESSAGEHEAD;
								  Messagebuf.iMessageID = 1;
								  Messagebuf.iFunctionCode = RESPOND_GET_DATA_BY_POLLING;
								  memcpy(Messagebuf.deviceNO,gDevInfo.cDeviceId,strlen(gDevInfo.cDeviceId));
									Messagebuf.cTotalPackagesNum = 1;
								  Messagebuf.cCurrentPackageNum = 1;
								  memcpy(Messagebuf.cJsonMessage,Responsebuff,strlen(Responsebuff));
								  Messagebuf.CRC16 = 0;
								  
								  MyRTC_ReadTime(&myrtc_time);
									Messagebuf.uiTimeStamp =myrtc_time.rtc_time_stamp;

								  MessageOrderToMQTT(&Messagebuf,MessageOrder,&len);
								
									SendDataToLora(MessageOrder,len);
								
								
							}
						
					}
					else if(ParseMessageBuff.cTotalPackagesNum > 1&& strncmp(gDevInfo.cDeviceId,ParseMessageBuff.deviceNO,strlen(gDevInfo.cDeviceId)) == 0)//多包
					{
							
					
					}
				
				
			}
			else{
			
				//定时采集数据，监控报警，心跳发送
							if (g_Uptime%11 == 0 && lastPing != g_Uptime && flag == 1)
							{   
								  lastPing = g_Uptime;
								  flag = 0;
								  printf("g_Uptime = %ld  lastPing= %ld !!!11s!!!!!!!!!!!!!!!!\r\n",g_Uptime,lastPing);
									Flag_Open_Led1min -= 10;
									if(Flag_Open_Led1min == 0)//1分钟后熄灭LED
									{
										Close_Led();
									
									}
									
									
							}
							if ((g_Uptime%65 == 0) && (lastPing != g_Uptime) && flag ==1)
							{
								  lastPing = g_Uptime;
								  flag = 0;
									printf("g_Uptime = %ld  lastPing= %ld !!!时间65S!!!!!!!!!!!!!!!!\r\n",g_Uptime,lastPing);


							}
							if ((0 == g_Uptime%sendInterval) && (lastPing != g_Uptime)&& flag == 1)
							{   
									lastPing = g_Uptime;
									flag = 0;
									printf("g_Uptime = %ld  lastPing= %ld !!!时间300s!!!!!!!!!!!!!!!!\r\n",g_Uptime,lastPing);
//									//定时采集数据
								  ReadLiquidAlarmInfo(&LiquiInfo);
									depthVal = GetLiquidDepth();
									Switching_Operate(&Switch_CmdBuff);
								  temp = DS18B20_Get_Temp();
								  printf("depthVal = %f  temp = %f....\r\n",depthVal,temp);
									if(LiquiInfo.iUpThreshold < depthVal || LiquiInfo.iDownThreshold > depthVal)
									{
										//发送报警协议
										
										//指示灯亮
											Flag_Open_Led1min -= 10;
											if(Flag_Open_Led1min == 0)//1分钟后熄灭LED
											{
												Close_Led();
											
											}
									}
									
											

							}
								

				

			}
			
	
	return 0;

}
 

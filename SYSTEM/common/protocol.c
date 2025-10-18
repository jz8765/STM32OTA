#include "stm32f10x.h"                  // Device header
#include "cJSON.h"
#include "24c08.h"
#include "string.h"
#include "stdio.h"
#include "config.h"
#include "protocol.h"
#include "adc.h"
#include "4G.h"
#include "led.h"
#include "lora.h"
#include "switching.h"
#include "ds18b20.h"
#include "myrtc.h"
#include "wdt.h"
#include "oled.h"
#include "math.h"

extern MQTTCfg  gMqttCfg ;
extern DevInfo  gDevInfo ; 
extern LiquidAlarmInfo gLiquidAlarmInfoBuff ;
float g_fLastDepthValue = 0.0;
int g_iChangeCnt = 0;

int IsCompleted(unsigned char* pBuff, int iLen)
{
	int iResult = 0;
	int i = 0;
	short crc = 0;
	short crc1 = 0;
	if (pBuff[0] != 'A')
	{
		//printf("%s:%d error:No head byte.\n",__func__,__LINE__);
		return 0;//报文头不对
	}
	for (i = sizeof(CmdHead); i < iLen; i++)
	{
		if (pBuff[i] == 0)
		{
			break;
		}
	}
	memcpy(&crc, pBuff + i+1,sizeof(crc));
	crc1 = CRC16(pBuff, i+1);
	if (crc == crc1) 
	{
		return 1;
	}
	else
	{
		//printf("%s:%d error:crc error.\n", __func__, __LINE__);
		return 0;
	}
}




// MqttMessageStruct MqttMessagebuf;
extern char cMyTopic[64];

/*
{示例
    "name": "environment",
    "id": 1,
    "params": {
        "temp": 23.5,
        "humi": 50,
        "o2": 21
    }
}
*/
 

//构建jSON字符串，变送器发送请求信息到服务器或在局域网发送给从设备。
/*
参数：Function_Code:功能码
      pRequestJson：经过处理后的发送请求JSON协议
//			iSlavenum:对于11001功能码，用来选择哪个从机
返回值：0成功  -1失败

*/
int8_t RequestJsonData(int Function_Code,char *pRequestJson)//int iSlavenum
 {
			int i,j = 0;
		  int tmp = 0;
      float fDepthValue = 0;
	    float fTemp18B20 = 0;	 
	 
			char buf[36] = {0};
			cJSON *pTop = NULL;
			cJSON *pSensorDate = NULL;
			cJSON *pSensor1 = NULL;
	    cJSON *pSensor2 = NULL;
			DevInfo DevInfobuff = {0}; 
			char *json_body = NULL;
			int code = Function_Code;
			MqttMessageStruct GetMessageBuff;
			SwitchingStruct switchbuf;
			
			if(pRequestJson == NULL)
			{
					return -1;		
			}
			
			pTop = cJSON_CreateObject();
	 		if(pTop == NULL)
			{
				printf("Creat pDevice JSONobj Err\r\n");
				return -1;
			}
			
			switch(code){			
				case LOGON:                 //10001
			  case HEARTBEAT:             //10009
				case GET_DEVICE_INFO:       //10010
						  cJSON_AddStringToObject(pTop,"deviceNO",gDevInfo.cDeviceId);							
							break;
//				case GET_DATA_BY_POLLING://11001
//							if(ReadDevInfo(&DevInfobuff) == 0)
//							{
//									if(DevInfobuff.iIsMaster == HOSTDEVICE)//主机
//									{		
//										
//												if(iSlavenum > DevInfobuff.cSlaveNum)
//												{
//															cJSON_Delete(pTop);
//															return -1;		
//												
//												}
//												cJSON_AddStringToObject(pTop,"deviceNO",DevInfobuff.cSlaveDeviceId[iSlavenum]);
//											
//									}
//							}
//							else
//							{
//											cJSON_Delete(pTop);
//											return -1;		
//							}
//							
//							break;
				case DATA_REPORT://10008 
							/*
								lat
								lon
								pSensorDate     创建一个数组,数组包含多个设备传感器参数
								          [
														pSensor1{}        //创建传感器1的对象
														pSensor2{}        //创建传感器2的对象
														......
														pSensorN{}
							
													]     						
							*/
							/*
								1、判断自己是主机
				        2、主机向自己的组内设备发送上传采集参数请求，功能码11001。
								3、汇集参数，转换成JSON上传服务器
				
							*/
				
				
							cJSON_AddStringToObject(pTop,"lat","123");//待添加实际的经纬度
							cJSON_AddStringToObject(pTop,"lon","345");
							//读取从机
							pSensorDate = cJSON_CreateArray();//创建一个数组		
							if(pSensorDate == NULL)
							{
								printf("创建数组失败 DATA_REPORT cJSON_CreateArray Err\r\n");
								return -1;
							}
							
							if (gDevInfo.cSlaveNum > 0)
							{
								pSensor1 = cJSON_CreateObject();  //创建一个对象，设备1
								if(pSensor1 == NULL)
								{
									printf("创建对象失败 DATA_REPORT cJSON_CreateObject Err\r\n");
									return -1;
								}
							}
								
							
							for(i = 0; i < gDevInfo.cSlaveNum;i++)//
							{		
								  FeedDog();	
									Host_Device_Request_Data(gDevInfo.cSlaveDeviceId[i],strlen(gDevInfo.cSlaveDeviceId[i]));//请求从设备数据

								  if(Host_Device_Get_SlaveData(&GetMessageBuff) == 0)//获取从设备数据
									{
									      printf("Host_Device_Get_SlaveData获取从设备数据\r\n");
												cJSON *root = cJSON_Parse(GetMessageBuff.cJsonMessage);//将JSON字符串转换成JSON结构体	
												if(root == NULL)
												{
														printf("解析失败\r\n");
												
												}
											
												cJSON *pName = cJSON_GetObjectItemCaseSensitive(root,"deviceNO");
												if(pName && cJSON_IsString(pName) && (pName->valuestring != NULL))
												{
															if( !cJSON_AddStringToObject(pSensor1,"deviceNO",pName->valuestring))
															{
																			printf("Add pSensor1 deviceNO to JSONobj Err %s\r\n",pName->valuestring);
																			cJSON_Delete(root);
																			cJSON_Delete(pSensor1);	//pSensorDate
																      cJSON_Delete(pSensorDate);
																			cJSON_Delete(pTop);
																      cJSON_Delete(pName);
																			return -1;
															}
												}	
												cJSON_Delete(pName);
												cJSON *pDepth = cJSON_GetObjectItemCaseSensitive(root,"depth");
												if(pDepth && cJSON_IsString(pDepth) && (pDepth->valuestring != NULL))
												{
															if( !cJSON_AddStringToObject(pSensor1,"depth",pDepth->valuestring))
															{
																			printf("Add pSensor1 depth to JSONobj Err \r\n");
																			cJSON_Delete(root);
																			cJSON_Delete(pSensor1);	//pSensorDate
																      cJSON_Delete(pSensorDate);
																			cJSON_Delete(pTop);
																      cJSON_Delete(pDepth);
																			return -1;
															}
												}	
												cJSON_Delete(pDepth);
												cJSON *pTemperature = cJSON_GetObjectItemCaseSensitive(root,"temperature");
												if(pTemperature != NULL && cJSON_IsNumber(pTemperature))
												{
															if( !cJSON_AddNumberToObject(pSensor1,"temperature",pTemperature->valueint))
															{
																			printf("Add pSensor1 temperatures to JSONobj Err \r\n");
																			cJSON_Delete(root);
																			cJSON_Delete(pSensor1);	//pSensorDate
																      cJSON_Delete(pSensorDate);
																			cJSON_Delete(pTop);
																      cJSON_Delete(pTemperature);
																			return -1;
															}
												}	
												cJSON_Delete(pTemperature);
												cJSON *pSwtate = cJSON_GetObjectItemCaseSensitive(root,"swstate");	
												if(pSwtate != NULL && cJSON_IsNumber(pSwtate))
												{
															if( !cJSON_AddBoolToObject(pSensor1,"swstate",pSwtate->valueint))
															{
																			printf("Add pSensor1 swstate to JSONobj Err \r\n");
																			cJSON_Delete(root);
																			cJSON_Delete(pSensor1);	//pSensorDate
																      cJSON_Delete(pSensorDate);
																			cJSON_Delete(pTop);
																      cJSON_Delete(pSwtate);
																			return -1;
															}
												}			
                      cJSON_Delete(pSwtate);												
											cJSON_AddItemToArray(pSensorDate,pSensor1); 												
										  cJSON_Delete(root);
											j++;
									

									}
									else if((j == 0) && (i == gDevInfo.cSlaveNum-1))
									{
											printf("delet pSensor1!!!!! %d  %d\r\n",j,i);
											cJSON_Delete(pSensor1);	
									}
                 	
								 
							}


						//主机自身采集的数据
							Switching_Operate(&switchbuf);
							
							for(i = 0; i < 10; i++)
							{
									fDepthValue = GetLiquidDepth();
							}
							//去抖动，平滑处理
							if (g_fLastDepthValue <= 0)
							{
								g_fLastDepthValue = fDepthValue;
							}
							
							if (fabs(fDepthValue - g_fLastDepthValue)<0.02)
							{
								fDepthValue = g_fLastDepthValue;
							}
							else
							{
								g_iChangeCnt++;
								if (g_iChangeCnt >= 4)
								{
									g_fLastDepthValue = fDepthValue;
									g_iChangeCnt = 0;
								}
							}
							
							sprintf(buf,"%f",fDepthValue);
							pSensor2 = cJSON_CreateObject();  
							if(pSensor2 == NULL)
							{
									printf("cJSON_CreateObject  pSensor2 Err \r\n");
									return -1;
							}
							for(i = 0; i < 4; i++)
							{
									fTemp18B20= DS18B20_Get_Temp();							
							}
							OLED_ShowFloatNum(42, 0, fDepthValue/100, 1, 2,OLED_8X16);
							OLED_ShowFloatNum(42, 18, fTemp18B20, 3, 3,OLED_8X16);
							OLED_Update();
							if( !cJSON_AddStringToObject(pSensor2,"deviceNO",gDevInfo.cDeviceId) ||
									!cJSON_AddStringToObject(pSensor2,"depth",buf)						 ||
									!cJSON_AddNumberToObject(pSensor2,"temperature",fTemp18B20)        ||
									!cJSON_AddBoolToObject(pSensor2,"swstate",switchbuf.Return_Input_state))
							{
											printf("Add pSensor1 data to JSONobj Err \r\n");
								      cJSON_Delete(pSensor2);
								      cJSON_Delete(pTop);
											return -1;
							}
							cJSON_AddItemToArray(pSensorDate,pSensor2); //对象加入到数组										
							cJSON_AddItemToObject(pTop,"sensorData",pSensorDate);			
							break;
				
					default:
							
							break;
					}
		
			//转换JSON对象为字符串	
			json_body = cJSON_PrintUnformatted(pTop);						
			if(json_body == NULL)
			{
					printf(" DATA_REPORT Print ENV JSON Err\r\n");
					cJSON_Delete(pTop);
				  return -1;
			}
// 发送JSON字符
			memcpy(pRequestJson,json_body,strlen(json_body)+1);
			cJSON_free(json_body);
			cJSON_Delete(pTop);
	
			return 0;
 }


//变送器回复请求,并根据命令设置硬件功能
 /*
 函数功能：根据请求的（requset）内容进行回复
 JsonData：请求的JSON协议，即服务端或APP、调试软件发给变送器的信息
 Function_Code：功能码
 Responsebuff：回复的命令，Json格式
 */
int8_t ResponseJsonData(char *JsonData,int Function_Code,char *Responsebuff)
{
		int code = Function_Code;
	  DevInfo DevInfobuff = {0};
		MQTTCfg MqttCfgbuff = {0};
		uint8_t databuff[128] = {0}; 
		char cBuff[20] = {0};
		uint8_t len;
		char *json_body = NULL;
		float depthVal = 0;
		ParseMqttcmdStruct MqttCmdBuff;
		SwitchingStruct Switch_CmdBuff;
		MqttMessageStruct  MessageBuff;
		int LogResult = -1;
		int iRet;
		
		if(JsonData == NULL)
		{
				return -1;
		
		}
		
		len = strlen((const char*)JsonData);
		memcpy(databuff,JsonData,len+1);
		
		
		cJSON *pResult = cJSON_CreateObject();
		if(pResult == NULL )
		{
					printf("Creat ENV JSONobj Err\r\n");
					return -1;
		}
		
		switch(code+10000){			
				case RESPOND_CONFIGURATION_CHANGE: //20002
							//比较是不是自己的ID
							Parse_Mqttcmd(databuff,Function_Code,&MqttCmdBuff);
							if(strcmp(gDevInfo.cDeviceId,MqttCmdBuff.deviceNO) == 0)
							{
									//设备收到通知后，重新登录，获取配置信息
								 	MessageBuff.cBegin = 0x41;
									MessageBuff.iMessageID = 1;
									MessageBuff.iFunctionCode = LOGON;
									memcpy(MessageBuff.deviceNO,gDevInfo.cDeviceId,strlen(gDevInfo.cDeviceId)+1);		
									MessageBuff.uiTimeStamp =0;//TODO 实现RTC时间
									
									MessageBuff.cTotalPackagesNum = 1;
									MessageBuff.cCurrentPackageNum = 1;
									RequestJsonData(LOGON,cBuff);
									memcpy(MessageBuff.cJsonMessage,cBuff,strlen(cBuff)+1);
									MessageBuff.CRC16 = 0;
								  LoginOnServer(cMyTopic,&MessageBuff,&LogResult);
									
									iRet = MQTTPacket_read(mqttRecv, sizeof(mqttRecv), transport_getdata);
									if (iRet >= 0)
									{
									//解析报文
											Parse_Message_From_Server((char*)mqttRecv,sizeof(mqttRecv),&MessageBuff);	
											if(MessageBuff.iFunctionCode == RESPOND_CONFIGURATION_CHANGE )
											{
												//设置参数,具体参数以实际为准
												//TODO
											
											}
										
									}

		
									//回复结果1
									if(!cJSON_AddNumberToObject(pResult,"result",1))
									{
											printf("Add pResult data to JSONobj Err \r\n");
											goto errflag;
										
									}
							}
							else
							{		//回复结果0
									if(!cJSON_AddNumberToObject(pResult,"result",0))
									{
											printf("Add pResult data to JSONobj Err \r\n");
											goto errflag;
										
									}

							
							}			
							break;
				case RESPOND_QUERY_DEVICE:  //20003
							Parse_Mqttcmd(databuff,Function_Code,&MqttCmdBuff);
							if(gDevInfo.iIsMaster == HOSTDEVICE)//本设备为主设备
							{
									if(strcmp(gDevInfo.cDeviceId,MqttCmdBuff.deviceNO) == 0)//是本机，回复成功
									{
											//点亮LED
											Open_Led();
											Flag_Open_Led1min = 60;
											//回复结果1
											if(!cJSON_AddNumberToObject(pResult,"result",1))
											{
													printf("Add pResult data to JSONobj Err \r\n");
													goto errflag;
												
											}
									}
									else
									{		//不是本机，那么查询自己的从机设备
											SendDataToLora((char*)mqttRecv,Parse_Message_From_Server((char*)mqttRecv,sizeof(mqttRecv),&MessageBuff));//主lora发送完整报文

										  if(strstr(ReceDataFromLora(),"OK") != NULL)
											{
														//回复结果1
														if(!cJSON_AddNumberToObject(pResult,"result",1))
														{
																printf("Add pResult data to JSONobj Err \r\n");
																goto errflag;
															
														}
														
											}
											else
											{
														//回复结果0
														if(!cJSON_AddNumberToObject(pResult,"result",0))
														{
																printf("Add pResult data to JSONobj Err \r\n");
																goto errflag;
															
														}
											}
						

									
									}				
							}
							else//本设备为从设备
							{
									if(strcmp(gDevInfo.cDeviceId,MqttCmdBuff.deviceNO) == 0)//是本机，回复成功
									{
											//点亮LED
											Open_Led();
											Flag_Open_Led1min = 60;
											//回复结果"OK"
										  sprintf(cBuff, "OK");
										  SendDataToLora(cBuff,strlen("OK"));//lora发送 
									}
									else
									{		//不是本机回复“NO”
											sprintf(cBuff, "NO");
										  SendDataToLora(cBuff,strlen("NO"));//lora发送 
										
									}	
							
							}
						
							break;
				case RESPOND_SWITCHING://20004 
							Parse_Mqttcmd(databuff,Function_Code,&MqttCmdBuff);
							if(MqttCmdBuff.iIsMaster == HOSTDEVICE)
							{
									if(strcmp(gDevInfo.cDeviceId,MqttCmdBuff.deviceNO) == 0)
									{
											//MqttCmdBuff.optype MqttCmdBuff.iIsMaster操作类型和开关量，下发给模块
												Switch_CmdBuff.Return_Input_state = -1;
										    Switch_CmdBuff.Sw_ID = SWITCH_ID0;//！！！！需要确定哪个开关量操作
										    Switch_CmdBuff.Sw_Optype = MqttCmdBuff.optype;
										    Switch_CmdBuff.Sw_Swstate = MqttCmdBuff.swstate;

													if(Switching_Operate(&Switch_CmdBuff) == 0)
													{
															if(Switch_CmdBuff.Sw_Optype == 0)//读取开关量输入状态
															{
																	
																		if(!cJSON_AddNumberToObject(pResult,"result",1))
																		{
																				printf("Add device NO pResult 1 data to JSONobj Err \r\n");
																				goto errflag;
																			
																		}
																		if(!cJSON_AddNumberToObject(pResult,"swstate",Switch_CmdBuff.Return_Input_state))
																		{
																				printf("Add device NO pResult 1 data to JSONobj Err \r\n");
																				goto errflag;
																			
																		}
															
															}
															if(Switch_CmdBuff.Sw_Optype == 1)//设置开关量
															{
																		if(!cJSON_AddNumberToObject(pResult,"result",1))
																		{
																				printf("Add device NO pResult 1 data to JSONobj Err \r\n");
																				goto errflag;
																			
																		}
															
															}									
													
													}
									}
									else
									{
										//发送给从机
                    SendDataToLora((char*)mqttRecv,Parse_Message_From_Server((char*)mqttRecv,sizeof(mqttRecv),&MessageBuff));//主lora发送完整报文
										//等待接收报文
										//todo
										ReceDataFromLora();//协议未订 等后续添加
											
									}		
								
								
							}
							else//从机处理
							{
									if(strcmp(gDevInfo.cDeviceId,MqttCmdBuff.deviceNO) == 0)
									{
											//MqttCmdBuff.optype MqttCmdBuff.iIsMaster操作类型和开关量，下发给模块
												Switch_CmdBuff.Return_Input_state = -1;
										    Switch_CmdBuff.Sw_ID = SWITCH_ID0;//！！！！需要确定哪个开关量操作，TODO
										    Switch_CmdBuff.Sw_Optype = MqttCmdBuff.optype;
										    Switch_CmdBuff.Sw_Swstate = MqttCmdBuff.swstate;

													if(Switching_Operate(&Switch_CmdBuff) == 0)
													{
															if(Switch_CmdBuff.Sw_Optype == 0)//读取开关量输入状态
															{
																	//todo 等待主从设备通信协议确定后添加
//																		if(!cJSON_AddNumberToObject(pResult,"result",1))
//																		{
//																				printf("Add device NO pResult 1 data to JSONobj Err \r\n");
//																				goto errflag;
//																			
//																		}
//																		if(!cJSON_AddNumberToObject(pResult,"swstate",Switch_CmdBuff.Return_Input_state))
//																		{
//																				printf("Add device NO pResult 1 data to JSONobj Err \r\n");
//																				goto errflag;
//																			
//																		}
															
															}
															if(Switch_CmdBuff.Sw_Optype == 1)//设置开关量
															{
											        				//todo 等待主从设备通信协议确定后添加
//																		if(!cJSON_AddNumberToObject(pResult,"result",1))
//																		{
//																				printf("Add device NO pResult 1 data to JSONobj Err \r\n");
//																				goto errflag;
//																			
//																		}
															
															}									
													
													}
									}
							
							}
							
				
							break;
				case RESPOND_DEVICE_PARAMETER://20006
							Parse_Mqttcmd(databuff,Function_Code,&MqttCmdBuff);
				
							memcpy(DevInfobuff.cDeviceId,MqttCmdBuff.deviceNO,strlen(MqttCmdBuff.deviceNO)+1);
							DevInfobuff.iIsMaster = 11;//初始化写无效值,如果协议增加次段信息，根据协议内容更新此值
							DevInfobuff.iReportInterval = 0;//初始化写无效值
							memcpy(MqttCfgbuff.ServerAddr,MqttCmdBuff.MQTTServer,strlen(MqttCmdBuff.MQTTServer)+1);
							MqttCfgbuff.iPort = MqttCmdBuff.MQTTPort;
							memcpy(MqttCfgbuff.UserName,MqttCmdBuff.UserName,strlen(MqttCmdBuff.UserName)+1);
							memcpy(MqttCfgbuff.PassWord,MqttCmdBuff.password,strlen(MqttCmdBuff.password)+1);
							printf("10006!!!!!!\r\n");
							if((WriteDevInfo(&DevInfobuff) == 0) && WriteServerCfg(&MqttCfgbuff) == 0)
							{
									if(!cJSON_AddNumberToObject(pResult,"result",1))
									{
											printf("Add DeviceInfo result 1 data to JSONobj Err \r\n");
											goto errflag;
										
									}
							
							}
							else
							{
									if(!cJSON_AddNumberToObject(pResult,"result",0))
									{
											printf("Add DeviceInfo result 0 data to JSONobj Err \r\n");
											goto errflag;
										
									}
									
							
							}

							break;
				case RESPOND_HARDWARE_TEST://20007
							Parse_Mqttcmd(databuff,Function_Code,&MqttCmdBuff);
							
							//MqttCmdBuff.itemType,待添加逻辑，根据此参数设置，成功返回result：1 失败result：0
							if(1)
							{
									if(!cJSON_AddNumberToObject(pResult,"result",1))
									{
												printf("Add itemType result 1 data to JSONobj Err \r\n");
												goto errflag;
									}
							}
							else
							{
									if(!cJSON_AddNumberToObject(pResult,"result",0))
									{
												printf("Add itemType result 0 data to JSONobj Err \r\n");
												goto errflag;
									}
							}
							
				
				
							break;
				case RESPOND_GET_DATA_BY_POLLING://从机回复请求 21001	
							Parse_Mqttcmd(databuff,Function_Code,&MqttCmdBuff);
							
//							if(DevInfobuff.iIsMaster == HOSTDEVICE)//自己的设备是主机，忽略
//							{
//									if(!cJSON_AddNumberToObject(pResult,"result",0))
//									{
//												printf("Add 11001 result 0 data to JSONobj Err \r\n");
//												goto errflag;
//									}
//							
//							}
							//自己是从机且ID号正确
							 if((gDevInfo.iIsMaster == SLAVEDEVICE) && strcmp(gDevInfo.cDeviceId,MqttCmdBuff.deviceNO) == 0                                        )//设备是从机，且设备号正确
							 {
												cJSON *data = cJSON_CreateObject();
											  depthVal = GetLiquidDepth();
											  Switching_Operate(&Switch_CmdBuff);
												
												if(!cJSON_AddStringToObject(data,"deviceNO",gDevInfo.cDeviceId) ||
													 !cJSON_AddNumberToObject(data,"depth",depthVal)                 ||  
													 !cJSON_AddNumberToObject(data,"temperature",DS18B20_Get_Temp())               ||  //添加实际获取温度数据
													 !cJSON_AddNumberToObject(data,"swstate",Switch_CmdBuff.Return_Input_state))				//添加实际获取开关量
												{
												
															printf("Add data result 0 data to JSONobj Err \r\n");
															goto errflag;
												
												}
												cJSON_AddItemToObject(pResult,"data",data);
											
											
												if(!cJSON_AddNumberToObject(pResult,"result",1))
												{
															printf("Add itemType result 1 data to JSONobj Err \r\n");
															goto errflag;
												}
										
									}
									else
									{
										//忽略，不回复
										
									}
							
				
							break;
					default:
							
							break;
					}
		
			//转换JSON对象为字符串	
			json_body = cJSON_PrintUnformatted(pResult);
			
			if(json_body == NULL)
			{
					printf("Print ENV JSON Err\r\n");
					cJSON_Delete(pResult);
			}
					
			//	打印 发送JSON字符
			printf("11ENV json: %s \r\n",json_body);
			memcpy(Responsebuff,json_body,strlen(json_body)+1);
			cJSON_free(json_body);
			cJSON_Delete(pResult);	
			return 0;
					
errflag:
			cJSON_Delete(pResult);		
			return -1;
}

 
 
 /*
功能：根据功能码解析JSON协议
参数：data 输入的JSON协议
			Function_Code：功能码
			parsebuf：JSON协议解析后的数据
*/
 
int8_t Parse_Mqttcmd(uint8_t *data,int Function_Code,ParseMqttcmdStruct* parsebuf)
 {								
			int code = Function_Code;
	    size_t length = 0;
			int array_size = 0;
			int i;

		
      printf("%d %s start Parse_Mqttcmd \r\n",__LINE__,__func__);
			if(parsebuf == NULL)
			{
					return -1;
			
			}
	 
			const char *json_start =  strstr((char*)data,"{");
			if(json_start == NULL)
			{
					printf("JSON data not found in the received string.\r\n");
					return -1;
			
			}
			size_t json_length = strlen(json_start);
			
			char* json_data =(char*)malloc(json_length+1);
			if(json_data == NULL)
			{
					printf("Memory allocation failed.\r\n");
					return -1;
			
			}
			strncpy(json_data,json_start,json_length);
			json_data[json_length] = '\0';
			
			cJSON *root = cJSON_Parse(json_data);
			if(root == NULL)
			{
					printf("Failed to parse JSON data.\r\n");
					free(json_data);
					return -1;
			
			}
			cJSON *pName = cJSON_GetObjectItemCaseSensitive(root,"deviceNO");

			
				switch(code){			
						case CONFIGURATION_CHANGE:
						case QUERY_DEVICE:	
						case RESPOND_CONFIGURATION_CHANGE:
						case RESPOND_QUERY_DEVICE:	
								 if(pName && cJSON_IsString(pName) && (pName->valuestring != NULL))
								 {
											length = strlen(pName->valuestring);
											strncpy(parsebuf->deviceNO,pName->valuestring,length+1); 		
											printf("10002-3Name:%s \r\n",parsebuf->deviceNO);
								 }
								 else
								 {
												goto errflg;
								 }
									break;
						case SWITCHING:
						case RESPOND_SWITCHING:
								 if(pName && cJSON_IsString(pName) && (pName->valuestring != NULL))
								 {
											length = strlen(pName->valuestring);
											strncpy(parsebuf->deviceNO,pName->valuestring,length+1); 			
											printf("10004Name:%s \r\n",parsebuf->deviceNO);								 
								 }
								 else
								 {
												goto errflg;
								 }
								 cJSON *pOptype = cJSON_GetObjectItemCaseSensitive(root,"optype");
								 if(pOptype != NULL && cJSON_IsNumber(pOptype))
								 {
											parsebuf->optype = pOptype->valueint;
											printf("10004Optype:%d \r\n",parsebuf->optype);								
								 }
								 else
								 {
												goto errflg;
								 
								 }
								 cJSON *pSwstate = cJSON_GetObjectItemCaseSensitive(root,"swstate");
								 if(pSwstate != NULL && cJSON_IsNumber(pSwstate))
								 {
											parsebuf->swstate = pSwstate->valueint;
											printf("10004sw: %d \r\n",parsebuf->swstate);									
								 }
								 else
								 {
												goto errflg;
								 }
									break;
						case SERIAL_NUMBER:
						case RESPOND_SERIAL_NUMBER:
								length = 0;
								cJSON *pDeviceType = cJSON_GetObjectItemCaseSensitive(root,"deviceType");
							  if(pDeviceType && cJSON_IsString(pDeviceType) && (pDeviceType->valuestring != NULL))
								{
											length = strlen(pDeviceType->valuestring);
											strncpy(parsebuf->deviceNO,pDeviceType->valuestring,length+1); 		
											printf("pDeviceType:%s \r\n",parsebuf->deviceType);
								}
								else
								{
												goto errflg;
								}							
								break;
						case DEVICE_PARAMETER:
						case RESPOND_DEVICE_PARAMETER:
								 if(pName && cJSON_IsString(pName) && (pName->valuestring != NULL))
								 {
									 			length = strlen(pName->valuestring);
											  strncpy(parsebuf->deviceNO,pName->valuestring,length+1); 		
											  printf("10006Name:%s \r\n",parsebuf->deviceNO);
								 }
								 else
								 {
												goto errflg;
								 }
								 cJSON *pMQTTServeraddr = cJSON_GetObjectItemCaseSensitive(root,"MQTTServer");
								 if(pMQTTServeraddr && cJSON_IsString(pMQTTServeraddr) && (pMQTTServeraddr->valuestring != NULL))
								 {
									      length = strlen(pMQTTServeraddr->valuestring);
											  strncpy(parsebuf->MQTTServer,pMQTTServeraddr->valuestring,length+1); 					 
									      printf("10006MQTTServeraddr:%s \r\n",parsebuf->MQTTServer);
								 }
								 else
								 {
												goto errflg;
								 }
								 cJSON *pMQTTport = cJSON_GetObjectItemCaseSensitive(root,"MQTT");
								 if(pMQTTport != NULL && cJSON_IsNumber(pMQTTport))
								 {
											parsebuf->MQTTPort = pMQTTport->valueint;
											printf("10006MQTTport:%d \r\n",parsebuf->MQTTPort);	 
								 }
								 else
								 {
									      goto errflg;
								 }
								 cJSON *pUserName = cJSON_GetObjectItemCaseSensitive(root,"UserName");
								 if(pUserName && cJSON_IsString(pUserName) && (pUserName->valuestring != NULL))
								 {
											length = strlen(pUserName->valuestring);
											strncpy(parsebuf->UserName,pUserName->valuestring,length+1);
											printf("10006UserName:%s \r\n",parsebuf->UserName);
								 
								 }
								 else
								 {
												goto errflg;
								 }
								 cJSON *pPassword = cJSON_GetObjectItemCaseSensitive(root,"password");
								 if(pPassword && cJSON_IsString(pPassword) && (pPassword->valuestring != NULL))
								 {
											length = strlen(pPassword->valuestring);
											strncpy(parsebuf->password,pPassword->valuestring,length);
											printf("10006password:%s \r\n",parsebuf->password);
								 
								 }
								 else
								 {
												goto errflg;
								 }
									break;
						case HARDWARE_TEST:
						case RESPOND_HARDWARE_TEST:
									parsebuf->itemType = 0;
						      cJSON *pItemType = cJSON_GetObjectItemCaseSensitive(root,"itemType");
									if(pItemType != NULL && cJSON_IsNumber(pItemType))
								  {
											parsebuf->itemType = pItemType->valueint;
											printf("10007type = %d \r\n",parsebuf->itemType);
									
									}
									else
									{
												goto errflg;
									}
									break;
						case GET_DATA_BY_POLLING:
						case RESPOND_GET_DATA_BY_POLLING:
											if(pName && cJSON_IsString(pName) && (pName->valuestring != NULL))
											{
													length = strlen(pName->valuestring);
													strncpy(parsebuf->deviceNO,pName->valuestring,length+1); 		
//													printf("11001Name:%s \r\n",parsebuf->deviceNO);
											}
											else
											{
													goto errflg;
											 
											}


									break;
						case RESPOND_LOGON:
						case RESPOND_DATA_REPORT:
						case RESPOND_HEARTBEAT:
									parsebuf->Result = 0;
									cJSON *pResult = cJSON_GetObjectItemCaseSensitive(root,"result");
								  if(pResult != NULL && cJSON_IsNumber(pResult))
								  {
											parsebuf->Result = pResult->valueint;
											printf("result = %d \r\n",parsebuf->Result);
									
									}
									else
									{
											goto errflg;
											 
									}						
						
						
									break;
						case RESPOND_GET_DEVICE_INFO:
								 if(pName && cJSON_IsString(pName) && (pName->valuestring != NULL))
								 {
											length = strlen(pName->valuestring);
											strncpy(parsebuf->deviceNO,pName->valuestring,length+1); 		
											printf("RESPOND_GET_DEVICE_INFO 210010:%s \r\n",parsebuf->deviceNO);
									 
										  cJSON *pResult = cJSON_GetObjectItemCaseSensitive(root,"result");
											if(pResult != NULL && cJSON_IsNumber(pResult))
											{
													parsebuf->Result = pResult->valueint;										
											}								 
									    cJSON *pInterval = cJSON_GetObjectItemCaseSensitive(root,"interval");
											if(pInterval != NULL && cJSON_IsNumber(pInterval))
											{
													parsebuf->interval = pInterval->valueint;										
											}
											
											cJSON *pSubdev = cJSON_GetObjectItemCaseSensitive(root,"subdev");
											if(pSubdev != NULL && cJSON_IsArray(pSubdev))
											{
													array_size = cJSON_GetArraySize(pSubdev);
													if(array_size > SBUDEVNUM)
													{
															array_size = SBUDEVNUM;
													}
													parsebuf->cTotalSub = array_size;
													
												  for(i = 0; i < array_size; i++)
													{
														 cJSON* item =  cJSON_GetArrayItem(pSubdev,i);
														 cJSON* deviceNO = cJSON_GetObjectItemCaseSensitive(item,"deviceNO");
														 if(!deviceNO)
														 {
																goto errflg;
														 }
														 memcpy(parsebuf->subdevNO[i],deviceNO->valuestring,strlen(deviceNO->valuestring)+1);
														 
													}
											}
									 
									 
								 }
								 else
								 {
												goto errflg;
								 }								 
									
							
							
							
							
							
							
							default:
									
									break;
							}		
			cJSON_Delete(pName);
			cJSON_Delete(root);
			free(json_data);
			return 0;
			errflg:
			cJSON_Delete(pName);
			cJSON_Delete(root);
			free(json_data);
			return -1;
 
 }
 
 uint8_t reverse_bits(uint8_t data) {
    data = (data & 0xF0) >> 4 | ((data & 0x0F) << 4);
    data = (data & 0xCC) >> 2 | ((data & 0x33) << 2);
    data = (data & 0xAA) >> 1 | ((data & 0x55) << 1);
    return data;
}
 
 
	 
//CRC16计算
 unsigned short CRC16(unsigned char *data,unsigned short length)
 {
			unsigned short crc = 0xFFFF;
			unsigned short polynomial = 0x8005;//CRC多项式
			unsigned char i;
			unsigned char j;
			
			for(j = 0; j < length;j++)
			{
					crc ^= (unsigned short)data[j] << 8;
//					crc ^= (unsigned short)reverse_bits(data[j]) << 8;
					for(i =0; i < 8; i++)
					{
							if(crc & 0x8000)
							{
									crc = (crc << 1) ^ polynomial;
							
							}
							else
							{
									crc = crc << 1;
							
							}
					
					
					}
			
			}
			return crc;
 
 
 }
 
 char* Int2String(int num,char *str)//10进制 
{
    int i = 0;//指示填充str 
    if(num<0)//如果num为负数，将num变正 
    {
        num = -num;
        str[i++] = '-';
    } 
    //转换 
    do
    {
        str[i++] = num%10+48;//取num最低位 字符0~9的ASCII码是48~57；简单来说数字0+48=48，ASCII码对应字符'0' 
        num /= 10;//去掉最低位    
    }while(num);//num不为0继续循环
    
    str[i] = '\0';
    
    //确定开始调整的位置 
    int j = 0;
    if(str[0]=='-')//如果有负号，负号不用调整 
    {
        j = 1;//从第二位开始调整 
        ++i;//由于有负号，所以交换的对称轴也要后移1位 
    }
    //对称交换 
    for(;j<i/2;j++)
    {
        //对称交换两端的值 其实就是省下中间变量交换a+b的值：a=a+b;b=a-b;a=a-b; 
        str[j] = str[j] + str[i-1-j];
        str[i-1-j] = str[j] - str[i-1-j];
        str[j] = str[j] - str[i-1-j];
    } 
    
    return str;//返回转换后的值 
}
 
 
 
 

 //报文拼接,并填充CRC值
/*
功能：拼接报文
参数：Messagebuf：待拼接报文参数
      JsonLen: JSON字符串的长度
			MessageOrder：拼接后的报文
			MessageLen：拼接后报文长度

*/
int MessageOrderToMQTT(MqttMessageStruct *Messagebuf,char *MessageOrder,int *pMessageLen)
{
		char msgBuf[256] = {0};
		int i = 0;
		int ibuff =0;
		int temp = 0;
		char buff[128] = {0};
		int addr = 0;

		
		if(Messagebuf == NULL)
		{
			  printf("输入报文空\r\n");
				return -1;
			
		
		}
			//0x41+ 1+ 功能码+deviceNo+时间戳+总包数+当前包数+json报文+CRC
//固定字 标志位
		msgBuf[0] = Messagebuf->cBegin;
		/*
		小端格式 低0x78 56 34 12高
							0x12345678
		*/
//报文唯一消息对码ID

		ibuff = Messagebuf->iMessageID;
		for(i =0; i< 4; i++)
		{
				temp = ((ibuff &(0x000000FF << i*8) )>> i*8);				
				msgBuf[1+i] = temp;
				temp =0;
		}
		  /*printf("msgbuf[1] = %d\r\n",msgBuf[1]);
			printf("msgbuf[2] = %d\r\n",msgBuf[2]);
			printf("msgbuf[3] = %d\r\n",msgBuf[3]);
			printf("msgbuf[4] = %d\r\n",msgBuf[4]);*/

//功能码
			ibuff = 0;
			temp =0;
			ibuff = Messagebuf->iFunctionCode;
		printf("iFunctionCode = %d\r\n",Messagebuf->iFunctionCode);
			for(i =0;i< 2;i++)
			{
				temp = ((ibuff &(0x00FF << i*8)) >> i*8);			
				msgBuf[5+i] = temp;	
			}
			//printf("msgbuf[5] = %d\r\n",msgBuf[5]);
			//printf("msgbuf[6] = %d\r\n",msgBuf[6]);
			
//存储设备ID   12字节 7-18  
			
			memcpy(&msgBuf[7],Messagebuf->deviceNO,strlen(Messagebuf ->deviceNO));			
			printf("ID = %s \r\n",&msgBuf[7]);		
//时间戳
			addr += (7+strlen(Messagebuf ->deviceNO));
			ibuff = Messagebuf->uiTimeStamp;
			temp =0;
			for(i =0; i< 4; i++)
			{
					temp = ((ibuff &(0x000000FF << i*8)) >> i*8);			
					msgBuf[addr+i] = temp;
				  temp = 0;
			}	
			/*printf("time1 = %x\r\n",msgBuf[addr]);
			printf("time2 = %x\r\n",msgBuf[addr+1]);
			printf("time3 = %x\r\n",msgBuf[addr+2]);
			printf("time4 = %x\r\n",msgBuf[addr+3]);*/
//总包数
			addr += 4;
			msgBuf[addr] =Messagebuf->cTotalPackagesNum;
			printf("total = %d\r\n",msgBuf[addr]);
//当前包数
			addr += 1;
			msgBuf[addr] =Messagebuf->cCurrentPackageNum;	
			printf("totalnow = %d\r\n",msgBuf[addr]);
//json报文
			addr += 1;
			memcpy(&msgBuf[addr],Messagebuf->cJsonMessage,strlen(Messagebuf->cJsonMessage));
			msgBuf[addr+strlen(Messagebuf->cJsonMessage)] = '\0';

//CRC16		
			addr += (strlen(Messagebuf->cJsonMessage)+1);
			ibuff = CRC16((unsigned char*)msgBuf,addr);
			printf("CRC16 = %d\r\n",ibuff);
			for(i =0;i< 2;i++)
			{
				temp = ((ibuff &(0x00FF << i*8)) >> i*8);			
				msgBuf[addr+i] = temp;	
			}
			memcpy(MessageOrder,msgBuf,addr+2);
			*pMessageLen = addr+2;
			return 0;

}
 
 

//0x41+id+功能码+deviceNo+时间戳+总包数+当前包数+json报文+CRC
/*
	功能：解析服务器下发的报文
	参数：MessageFromServer；服务器下发的报文
				MessageLen：报文长度
				ParseMessageBuff：报文解析后的内容
  返回值：失败返回-1； 成功返回报文长度，单位字节
*/
int Parse_Message_From_Server(char* MessageFromServer,int MessageLen,MqttMessageStruct*ParseMessageBuff)
{
		char buff[512] = {0};
		int i = 0;
		int addr = 0;
		
		
		if(MessageFromServer == NULL)
		{
				return -1;
		}
		memcpy(buff,MessageFromServer,MessageLen);//
//包头		
		if(buff[addr] == 0x41)
		{
				ParseMessageBuff->cBegin = 0x41;
				addr += 1;
			
/*		
		小端格式 低0x78 56 34 12高
							0x12345678
*/
//报文唯一消息对码ID

				ParseMessageBuff->iMessageID = 0;
				for(i =0; i< 4; i++)
				{	
						ParseMessageBuff->iMessageID |= (buff[addr+i] << i*8) ;
					
				}
				addr += i;
//功能码				
				ParseMessageBuff->iFunctionCode =0;
				for(i = 0; i < 2; i++)
				{
						ParseMessageBuff->iFunctionCode |= (buff[addr+i] << i*8);
				}
				addr += i;
//存储设备ID   12字节 7-18				
				memcpy(ParseMessageBuff->deviceNO,&buff[addr],12);
				addr += 13;
		
//时间戳
				ParseMessageBuff->uiTimeStamp = 0;
				for(i = 0; i < 4; i++)
				{
					  printf("time = %x\r\n",buff[addr+i]);
						ParseMessageBuff->uiTimeStamp |= (buff[addr+i] << i*8);
				
				}
				addr += i;
//总包数
				ParseMessageBuff->cTotalPackagesNum = buff[addr];
				addr += 1;
//当前包数
				ParseMessageBuff->cCurrentPackageNum = buff[addr];
				addr += 1;
//json报文
				for(i = 0;buff[addr+i] != '\0';i++)
				{
					  memcpy(&ParseMessageBuff->cJsonMessage[i],&buff[addr+i],1); 
				}
				ParseMessageBuff->cJsonMessage[i] = '\0';
				addr += i+1;
//CRC16
				ParseMessageBuff->CRC16 = 0;
				for(i = 0; i < 2; i++)
				{
						ParseMessageBuff->CRC16 |= (buff[addr+i] << i*8);
				}
				
		}
		else
		{
				printf("无效报文\r\n");
				return -1;
		
		
		}
			

		return addr+2;
}

 

 /*
 局域网内主机发起对从机数据轮询请求
 参数：pDeviceNO 设备号
	    len 设备号长度
 */
void Host_Device_Request_Data(char * pDeviceNO,int len)
{
	/*
		1、拼接协议报文
	  2、loar发送
	
	*/
	MqttMessageStruct Messagebuf;
	char MessageOrder[120] = {0};
	int MessageLen =0;
	myrtc_struct myrtc_time;
	cJSON *pTop = NULL;
	char *json_body = NULL;
	
	
	pTop = cJSON_CreateObject();
	if(pTop == NULL)
	{	
	  printf("Host_Device_Request_Data cJSON_CreateObject  Err\r\n");
		return;
	}
	cJSON_AddStringToObject(pTop,"deviceNO",pDeviceNO);	
	json_body = cJSON_PrintUnformatted(pTop);
	if(json_body == NULL)
	{
			printf("Host_Device_Request_Data Print ENV JSON Err\r\n");
	    cJSON_Delete(pTop);
		  return;
	}
	memcpy(Messagebuf.cJsonMessage,json_body,strlen(json_body)+1);
	cJSON_free(json_body);
	cJSON_Delete(pTop);
	
	Messagebuf.cBegin = MESSAGEHEAD;
	Messagebuf.iMessageID = 1;
	Messagebuf.iFunctionCode = GET_DATA_BY_POLLING;
	memcpy(&Messagebuf.deviceNO,pDeviceNO,len+1); 
	Messagebuf.uiTimeStamp = 0;
	Messagebuf.cTotalPackagesNum =1;
	Messagebuf.cCurrentPackageNum=1;
	

	memset(MessageOrder,0,sizeof(MessageOrder));
	
	MyRTC_ReadTime(&myrtc_time);
	Messagebuf.uiTimeStamp = myrtc_time.rtc_time_stamp;
	Messagebuf.CRC16 = 0;
	
	MessageOrderToMQTT(&Messagebuf,MessageOrder,&MessageLen);
	SendDataToLora(MessageOrder,MessageLen);
	SendDataToLora("\r\n",strlen("\r\n"));
	
	

}
 /*
局域网内主机发送数据轮询请求后，接收从机发送的数据
参数：包含各种数据及设备号的结构体参数
 */
int Host_Device_Get_SlaveData(MqttMessageStruct*ParseMessageBuff)
{
			char messagebuf[256] ={0};

			if(ParseMessageBuff == NULL)
			{
					return -1;
			}
			
			memcpy(messagebuf,ReceDataFromLora(),256);//获取从机数据
			if(messagebuf[0] != 0x41)
			{

				return -1;
			
			}
			Parse_Message_From_Server(messagebuf,256,ParseMessageBuff);
					
			return 0;
						

}
  
 


  /*
局域网内从机数据上报报文，数据部分为JSON格式数据
 */
int Slave_Device_Response_Data(void)
{
	  char messagebuf[120] ={0};
	  MqttMessageStruct MssageBuff;
		DevInfo Devbuff;
		cJSON *pTOP = NULL;
		char *json_body = NULL;
		char buff[20];
		SwitchingStruct Switchbuf;
		MqttMessageStruct Messagebuf;
		int MessageLen =0;
		myrtc_struct myrtc_time;
		
			Messagebuf.cBegin = 0x41;
			Messagebuf.iMessageID = 1;
			Messagebuf.iFunctionCode = 21001;
			Messagebuf.uiTimeStamp = 1;
			Messagebuf.cTotalPackagesNum = 1;
			Messagebuf.cCurrentPackageNum = 1;
			Messagebuf.CRC16 = 0;
		memcpy(messagebuf,ReceDataFromLora(),120);//从机获取主机命令
		Parse_Message_From_Server(messagebuf,120,&MssageBuff);
		
		if(WriteDevInfo(&Devbuff) != 0)
		{
			return -1;
		}
		if(strncmp(Devbuff.cDeviceId,MssageBuff.deviceNO,strlen(Devbuff.cDeviceId)) == 0)
		{
				//查询本机数据
				memcpy(Messagebuf.deviceNO,MssageBuff.deviceNO,strlen(MssageBuff.deviceNO)+1);
				pTOP = cJSON_CreateObject();
				if(pTOP == NULL)
				{
					return -1;
				}
				Switching_Operate(&Switchbuf);
				sprintf(buff,"%fm",GetLiquidDepth());
				
				if( !cJSON_AddStringToObject(pTOP,"deviceNO",MssageBuff.deviceNO) ||
						!cJSON_AddStringToObject(pTOP,"depth",buff)						 ||
						!cJSON_AddNumberToObject(pTOP,"temperature",DS18B20_Get_Temp())        ||
						!cJSON_AddBoolToObject(pTOP,"swstate",Switchbuf.Return_Input_state))
				{
							printf("Add pSensor1 data to JSONobj Err \r\n");
							cJSON_Delete(pTOP);	
							return -1;
				}
				
				json_body = cJSON_PrintUnformatted(pTOP);
			if(json_body == NULL)
			{
					printf("Slave_Device_Response_Data Print ENV JSON Err\r\n");
					cJSON_Delete(pTOP);
			}
			memcpy(Messagebuf.cJsonMessage,json_body,strlen(json_body)+1);
			cJSON_free(json_body);
			cJSON_Delete(pTOP);
			
			memset(messagebuf,0,sizeof(messagebuf));
			
			MyRTC_ReadTime(&myrtc_time);
			Messagebuf.uiTimeStamp = myrtc_time.rtc_time_stamp;
      MessageOrderToMQTT(&Messagebuf,messagebuf,&MessageLen);
			
			SendDataToLora(messagebuf,MessageLen);

		}
		
		return 0;
}

int Parse10011(char* pJosn)
{
	cJSON *root = NULL;
	cJSON *pValue = NULL;
	int iResult = 1;
	LiquidAlarmInfo info = {0};
	root = cJSON_Parse((const char*)pJosn);
	if (root)
	{
		pValue = cJSON_GetObjectItemCaseSensitive(root,"range");
		if(pValue && cJSON_IsNumber(pValue))
		{
			printf("range:%d\r\n",pValue->valueint);
			info.iRange = pValue->valueint;
		}
		else
		{
			printf("error:%s:%d\r\n",__func__,__LINE__);
		}
		if (WriteLiquidAlarmInfo(&info) < 0)
		{
			printf("WriteLiauidAlarmInfo err.\r\n");
			iResult = -1;
		}
		
		printf("Cmd10011 result:%d\r\n",iResult);
	}
}
/*从json中提取字符串*/
int PickStringFromJson(char* src, char* name, char* dst, int iLen)
{
	int i = 0;
	int iState = 0;
	int iStart=-1, iEnd = -1;
	char *p = NULL;
	if ((src == NULL) || (name == NULL) || (dst == NULL))
	{
		return -1;
	}
	p = strstr(src, name);
	if (p)
	{
		for (i = p-src; i < strlen(src); i++)
		{
			if (src[i] == ':')
			{
				iState = 1;
			}
			if ((iState == 1) && (src[i] == '"'))
			{
				iState = 2;
				iStart = i;
				continue;
			}
			if ((iState == 2) && (src[i] == '"'))
			{
				iEnd = i;
				break;
			}
		}
		if (iStart >= 0 && iEnd >= 0)
		{
			memset(dst,0,iLen);
			memcpy(dst, src + iStart+1, iEnd - iStart-1);
		}
	}
	return iEnd-iStart;
}

/*从json中提取数字*/
int PickNumFromJson(char* src, char* name, int* result)
{
	int i = 0;
	int iState = 0;
	int iStart = -1, iEnd = -1;
	char tmp[8] = {0};
	char *p = NULL;
	if ((src == NULL) || (name == NULL) || (result == NULL))
	{
		return -1;
	}
	p = strstr(src, name);
	if (p)
	{
		for (i = p - src; i < strlen(src); i++)
		{
			if (src[i] == ':')
			{
				iState = 1;
				iStart = i;
			}
			if ((iState == 1) && (src[i] == ',' || src[i] == '}'))
			{
				iEnd = i;
				break;
			}
		}
		if (iStart >= 0 && iEnd >= 0)
		{
			memcpy(tmp, src + iStart + 1, iEnd - iStart - 1);
			*result = atoi(tmp);
		}
	}
	return iEnd - iStart;
}
int Parse10006(char* pJson)
{
	//cJSON *root = NULL;
	//cJSON *pValue = NULL;
	char stringVal[64] = {0};
	int intVal = 0;
	int iResult = 0;
	DevInfo devInfo = {0};
	MQTTCfg mqttCfg = {0};
		
	PickStringFromJson(pJson,"deviceNO",stringVal, sizeof(stringVal));
	printf("%s:%d devNo:%s\r\n",__func__,__LINE__,stringVal);
	if (ReadDevInfo(&devInfo) < 0)
	{
		printf("%s:%d: ReadDevInfo error.\r\n",__func__,__LINE__);
		goto leave;
	}
	memcpy(devInfo.cDeviceId,stringVal,strlen(stringVal)+1);
	
	if (ReadServerCfg(&mqttCfg) < 0)
	{
		//printf("%s:%d ReadServerCfg error.\r\n",__func__,__LINE__);
		//goto leave;
	}
	memset(stringVal,0,sizeof(stringVal));
	PickStringFromJson(pJson,"MQTTServer",stringVal, sizeof(stringVal));
	printf("%s:%d MQTTServer:%s\r\n",__func__,__LINE__,stringVal);
	strcpy(mqttCfg.ServerAddr,stringVal);
	
	PickNumFromJson(pJson,"MQTTPort",&intVal);
	printf("Port:%d\r\n",intVal);
	mqttCfg.iPort  = intVal;
	
	memset(stringVal,0,sizeof(stringVal));
	PickStringFromJson(pJson,"password",stringVal, sizeof(stringVal));
	printf("Password:%s\r\n",stringVal);
	strcpy(mqttCfg.PassWord,stringVal);
	
	memset(stringVal,0,sizeof(stringVal));
	PickStringFromJson(pJson,"UserName",stringVal, sizeof(stringVal));
	printf("UserName:%s\r\n",stringVal);
	strcpy(mqttCfg.UserName,stringVal);

	memset(stringVal,0,sizeof(stringVal));
	PickStringFromJson(pJson,"servertopic",stringVal, sizeof(stringVal));
	printf("servertopic:%s\r\n",stringVal);
	strcpy(mqttCfg.ServerTopic,stringVal);
	
	memset(stringVal,0,sizeof(stringVal));
	PickStringFromJson(pJson,"mqttGroup",stringVal, sizeof(stringVal));
	printf("mqttGroup:%s\r\n",stringVal);
	strcpy(mqttCfg.MqttGroup,stringVal);
	
	PickNumFromJson(pJson,"interval",&intVal);
	printf("interval:%d\r\n",intVal);
	
	devInfo.iReportInterval = intVal;
	if (WriteDevInfo(&devInfo) < 0)
	{
		printf("%s:%d: WriteDevInfo error.\r\n",__func__,__LINE__);
		goto leave;
	}
	printf("%s:%d\r\n",__func__,__LINE__);
	if (WriteServerCfg(&mqttCfg))
	{
		printf("%s:%d: WriteServerCfg error.\r\n",__func__,__LINE__);
		goto leave;
	}
	iResult = 1;
	
	
leave:
	printf("Cmd10006 result:%d\r\n",iResult);//通过printf返回结果，该行不能注释掉。
}


int Parse10013()
{
	printf("Cmd10013 devNo:%s,MQTTServer:%s,MQTTPort:%d,UserName:%s,PassWord:%s,MqttGroup:%s,ServerTopic:%s,interval:%d,range:%d,low:%d,high:%d\r\n",gDevInfo.cDeviceId,gMqttCfg.ServerAddr,gMqttCfg.iPort,gMqttCfg.UserName,gMqttCfg.PassWord,gMqttCfg.MqttGroup,gMqttCfg.ServerTopic,gDevInfo.iReportInterval,gLiquidAlarmInfoBuff.iRange,gLiquidAlarmInfoBuff.iDownThreshold,gLiquidAlarmInfoBuff.iUpThreshold);
}


int ParseProductProtocol(unsigned char* pBuff, int iLen)
{
	CmdHead *pHead = (CmdHead*)pBuff;

	//printf("Recv cmd:%d\r\n",pHead->iCmd);
	
	switch (pHead->iCmd)
	{
		case 10006:
			//printf("json:%s\r\n",(char*)(pBuff+sizeof(CmdHead)));
			Parse10006((char*)(pBuff+sizeof(CmdHead)));
			break;
		case 10011:
			Parse10011((char*)(pBuff+sizeof(CmdHead)));
			break;
		case 10012:
			printf("Cmd10012 deviceType:1\r\n");//通过printf返回给调试软件，该行代码不能注释掉。1代表液位变送器
			break;
		case 10013:
			Parse10013();
			break;
		default:
			break;
	}
	
}











 
 

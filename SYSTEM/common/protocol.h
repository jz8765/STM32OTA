#ifndef __PROTOCOL_H
#define __PROTOCOL_H
#include "stm32f10x.h"                  // Device header
#include <stdio.h>
#include <stdlib.h>
#include "string.h"
#include "config.h"
#include "transport.h"
#include "MQTTPacket.h"

extern unsigned char mqttRecv[512];
#define MESSAGEHEAD            0x41

//请求功能码
#define LOGON                  10001          //设备登录
#define CONFIGURATION_CHANGE   10002 					//配置信息变更通知
#define QUERY_DEVICE					 10003          //查询设备
#define SWITCHING              10004          //读写设备开关量
#define SERIAL_NUMBER          10005          //请求序列号
#define DEVICE_PARAMETER       10006          //设置变送器基本运行参数
#define HARDWARE_TEST          10007          //硬件测试
#define DATA_REPORT            10008          //数据上报
#define HEARTBEAT              10009          //心跳信息
#define GET_DEVICE_INFO        10010          //获取配置信息
#define GET_DATA_BY_POLLING    11001          //数据轮询

//响应功能码
#define RESPOND_LOGON                  20001          //设备登录
#define RESPOND_CONFIGURATION_CHANGE   20002 					//配置信息变更通知
#define RESPOND_QUERY_DEVICE					 20003          //查询设备
#define RESPOND_SWITCHING              20004          //读写设备开关量
#define RESPOND_SERIAL_NUMBER          20005          //请求序列号
#define RESPOND_DEVICE_PARAMETER       20006          //设置变送器基本运行参数
#define RESPOND_HARDWARE_TEST          20007          //硬件测试
#define RESPOND_DATA_REPORT            20008          //数据上报
#define RESPOND_HEARTBEAT              20009          //心跳信息
#define RESPOND_GET_DEVICE_INFO        20010          //获取配置信息
#define RESPOND_GET_DATA_BY_POLLING    21001          //数据轮询


#define SBUDEVNUM 10     //从设备个数




//typedef struct{
//		DevInfo RequestDevInfo;
//}RequestDevStruct;

//解析MQTT命令结构体,一个设备的信息
typedef struct{
		char deviceNO[16];//存储设备ID
		uint8_t optype;  
		uint8_t swstate;
	  char MQTTServer[ADDR_LEN];
	  int  MQTTPort;
	  char UserName[SEC_INFO_LEN];  //用户名
	  char password[SEC_INFO_LEN];  //密码
		uint8_t itemType;             //调试类型
	  unsigned char iIsMaster;      //主从设备标识 0表示从  1表示主
		unsigned char Result;         //服务器反馈结果
		char subdevNO[SBUDEVNUM][16];				//从设备号
		int interval;								  //数据采集周期（秒）
	  char deviceType[16];					//设备型号
		char cTotalSub;								//从设备数量
		unsigned char Reserved[239];//保留字节，后续扩展用
}ParseMqttcmdStruct;



typedef struct{
	char cBegin;      //报文固定开头
	int  iMessageID; //报文唯一消息对码ID
	short iFunctionCode;//功能码
	char deviceNO[16];//存储设备ID
	unsigned int uiTimeStamp;//时间戳
	char cTotalPackagesNum;  //总包数
	char cCurrentPackageNum; //当前包数
	char cJsonMessage[128];  //json报文
	unsigned short CRC16;           //校验值
}MqttMessageStruct;

#pragma pack (1)
typedef struct head {
	unsigned char A;
	int iMsgId;
	short iCmd;
	char devID[12];
	int iTimeStamp;
	unsigned char cTotal;
	unsigned char cCurr;
}CmdHead;
#pragma pack ()

int8_t RequestJsonData(int Function_Code,char *pRequestJson);//构建jSON字符串，变送器发送请求信息到MQTT服务器或在局域网发送给从设备。
int8_t ResponseJsonData(char *JsonData,int Function_Code,char *Responsebuff);//变送器发送回复信息

int8_t Parse_Mqttcmd(uint8_t *data,int Function_Code,ParseMqttcmdStruct* parsebuf);//解析MQTT协议

int MessageOrderToMQTT(MqttMessageStruct *Messagebuf,char *MessageOrder,int* pMessageLen);//拼接报文
int Parse_Message_From_Server(char* MessageFromServer,int MessageLen,MqttMessageStruct*ParseMessageBuff);//解析服务器下发的报文

unsigned short CRC16(unsigned char *data,unsigned short length);

 /*
 局域网内主机发起对从机数据轮询请求
 参数：pDeviceNO 设备号
	    len 设备号长度
 */
void Host_Device_Request_Data(char * pDeviceNO,int len);

 /*
局域网内主机发送数据轮询请求后，接收从机发送的数据
参数：包含各种数据及设备号的结构体参数
 */
int Host_Device_Get_SlaveData(MqttMessageStruct*ParseMessageBuff);

  /*
局域网内从机数据上报报文，数据部分为JSON格式数据
 */
int Slave_Device_Response_Data(void);

unsigned short CRC16(unsigned char *data,unsigned short length);

//判断接收到的协议数据是否完全
int IsCompleted(unsigned char* pBuff, int iLen);

//产线相关协议处理
int ParseProductProtocol(unsigned char* pBuff, int iLen);


#endif




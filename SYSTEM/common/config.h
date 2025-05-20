#ifndef CONFIG_H_
#define CONFIG_H_

#include "stm32f10x.h"                  // Device header

#define ADDR_LEN 64
#define SEC_INFO_LEN 16


#define HOSTDEVICE   1
#define SLAVEDEVICE  0



extern uint8_t gFlagMaster;

//24C08 存储参数地址
/*
存储项目依次为：设备信息；液位报警信息；Lora模块信息；MQTT配置信息
*/
#define DevInfo24C08addr            0                                                  //设备信息在24C08存储的起始地址
#define LiquidAlarmInfo24C08addr   (DevInfo24C08addr+sizeof(DevInfo))                   //液位报警信息在24C08存储的起始地址
#define LoraCfg24C08addr           (LiquidAlarmInfo24C08addr+sizeof(LiquidAlarmInfo))   //Lora模块信息在24C08存储的起始地址
#define MQTTCfg24C08addr           (LoraCfg24C08addr+sizeof(LoraCfg))                   //MQTTCfg信息在24C08存储的起始地址



typedef struct{
	char cDeviceId[16]; //设备ID
	int iReportInterval; //数据上报时间,单位：分钟
	unsigned char iIsMaster; //是否为主设备（有4G+LORA的设备才能成为主设备）可以取值HOSTDEVICE 或SLAVEDEVICE
	char cSlaveNum;
	char cSlaveDeviceId[10][16];
	char cMqttGroup[15]; //第二次扩展：增加mqttGroup
	unsigned char Reserved[80];
//	unsigned char Reserved[256];//保留字节，后续扩展用。第一次扩展：对于主机，Reserved第一个字节cSlaveNum存储从设备ID个数，从第二个字节开始的160个字节cSlaveDeviceId，存储10个从机ID。
}DevInfo;

typedef struct{
	int iRange; //量程，单位：cm
	int iUpThreshold; //报警上限，单位:cm，超过这个限制，报警
	int iDownThreshold; //报警下限，单位：cm，低于这个限制，报警
	unsigned char Reserved[256];//保留字节，后续扩展用
}LiquidAlarmInfo; 

//HC-15 Lora模块参数
typedef struct{
	int iChn;	        						//Lora模块信道号，信道号1-40
	int iBitRate;     						//Lora模块串口波特率
  int PARITYBIT;								//Lora模块串口校验位，0：无校验 （默认值）1：奇校验2：偶校验
	int STOPBIT;									//Lora模块串口停止位，1：1个停止位，2：1.5个停止位，3：2个停止位
	int Speed;										//Lora模块无线速率，速率范围1-8，1是最低速率，通信速率最慢，接收灵敏最高，通信距离最远。默认值3。
	int Power;										//Lora模块的无线发射功率，范围-6~22dBm 默认值22dBm。22dBm发射功率最大，通信距离最远，-6dBm发射功率最小
	int Flag;      								//0 表示恢复为出厂默认值，非零为用户设置参数
	int GroupId[SEC_INFO_LEN]; 		//LORA组ID
	unsigned char Reserved[256];	//保留字节，后续扩展用
}LoraCfg;

typedef struct{
	char ServerAddr[ADDR_LEN];//服务器地址，可以是IP，也可以是域名
	int iPort;//服务器端口号
	char UserName[SEC_INFO_LEN];//用户名
	char PassWord[SEC_INFO_LEN];//密码
	char ServerTopic[32];
	char MqttGroup[24];
	unsigned char Reserved[200];//保留字节，后续扩展用
}
MQTTCfg;

//读，写MQTT服务器配置
/*
写MQTT服务器配置信息
pMqttCfg:服务器配置信息
返回值：0成功，<0失败
*/
int WriteServerCfg(MQTTCfg *pMqttCfg);

/*
读MQTT服务器配置信息
pMqttCfg:服务器配置信息
返回值：0成功，<0失败
*/
int ReadServerCfg(MQTTCfg *pMqttCfg);



/*
写LORA信道信息
返回值：0成功，<0失败
*/
int WriteLORAChn(LoraCfg *pLoraCfg);

/*
读LORA信道信息
返回值：0成功，<0失败
*/
int ReadLORAChn(LoraCfg *pLoraCfg);



/*
写设备基本信息
返回值：0成功，<0失败
*/
int WriteDevInfo(DevInfo *pDevInfo);


/*
读设备基本信息
返回值：0成功，<0失败
*/
int ReadDevInfo(DevInfo *pDevInfo);

/*
写液位报警配置
返回值：0成功，<0失败
*/
int WriteLiquidAlarmInfo(LiquidAlarmInfo *pInfo);

/*
读液位报警配置
返回值：0成功，<0失败
*/
int ReadLiquidAlarmInfo(LiquidAlarmInfo *pInfo);

#endif

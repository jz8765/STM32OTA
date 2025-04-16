#ifndef CONFIG_H_
#define CONFIG_H_

#define ADDR_LEN 64
#define SEC_INFO_LEN 16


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
	unsigned char iIsMaster; //是否为主设备（有4G+LORA的设备才能成为主设备）
	unsigned char Reserved[256];//保留字节，后续扩展用
}DevInfo;

typedef struct{
	int iRange; //量程，单位：cm
	int iUpThreshold; //报警上限，单位:cm，超过这个限制，报警
	int iDownThreshold; //报警下限，单位：cm，低于这个限制，报警
	unsigned char Reserved[256];//保留字节，后续扩展用
}LiquidAlarmInfo; 

typedef struct{
	int iChn;	//信道号
	int iBitRate;//波特率
	int GroupId[SEC_INFO_LEN]; //LORA组ID
	unsigned char Reserved[256];//保留字节，后续扩展用
}LoraCfg;

typedef struct{
	char* ServerAddr[ADDR_LEN];//服务器地址，可以是IP，也可以是域名
	int iPort;//服务器端口号
	char* UserName[SEC_INFO_LEN];//用户名
	char* PassWord[SEC_INFO_LEN];//密码
	unsigned char Reserved[256];//保留字节，后续扩展用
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

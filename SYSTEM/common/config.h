#ifndef CONFIG_H_
#define CONFIG_H_

#define ADDR_LEN 64
#define SEC_INFO_LEN 16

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



#endif

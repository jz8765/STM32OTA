#ifndef _CMD_HANDLER_H_
#define _CMD_HANDLER_H_

#define PACK_HEAD_LEN sizeof(cmd_head)



#pragma pack(1)

#define isDigit(c)	(((c)>='0')&&((c)<='9'))
#define isUpperLtr(c) (((c)>='A')&&((c)<='Z'))
#define isHexLowerLtr(c) (((c)>='a')&&((c)<='f'))
#define isSpace(c) ((c) == ' ')

typedef union
{
	unsigned char byte;
	struct{
		unsigned char norespond:1;	//不需要响应值
		unsigned char bin:1;		//二进制格式
		unsigned char json:1;		//json格式
		unsigned char res1:2;		//保留位
		unsigned char sec:1;		//格式：秒
		unsigned char will:1;		//遗嘱位。服务器发送的
		unsigned char res:1;		//保留位
	}bits;
}cmd_flag;

typedef struct cmdHead{
	unsigned char headbyte;	//0x41
	cmd_flag flag;
	unsigned int cmd_id;				//报文唯一消息对码
	unsigned short cmd;					//功能码
	unsigned char dev_type;			//发送方类型
	unsigned char dev_id[10];		//发送方编号
	unsigned char ver;					//报文版本号
	unsigned int time;			//时间：秒
	unsigned int time_ms;		//时间：毫秒
	unsigned char totalpackcnt;	//总包数
	unsigned char packcnt;			//当前包数
}cmd_head;

//typedef struct updatestate{
//	char version[6];		
//	unsigned int size;				//文件大小 
//	unsigned int recvedSize; 	//已接收文件大小
//	char url[128];						//升级文件下载路径
//	unsigned char isUrlValid;	//0未知， 1 有效， 2 无效
//	unsigned int updateTime;
//	unsigned int crc;
//}UpdateState;

//登录请求（只有固定长度部分）
typedef struct loginReq{
	unsigned char deviceType;
	unsigned char deviceNo[10];
	unsigned char version[6];
	unsigned char deviceModel[10];
	unsigned char longitude[8];
	unsigned char latitude[8];
	unsigned char phone[18];
	unsigned char contentType[6];
}login_request;

//登录应答（只有固定长度部分）
typedef struct loginReply{
	unsigned char result;
	unsigned char serverNo[10];
	unsigned char serverAddr[15];
	int serverPort;
	//unsigned char serverTime[8];
	unsigned int serverTime_sec;
	unsigned int serverTime_msec;
	int heartbeat;
	int collect;
	unsigned char secret[16];
	unsigned char tamper[4];
	unsigned char autolearn;
	unsigned char city[6];
	unsigned char road[12];
}login_reply;


//查询灯时服务器的请求（只有固定长度部分）
typedef struct CheckLightInforReq{
	unsigned char deviceType;
	unsigned char deviceNo[10];
	unsigned char Road[10];
}CheckLightInfor_request;

//查询灯饰服务器的应答（只有固定长度部分）
typedef struct CheckLightInfor_Reply{
	unsigned char result;
	unsigned char serverNo[10];
	unsigned char serverAddr[15];
	int serverPort;
	
	unsigned int serverTime_sec;
	unsigned int serverTime_msec;
	int heartbeat;
	int collect;
	unsigned char secret[16];
	unsigned char tamper[4];
	
}CheckLightInfor_reply;

//接收app设置参数的应答（只有固定长度部分）
typedef struct SetDeviceParamInfor_Req{
	unsigned char result;
}SetDeviceParamInfor_request;

typedef struct cmd_{
	unsigned char* pData;
	int buffLen;
	int dataLen;
	int parsePos;
}cmd;
#pragma pack()
unsigned int SeralizeHead(unsigned char* buf, int buflen, unsigned short cmd, unsigned int msgid);
void printBuff(unsigned char* buff, int len, char* prefix);
char is_id_valid(char* buf, int len);
char is_id_error(char* buf, int len);
char* getRealStart(char* str);
cmd_head* DeSerializeHead(unsigned char* buff, int bufLen);
int Login_serialize(unsigned char* buff, int buflen);
int Login_deserialize(unsigned char* buff, int datalen, unsigned char* sysTimeValid);
int Build10003(unsigned char* buffer, int buffLen, unsigned char* ScheduleSchemes, int schemesLen);
int Insert10006To10003(unsigned char* targetBuf, int targetBufLen, unsigned char* cmd10006, int cmdLen);
int Get10003Cmd(unsigned char* buffer, int bufflen);
int Get10003From10009(unsigned char* buffer, int bufflen);
int Build5014(unsigned char* buff, int buffLen, unsigned int cmdid, char* workMode, char*psId, unsigned short cycleN,unsigned int nextExecSec,unsigned char* tmpBuff, int tmpBuffLen);

int CMD10009_Seralize(unsigned char* buff, int buffLen, char* workMode, unsigned int timeStamp,char* road, unsigned char* phaseInfo, int phaseInfoLen);
int NotifyDeviceChange(unsigned char* buff, int buffLen, unsigned char eventId, unsigned int time, char* desc);
int Reboot_Deserialize(unsigned char* buff, int datalen);
int CheckLightMQTT_Information_serialize(unsigned char* buff, int buflen);
void AttachCmd(cmd* pCmd,unsigned char*pBuff, int BuffLen, int StartPos);
void Update_Deseralize(unsigned char* buff, int dataLen);
int LogRespond_Seralize(unsigned char* buff, int buffLen, unsigned char* log, int logLen);
int BuildEchoCmd(unsigned char* buff, int buffLen, unsigned char GPSState);
int ReportDevError(unsigned char* buff, int buffLen, unsigned short code, unsigned char type, unsigned int time);
int BuildSimpleReply(unsigned char* buff, int buffLen, unsigned short cmd, unsigned int cmdid, unsigned char result);
/*命令组包与解析*/
int CMDWriteByte(cmd* pCmd, unsigned char val);
int CMDWriteShort(cmd* pCmd, short val);
int CMDWriteInt(cmd* pCmd, int val);
int CMDWriteFloat(cmd* pCmd, float val);
int CMDWriteDouble(cmd* pCmd, double val);
int CMDWriteByteArray(cmd* pCmd, unsigned char* p, int len);
int CMDWriteString(cmd* pCmd, char* val);
int CMDWriteFixdString(cmd* pCmd, char* val, int len);	//写固定长度字符串
int BuildSosCmd(unsigned char* buff, int buffLen);
unsigned char CMDReadByte(cmd* pCmd);
short CMDReadShort(cmd* pCmd);
int CMDReadInt(cmd* pCmd);
//float CMDReadFloat(cmd* pCmd);
//double CMDReadDouble(cmd* pCmd);
unsigned char* CMDReadBytes(cmd* pCmd, int len);
char* CMDReadString(cmd* pCmd);
int Build20004(unsigned char* buff, int buffLen, unsigned int cmdid, unsigned char* tmpBuff, int tmpBufflen);

void AttachHaixinCmd(cmd* pCmd,unsigned char*pBuff, int BuffLen, int dataLen);
#endif


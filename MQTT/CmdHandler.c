#include "CmdHandler.h"
#include "type.h"
#include "sys.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern char g_psid[24];
extern char g_version[6];

extern char g_CardNum[21];
#define DEVICE_TYPE_FONTTSC 25
unsigned int g_cmdid = 1;	//报文消息对码
unsigned char g_dev_id[10];	//设备ID
extern unsigned char g_dev_id_0[11];	//设备ID:最后多一位，最后一位写0
//extern unsigned char g_phone_num[21];
unsigned char g_road_id_0[13];//RoadId take 12 bytes in protocol. add one byte 0x00 as string end in C
char g_city_code[8];
unsigned char g_workMode[32];

unsigned char g_dev_model[10]="FRONTTSC01";	//设备型号
unsigned char g_phone_num[21];	//物联网卡手机号
#define CERT_LEN 16
char g_certificate[CERT_LEN] = "cccccccccccccccc";	//认证证书
#define SLOT_CONFIG_BUFF_LEN 512
unsigned char slotCfgbuff[SLOT_CONFIG_BUFF_LEN];

//extern char dbgbuffer[128];

void AttachCmd(cmd* pCmd,unsigned char*pBuff, int BuffLen, int dataLen){
	if(NULL == pCmd){
		return ;
	}
	pCmd->pData = pBuff;
	pCmd->dataLen = dataLen;
	pCmd->buffLen = BuffLen;
	pCmd->parsePos = PACK_HEAD_LEN;
}

void AttachHaixinCmd(cmd* pCmd,unsigned char*pBuff, int BuffLen, int dataLen){
	if(NULL == pCmd){
		return ;
	}
	pCmd->pData = pBuff;
	pCmd->dataLen = dataLen;
	pCmd->buffLen = BuffLen;
	pCmd->parsePos = 0;
}

int CMDWriteByte(cmd* pCmd, unsigned char val){
	if((NULL == pCmd) || (NULL == pCmd->pData)){
		printf("param error.\r\n");
		return -1;
	}
	if(pCmd->dataLen+sizeof(unsigned char) > pCmd->buffLen){
		printf("cmd len error.\r\n");
		return -2;
	}
	memcpy(pCmd->pData+pCmd->dataLen, (unsigned char*)&val, sizeof(unsigned char));
	pCmd->dataLen+=sizeof(unsigned char);
	return pCmd->dataLen;
}

int CMDWriteShort(cmd* pCmd, short val){
	if((NULL == pCmd) || (NULL == pCmd->pData)){
		printf("param error.\r\n");
		return -1;
	}
	if(pCmd->dataLen+sizeof(short) > pCmd->buffLen){
		printf("cmd len error.\r\n");
		return -2;
	}
	memcpy(pCmd->pData+pCmd->dataLen, (unsigned char*)&val, sizeof(short));
	pCmd->dataLen += sizeof(short);
	return pCmd->dataLen;
}

int CMDWriteInt(cmd* pCmd, int val){
	if((NULL == pCmd) || (NULL == pCmd->pData)){
		printf("param error.\r\n");
		return -1;
	}
	if(pCmd->dataLen+sizeof(int) > pCmd->buffLen){
		printf("cmd len error.\r\n");
		return -2;
	}
	memcpy(pCmd->pData+pCmd->dataLen, (unsigned char*)&val, sizeof(int));
	pCmd->dataLen += sizeof(int);
	return pCmd->dataLen;
}

int CMDWriteFloat(cmd* pCmd, float val){
	if((NULL == pCmd) || (NULL == pCmd->pData)){
		printf("param error.\r\n");
		return -1;
	}
	if(pCmd->dataLen+sizeof(int) > pCmd->buffLen){
		printf("cmd len error.\r\n");
		return -2;
	}
	memcpy(pCmd->pData+pCmd->dataLen, (unsigned char*)&val, sizeof(int));
	pCmd->dataLen += sizeof(int);
	return pCmd->dataLen;
}

int CMDWriteDouble(cmd* pCmd, double val){
	if((NULL == pCmd) || (NULL == pCmd->pData)){
		printf("param error.\r\n");
		return -1;
	}
	if(pCmd->dataLen+sizeof(double) > pCmd->buffLen){
		printf("cmd len error.\r\n");
		return -2;
	}
	memcpy(pCmd->pData+pCmd->dataLen, (unsigned char*)&val, sizeof(double));
	pCmd->dataLen += sizeof(double);
	return pCmd->dataLen;
}

int CMDWriteByteArray(cmd* pCmd, unsigned char* p, int len){
	if((NULL == pCmd) || (NULL == pCmd->pData)){
		printf("param error.\r\n");
		return -1;
	}
	if(pCmd->dataLen + len > pCmd->buffLen){
		printf("cmd len error.\r\n");
		return -2;
	}
	memcpy(pCmd->pData+pCmd->dataLen,p,len);
	pCmd->dataLen += len;
	return pCmd->dataLen;
}

int CMDWriteString(cmd* pCmd, char* val){
	if((NULL == pCmd) || (NULL == pCmd->pData) || (NULL == val)){
		printf("param error.\r\n");
		return -1;
	}
	if(pCmd->dataLen + strlen(val)+1 > pCmd->buffLen){
		printf("cmd len error.\r\n");
		return -2;
	}
	memcpy(pCmd->pData+pCmd->dataLen,val,strlen(val)+1);
	pCmd->dataLen += (strlen(val)+1);
	return pCmd->dataLen;
}

int CMDWriteFixdString(cmd* pCmd, char* val, int len){
	int i,l;
	if((NULL == pCmd) || (NULL == pCmd->pData) || (NULL == val)){
		printf("param error.\r\n");
		return -1;
	}
	if(pCmd->dataLen + len > pCmd->buffLen){
		printf("cmd len error.\r\n");
		return -2;
	}
	l = strlen(val);
	//iLog::print("len:%d\n",l);
	if(l < len){
		for(i=0; i<(len-l); i++){
			pCmd->pData[pCmd->dataLen] = 0x20;
			pCmd->dataLen++;
		}
	}
	memcpy(pCmd->pData+pCmd->dataLen, val, l);
	pCmd->dataLen += l;
	return pCmd->dataLen;
}

unsigned char CMDReadByte(cmd* pCmd){
	return pCmd->pData[pCmd->parsePos++];
}

short CMDReadShort(cmd* pCmd){
	short val;
	memcpy(&val, pCmd->pData+pCmd->parsePos, sizeof(short));
	pCmd->parsePos += sizeof(short);
	//val = revbytes_uint16(val);
	return val;
}

int CMDReadInt(cmd* pCmd){
	int val;
	memcpy(&val, pCmd->pData+pCmd->parsePos, sizeof(int));
	pCmd->parsePos += sizeof(int);
	//val = revbytes_uint32(val);
	return val;
}

unsigned char* CMDReadBytes(cmd* pCmd, int len){
	pCmd->parsePos += len;
	return (unsigned char*)(pCmd->pData + (pCmd->parsePos - len));
}

char* CMDReadString(cmd* pCmd){
	int len = strlen((char*)(pCmd->pData+pCmd->parsePos));
	pCmd->parsePos += (len+1);
	return (char*)(pCmd->pData+(pCmd->parsePos - (len+1)));
}


unsigned int SeralizeHead(unsigned char* buf, int buflen, unsigned short cmd, unsigned int msgid)
{
	/*
	cmd_flag flag;
	flag.byte = 0;
	flag.bits.bin = 1;	//使用二进制格式
	flag.bits.sec = 1;
	unsigned int B_Time=0;
	cmd_head* pHead = NULL;
	if (NULL == buf || buflen <= PACK_HEAD_LEN){
			return 0;
	}
	memset(buf, 0, PACK_HEAD_LEN);
	pHead = (cmd_head*)buf;
	pHead->headbyte = 0x41;																	//报文头
	pHead->flag.byte = flag.byte;
	pHead->cmd_id =revbytes_uint32(msgid);								//报文消息对码
	printf("head cmdid:%X\r\n",pHead->cmd_id);
	pHead->cmd = revbytes_uint16(cmd);											//报文功能码
	pHead->dev_type = 0x18;									//设备类型：采样器
	memcpy(pHead->dev_id,g_dev_id_0,10);											//设备ID
	pHead->ver = 1;																					//报文版本号
//	read_3231_time();	
		
	B_Time = beijing_time_to_sec(&calendar);//获取此时时间戳
	//printf("B_Time时间戳 = %d\r\n",B_Time);
  pHead->time = revbytes_uint32(B_Time);
	
	pHead->totalpackcnt =1;
	pHead->packcnt = 1;
	buflen = PACK_HEAD_LEN;
	return g_cmdid++;//报文消息对码++
	*/
	return 0;
}
//MQTT接收的数据指针化
cmd_head* DeSerializeHead(unsigned char* buff, int bufLen)
{
	cmd_head* pHead=NULL;
	if (bufLen < sizeof(cmd_head))
		return NULL;
	pHead = (cmd_head*)buff;
	return pHead;
}

extern double gps_lat_lon[2];
extern char gps_lat_str[20];
extern char gps_lon_str[20];
void printBuff(unsigned char* buff, int len, char* prefix){
	int i=0;
	printf("%s:",prefix);
	for(i=0; i<len; i++){
		if(i%10 == 0){
			printf("\r\n");
		}
		printf("%02X ",buff[i]);
	}
	printf("\r\n");
}

/*
void Show10003_(unsigned char* data, int datalen){
	int len;
	unsigned char cnt,cnt1,cnt2;
	cmd Cmd;
	unsigned char* p10003Data = data;
	AttachCmd(&Cmd,p10003Data, datalen, datalen);
	printf("DeviceType:%d\r\n",CMDReadByte(&Cmd));
	printBuff(CMDReadBytes(&Cmd,10),10,"DEVID");
	CMDReadBytes(&Cmd,4);
	printf("MaxGreenFlash:%d\r\n",CMDReadByte(&Cmd));
	printf("MaxSidewalkFlash:%d\r\n",CMDReadByte(&Cmd));
	CMDReadByte(&Cmd);//maxyellow
	CMDReadByte(&Cmd);//maxallred
	CMDReadByte(&Cmd);//mingreen
	CMDReadByte(&Cmd);//minred
	cnt = CMDReadByte(&Cmd);//cnt
	//printf("CNT:%d\r\n",cnt);
	for(int i=0; i<cnt; i++){
		printf("Type:%d\r\n",CMDReadByte(&Cmd));
		printf("ApplyTo:%s\r\n",CMDReadString(&Cmd));
		cnt1 = CMDReadByte(&Cmd);
		printf("cnt1:%d\r\n",cnt1);
		for(int j=0; j<cnt1; j++){
			printBuff(CMDReadBytes(&Cmd,9),9,"	Start");
			printBuff(CMDReadBytes(&Cmd,9),9,"	End");
			CMDReadBytes(&Cmd,4);
			printf("	Cycle:%d\r\n",CMDReadInt(&Cmd));
			cnt2 = CMDReadByte(&Cmd);
			printf("cnt2:%d\r\n",cnt2);
			for(int k=0; k<cnt2; k++){
				char* phase = CMDReadString(&Cmd);
				int begin = CMDReadInt(&Cmd);
				int green = CMDReadInt(&Cmd);
				int yellow = CMDReadInt(&Cmd);
				int red = CMDReadInt(&Cmd);
				printf("		Phase:%s,begin:%d,green:%d,yellow:%d, red:%d\r\n",phase,begin,green,yellow,red);
			}
		}
	}
}

int Trans10006To10003(unsigned char* buffer, int buffLen, unsigned char* cmd10006, int cmdLen){
	cmd Builder;
	SeralizeHead(buffer, buffLen, 10003, 10003); //初始化报文头
	AttachCmd(&Builder, buffer, buffLen, PACK_HEAD_LEN);
	CMDWriteByte(&Builder, 0x18);
	CMDWriteByteArray(&Builder, g_dev_id_0, 10);
	CMDWriteByte(&Builder,0x20);CMDWriteByte(&Builder,0x20);CMDWriteByte(&Builder,0x20);CMDWriteByte(&Builder,0x20);
	CMDWriteByte(&Builder,3);//maxGreenFlash
	CMDWriteByte(&Builder,3);//maxSideWalkFlash
	CMDWriteByte(&Builder,3);//maxYellow
	CMDWriteByte(&Builder,1);//maxAllRed
	CMDWriteByte(&Builder,8);//minGreen
	CMDWriteByte(&Builder,8);//minRed
	CMDWriteByte(&Builder,1);//scheduleSchemeCount
	int offset = 11;
	CMDWriteByteArray(&Builder,cmd10006+offset,1); //type
	offset += 1;
	int len = strlen((char*)(cmd10006+offset))+1;//applyto的长度
	CMDWriteString(&Builder,(char*)cmd10006+offset);//applyto
	offset += len;
	CMDWriteByteArray(&Builder,cmd10006+offset,1);
	unsigned char phaseSchemeCnt = cmd10006[offset];
	printf("PhaseSchemeCnt:%d\r\n",phaseSchemeCnt);
	offset += 1;
	for(int i=0; i<phaseSchemeCnt; i++){
		CMDWriteByteArray(&Builder,(cmd10006+offset),22);//startTime+endTime+temp
		offset += 22;
		len = strlen((char*)(cmd10006+offset))+1;//psid的长度
		memcpy(g_psid,cmd10006+offset,len);
		offset += len; //跳过psid
		CMDWriteByteArray(&Builder,(cmd10006+offset),4);//cycle
		offset += 4;
		offset += 2;// 跳过cycleCount
		unsigned char phaseCount = cmd10006[offset];
		printf("	phaseCount:%d\r\n",phaseCount);
		CMDWriteByte(&Builder,phaseCount);
		offset ++;
		for(int j=0; j<phaseCount; j++){
			//CMDWriteByteArray(&Builder,(cmd10006+offset),cmdLen-offset);
			len = strlen((char*)(cmd10006+offset))+1;
			CMDWriteString(&Builder,(char*)cmd10006+offset);//phase
			offset += len;
			CMDWriteByteArray(&Builder,cmd10006+offset,16);//begin green yellow red
			offset += 16;
		}
	}
	printf("cmdLen:%d - offset:%d=%d\r\n",cmdLen,offset,cmdLen-offset);
	return Builder.dataLen;
}

int Build10003(unsigned char* buffer, int buffLen, unsigned char* ScheduleSchemes, int schemesLen){
	cmd Builder;
	SeralizeHead(buffer, buffLen, 10003, 10003); //初始化报文头
	AttachCmd(&Builder, buffer, buffLen, PACK_HEAD_LEN);
	CMDWriteByte(&Builder, 0x18);
	CMDWriteByteArray(&Builder, g_dev_id_0, 10);
	CMDWriteByte(&Builder,0x20);CMDWriteByte(&Builder,0x20);CMDWriteByte(&Builder,0x20);CMDWriteByte(&Builder,0x20);
	CMDWriteByte(&Builder,3);//maxGreenFlash
	CMDWriteByte(&Builder,3);//maxSideWalkFlash
	CMDWriteByte(&Builder,3);//maxYellow
	CMDWriteByte(&Builder,1);//maxAllRed
	CMDWriteByte(&Builder,8);//minGreen
	CMDWriteByte(&Builder,8);//minRed
	CMDWriteByte(&Builder,1);//scheduleSchemeCount
	
	CMDWriteByte(&Builder,1);//type
	CMDWriteString(&Builder,"");
	sprintf((char*)ScheduleSchemes+10,"235959999");
	CMDWriteByteArray(&Builder,ScheduleSchemes,schemesLen); //
	
	return Builder.dataLen;
}

int Get10003From10009(unsigned char* buffer, int bufflen){
	unsigned int publishTime = 0;
	unsigned int cmd10009bufsize = 512;
	unsigned char* phaseInfo = buffer+bufflen-cmd10009bufsize;
	int len = GetLightPhaseInfo(phaseInfo,cmd10009bufsize,&publishTime);
	if(len == 0){
		return 0;
	}
//	printBuff(phaseInfo,len,"cmd10009");
	len -= (strlen((char*)phaseInfo)+1);
	len = Build10003(buffer, bufflen-cmd10009bufsize, phaseInfo+strlen((char*)phaseInfo)+1, len);
	return len;
}

int Get10003Cmd(unsigned char* buffer, int bufflen){
	if(GetExecEnable() == 0){
		unsigned int publishTime = 0;
		unsigned int cmd10009bufsize = 512;
		unsigned char* phaseInfo = buffer+bufflen-cmd10009bufsize;
		int len = GetLightPhaseInfo(phaseInfo,cmd10009bufsize,&publishTime);
		if(len == 0){
			return 0;
		}
		printBuff(phaseInfo,len,"cmd10009");
		len -= (strlen((char*)phaseInfo)+1);
		len = Build10003(buffer, bufflen-cmd10009bufsize, phaseInfo+strlen((char*)phaseInfo)+1, len);
		return len;
	}
	else{
		if(GetPhaseCfgLen() <=1){
			printf("10003 Cfg is empty.\r\n");
			return 0;
		}
		int len = ReadPhaseCfg(buffer+PACK_HEAD_LEN,bufflen);
		return len+PACK_HEAD_LEN;
	}
}

int Build20004(unsigned char* buff, int buffLen, unsigned int cmdid, unsigned char* tmpBuff, int tmpBufflen){
	cmd Builder;
	int fileSize;
	unsigned char result = 0;
	SeralizeHead(buff, buffLen, 20004, cmdid);
	AttachCmd(&Builder, buff, buffLen, PACK_HEAD_LEN);
	
	{
		fileSize = GetPhaseCfgLen();
		if(fileSize > 1){//read phase info from local file.
			fileSize = ReadPhaseCfg(tmpBuff,fileSize);
			if(fileSize > 1)
				CMDWriteByte(&Builder,1);//result
				CMDWriteByteArray(&Builder, tmpBuff, fileSize);
		}
		else{//read phase info from simpled buff
			fileSize = Get10003From10009(tmpBuff,tmpBufflen);
			if(fileSize > 0){
				CMDWriteByte(&Builder,1);//result
				CMDWriteByteArray(&Builder, tmpBuff+PACK_HEAD_LEN, fileSize - PACK_HEAD_LEN);
			}
			else{
				CMDWriteByte(&Builder,0);
			}
		}
	}
	return Builder.dataLen;
}


int Insert10006To10003(unsigned char* targetBuf, int targetBufLen, unsigned char* cmd10006, int cmdLen){
	int len_10003,len_10006,ret;
	len_10006 = cmdLen;
	ret = 0;
	len_10003 = Get10003From10009(targetBuf,targetBufLen);
	//printBuff(targetBuf,len_10003,"cmd10003 short");
	if((len_10003 == 0) && (len_10006 == 0)){
		//printf("Error:Both 10003 and 10006 empty.\r\n");
		return 0;
	}
	if((len_10003 > 0) && (cmdLen == 0)){
		Show10003_(targetBuf,len_10003);
		return len_10003;
	}
	else if((len_10003 == 0) && (len_10006 > 0)){
		printf("%s:%d\r\n",__FILE__,__LINE__);
		ret = Trans10006To10003(targetBuf,targetBufLen,cmd10006+PACK_HEAD_LEN,cmdLen);
		printBuff(targetBuf,ret,"cmd10003 from 10006");
		Show10003_(targetBuf,ret);
	}
	else if((len_10003 > 0) && (len_10006 > 0)){
		if(targetBufLen > (PACK_HEAD_LEN*2 + len_10003 + len_10006 + 30)){
			unsigned char* p10003 = targetBuf;
			//unsigned char* p10006 = targetBuf+PACK_HEAD_LEN+len_10003+len_10006+20;
			unsigned char PhaseSchemeCnt,PhaseCnt;
			
			//printBuff(cmd10006,cmdLen,"cmd100062");
			cmd Cmd10006;
			cmd Cmd10006W;
			AttachCmd(&Cmd10006,cmd10006, len_10006+PACK_HEAD_LEN, len_10006);
			AttachCmd(&Cmd10006W,p10003+len_10003-PACK_HEAD_LEN,len_10006+PACK_HEAD_LEN,PACK_HEAD_LEN);
			CMDReadByte(&Cmd10006);//deviceType
			CMDReadBytes(&Cmd10006,10);//deviceId
			//printBuff(CMDReadBytes(&Cmd10006,10),10,"devId");
			CMDWriteByte(&Cmd10006W,CMDReadByte(&Cmd10006));//type
			CMDWriteString(&Cmd10006W,CMDReadString(&Cmd10006));//applyTo
			PhaseSchemeCnt = CMDReadByte(&Cmd10006);
			printf("PhaseSchemeCnt:%d\r\n",PhaseSchemeCnt);
			CMDWriteByte(&Cmd10006W,PhaseSchemeCnt);
			{
				for(int i=0; i<PhaseSchemeCnt; i++){
					CMDWriteByteArray(&Cmd10006W,CMDReadBytes(&Cmd10006,9),9);//startTime
					CMDWriteByteArray(&Cmd10006W,CMDReadBytes(&Cmd10006,9),9);//endTime
					CMDWriteByteArray(&Cmd10006W,CMDReadBytes(&Cmd10006,4),4);//template
					char* t = CMDReadString(&Cmd10006);//PSID
					
					if((strlen(t) > 0) && (strlen(t) < 20)){
						strcpy(g_psid,t);
					}
					else{
						printf("psid len error: %d\r\n",strlen(t));
						ret = 0;
						return ret;
					}
					//printf("	Cycle:%d\r\n",CMDReadInt(&Cmd10006,1));
					printf("%s:%d\r\n",__FILE__,__LINE__);
					CMDWriteInt(&Cmd10006W,revbytes_uint32(CMDReadInt(&Cmd10006)));
					CMDReadShort(&Cmd10006);//cycleCount
					
					PhaseCnt = CMDReadByte(&Cmd10006);
					printf("	PhaseCount:%d\r\n",PhaseCnt);
					CMDWriteByte(&Cmd10006W,PhaseCnt);
					for(int j=0; j<PhaseCnt; j++){
						char* tmp = CMDReadString(&Cmd10006);
						//printf("		Phase:%s\r\n",tmp);
						CMDWriteString(&Cmd10006W,tmp);
						//printf("		begin:%d\r\n",CMDReadInt(&Cmd10006));
						unsigned int iTmp = revbytes_uint32(CMDReadInt(&Cmd10006));
						//printf("Begin:%x\r\n",iTmp);
						CMDWriteInt(&Cmd10006W,iTmp);
						//printf("		green:%d\r\n",CMDReadInt(&Cmd10006));
						CMDWriteInt(&Cmd10006W,revbytes_uint32(CMDReadInt(&Cmd10006)));
						//printf("		yellow:%d\r\n",CMDReadInt(&Cmd10006));
						CMDWriteInt(&Cmd10006W,revbytes_uint32(CMDReadInt(&Cmd10006)));
						//printf("		red:%d\r\n",CMDReadInt(&Cmd10006));
						CMDWriteInt(&Cmd10006W,revbytes_uint32(CMDReadInt(&Cmd10006)));
					}
				}
			}
			p10003[PACK_HEAD_LEN+21]++;
			//printf("%s:%d\r\n",__FILE__,__LINE__);
			Show10003_(p10003,len_10003+len_10006+PACK_HEAD_LEN);
			ret = len_10003+len_10006+PACK_HEAD_LEN;
		}
		else{
			printf("Error:Target Buff not enough to parse this CMD Combination\r\n.");
		}
	}
	return ret;
}


int CMD10009_Seralize(unsigned char* targetBuff, int buffLen, char* workMode, unsigned int timeStamp, char* road,unsigned char* phaseInfo, int phaseInfoLen){
	cmd Builder;
	//unsigned int B_Time=0;
	unsigned char tmp[8];
	Device_GPSInfor_Struct gpsInfo;
	SeralizeHead(targetBuff, buffLen, 10009, 10009); //初始化报文头
	AttachCmd(&Builder, targetBuff, buffLen, PACK_HEAD_LEN);
	CMDWriteByte(&Builder, 0x18);
	CMDWriteByteArray(&Builder, g_dev_id_0, 10);
	CMDWriteString(&Builder, workMode);
	//B_Time = beijing_time_to_sec(&calendar);//获取此时时间戳
	printf("send scheme start %d\r\n",timeStamp);
	CMDWriteInt(&Builder, revbytes_uint32(timeStamp+8*3600));
	CMDWriteInt(&Builder, 0);
	CMDWriteFixdString(&Builder, road, 12);
	GetGpsState(&gpsInfo);
	revbytes_double(gpsInfo.Longitude,tmp);
	CMDWriteByteArray(&Builder, tmp, 8);
	revbytes_double(gpsInfo.Latitude,tmp);
	CMDWriteByteArray(&Builder, tmp, 8);
	CMDWriteByteArray(&Builder, phaseInfo, phaseInfoLen);
	return Builder.dataLen;
}
int BuildEchoCmd(unsigned char* buff, int buffLen, unsigned char GPSState){
	cmd Builder;
	SeralizeHead(buff, buffLen, 5005, 5005);
	AttachCmd(&Builder, buff, buffLen, PACK_HEAD_LEN);
	CMDWriteByteArray(&Builder,(unsigned char*)g_city_code,6);
	CMDWriteByteArray(&Builder,(unsigned char*)g_road_id_0,12);
	CMDWriteByteArray(&Builder,(unsigned char*)g_version,6);
	CMDWriteByte(&Builder,GPSState);
	CMDWriteByte(&Builder,0);
	return Builder.dataLen;
}


int BuildSosCmd(unsigned char* buff, int buffLen){
	if(buffLen < 1024){
		return 0;
	}
	cmd Builder;
	Device_GPSInfor_Struct gpsInfo;
	SeralizeHead(buff, buffLen, 6000, 6000);
	AttachCmd(&Builder, buff, buffLen, PACK_HEAD_LEN);
	GetGpsState(&gpsInfo);
	sprintf((char*)buff+512,"ID:%s;Coord:(%f,%f) HELP ME!\r\n",g_CardNum,gpsInfo.Longitude,gpsInfo.Latitude);
	CMDWriteString(&Builder,(char*)buff+512);
	printf("SOS Msg:%s\r\n",buff+512);
	return Builder.dataLen;
}

int Build5014(unsigned char* buff, int buffLen, unsigned int cmdid, char* workMode, char*psId, unsigned short cycleN,unsigned int nextExecSec,unsigned char* tmpBuff, int tmpBuffLen){
	cmd Builder;
	int fileSize;
	SeralizeHead(buff, buffLen, 5014, cmdid);
	AttachCmd(&Builder, buff, buffLen, PACK_HEAD_LEN);
	CMDWriteByte(&Builder,24);
	CMDWriteByteArray(&Builder,(unsigned char*)g_DeviceP.devID,10);
	CMDWriteString(&Builder, workMode);
	CMDWriteString(&Builder,psId);
	CMDWriteShort(&Builder,revbytes_uint16(cycleN));
	CMDWriteInt(&Builder,revbytes_uint32(nextExecSec));
	CMDWriteInt(&Builder,revbytes_uint32(0));
	//slotMapping
	if((g_pSlotLocal == NULL) || (g_pSlotLocal->slotNum <=0) || (g_pSlotLocal->slotNum > 16)){
		ReadSlotFromLocal();
	}

	CMDWriteByte(&Builder,0);
	//deviceMapping
	CMDWriteByte(&Builder,1);
	CMDWriteByteArray(&Builder,g_dev_id_0,10);
	return Builder.dataLen;
}


int BuildSimpleReply(unsigned char* buff, int buffLen, unsigned short cmd, unsigned int cmdid, unsigned char result){
	struct cmd_ Builder;
	SeralizeHead(buff, buffLen, cmd, cmdid);
	AttachCmd(&Builder, buff, buffLen, PACK_HEAD_LEN);
	CMDWriteByte(&Builder, result);
	return Builder.dataLen;
}

int LogRespond_Seralize(unsigned char* buff, int buffLen, unsigned char* log, int logLen){
	cmd Builder;
	SeralizeHead(buff, buffLen, 5006, 5006);
	AttachCmd(&Builder, buff, buffLen, PACK_HEAD_LEN);
	CMDWriteInt(&Builder, revbytes_uint32(logLen));
	CMDWriteByteArray(&Builder, log, logLen);
	return Builder.dataLen;
}

int Login_serialize(unsigned char* buff, int buflen)
{
	char i;
	cmd Builder;
	Device_GPSInfor_Struct gpsInfo;
	unsigned char tmp[8] = {0,0,0,0,0,0,0,0};
	
	SeralizeHead(buff, buflen, 10001, 10001);	//初始化报文头
	AttachCmd(&Builder, buff, buflen, PACK_HEAD_LEN);
	CMDWriteByte(&Builder, 0x18);
	CMDWriteByteArray(&Builder, g_dev_id_0, 10);
	CMDWriteFixdString(&Builder, (char*)g_version, 6);
	sprintf((char*)g_dev_model,"TSCAdapter");
	CMDWriteFixdString(&Builder, (char*)g_dev_model, 10);
	GetGpsState(&gpsInfo);
	if(gpsInfo.GPSStat == 'A'){
		revbytes_double(gpsInfo.Longitude,tmp);
		CMDWriteByteArray(&Builder, tmp, 8);
		revbytes_double(gpsInfo.Latitude,tmp);
		CMDWriteByteArray(&Builder, tmp, 8);
		printf("Login pos:%f,%f\r\n",gpsInfo.Longitude,gpsInfo.Latitude);
	}
	else{
		CMDWriteByteArray(&Builder, tmp, 8);
		CMDWriteByteArray(&Builder, tmp, 8);
	}
	//sprintf((char*)g_phone_num, "NO CARD ID.");
	GetSimId(g_phone_num,20);
	//printf("simid len:%d\r\n",i);
	g_phone_num[20] = 0;
	CMDWriteFixdString(&Builder, (char*)g_phone_num+2, 18);
	printf("phoneNum:%s\r\n",g_phone_num);
	sprintf((char*)tmp,"binary");
	CMDWriteByteArray(&Builder,tmp,6);
	CMDWriteByte(&Builder, 0);
	return Builder.dataLen;
}

int ReportDevError(unsigned char* buff, int buffLen, unsigned short code, unsigned char type, unsigned int time){
	cmd Builder;
	SeralizeHead(buff, buffLen, 10010, 10010);	//初始化报文头
	AttachCmd(&Builder, buff, buffLen, PACK_HEAD_LEN);
	sprintf((char*)buff+512,"%02d",code);
	CMDWriteByteArray(&Builder,buff+512,2);
	CMDWriteByte(&Builder,type);
	CMDWriteInt(&Builder, revbytes_uint32(time));
	CMDWriteInt(&Builder, 0);
	CMDWriteFixdString(&Builder,g_version,6);
	return Builder.dataLen;
}

int NotifyDeviceChange(unsigned char* buff, int buffLen, unsigned char eventId, unsigned int time, char* desc){
	cmd Builder;
	SeralizeHead(buff, buffLen, 10017, 10017);	//初始化报文头
	AttachCmd(&Builder, buff, buffLen, PACK_HEAD_LEN);
	CMDWriteByte(&Builder, 0x18);
	CMDWriteByteArray(&Builder, g_dev_id_0, 10);
	CMDWriteByte(&Builder,eventId);
	CMDWriteInt(&Builder,revbytes_uint32(time));
	CMDWriteInt(&Builder,0);
	CMDWriteString(&Builder,desc);
	return Builder.dataLen;
}

int Reboot_Deserialize(unsigned char* buff, int datalen){
	cmd Cmd;
	AttachCmd(&Cmd, buff, datalen, datalen);
	if(CMDReadByte(&Cmd) == 0x18){
		unsigned char* devid = CMDReadBytes(&Cmd,10);
		if(memcmp(g_dev_id_0,devid,10)){
			printf("10023 CMD Error: device id %s not correct.\r\n",devid);
			return 0;
		}
		return CMDReadByte(&Cmd);
	}
	else{
		printf("10023 CMD Error:device Type not 24.\r\n");
		return 0;
	}
}

void Update_Deseralize(unsigned char* buff, int dataLen){
	cmd Cmd;
	char version[7];
	unsigned int size;
	char url[128];
	AttachCmd(&Cmd, buff, dataLen, dataLen);
	unsigned char* tmp = CMDReadBytes(&Cmd,6);
	memcpy(version,tmp,6);
	version[6] = 0;
	CMDReadBytes(&Cmd,4);
	size = CMDReadInt(&Cmd);
	tmp = (unsigned char*)CMDReadString(&Cmd);
	memcpy(url,tmp,strlen((char*)tmp)+1);printf("Start OTA\r\n");
	UpdateROM(version,size,url);
}

int WriteDeviceId_deserialize(unsigned char* buff, int dataLen){
	cmd Cmd;
	AttachCmd(&Cmd, buff, dataLen, dataLen);
	
	
}

int Login_deserialize(unsigned char* buff, int datalen, unsigned char* sysTimeValid){
	cmd Cmd;
	unsigned char temp[24];
	unsigned char road[18];
	unsigned char* pTmp;
	int iTemp;
	int cnt;
	int i;
	int result = 0;
	AttachCmd(&Cmd, buff, datalen, datalen);
	result = CMDReadByte(&Cmd);
	if(result == 1){
		printf("Login success.\r\n");
		pTmp = CMDReadBytes(&Cmd, 10);//serverNo
		pTmp = CMDReadBytes(&Cmd, 15);//serverAddr
		iTemp = CMDReadInt(&Cmd);//serverPort
		printf("ServerPort:%d\r\n",iTemp);
		iTemp = CMDReadInt(&Cmd);//serverTime
		printf("ServerTime:%d\r\n",iTemp);
		if(fabs(iTemp - ReadDs3231TimeStamp()) > 600){
			printf("System Time not valid!!\r\n");
			SetSysTimeState(0);
		}
		else{
			printf("System Time valid!!\r\n");
			 SetSysTimeState(1);
		}
		
		CMDReadInt(&Cmd);	//serverTime毫秒
		CMDReadInt(&Cmd);	//heartBeat
		CMDReadInt(&Cmd);	//collect
		CMDReadBytes(&Cmd, 20);//SECRET AND TAMPER
		iTemp = CMDReadByte(&Cmd);
		printf("AutoLearn:%d\r\n",iTemp);
		memcpy(temp,CMDReadBytes(&Cmd,6),6);
		memcpy(g_city_code,temp,6);
		g_city_code[6] = 0;
		temp[6] = 0;
		printf("celluar:%s\r\n",temp);
		memcpy(temp+6,CMDReadBytes(&Cmd,12),12);
		temp[18] = 0;
		printf("road:%s\r\n",temp+6);
		memcpy(g_road_id_0,temp+6,12);
		
		read_file("road",road,18);
		if(is_id_valid((char*)temp,6)){
			if(memcmp(temp,road,18)){
				printf("Bind info changed, update road and celluar.\r\n");
				write_file("road",temp,18);
				printf("write road\r\n");
			}
			else{
				printf("Bind info not changed, nothing have to do.\r\n");
			}
		}
		else{
			if(road[0] == 0){
				printf("Still not bind, nothing have to do.\r\n");
			}
			else{
				printf("Device unbinded, erase bindInfo.\r\n");
				memset(road,0,18);
				write_file("road",road,18);
			//	EraseSlotInfo();
				//EraseSQSlotInfo();
//				Update
				UpdateSlotCfg(g_pSlotLocal);
				//SQ_UpdateSlotCfg(g_pSQSlotLocal);
			}
		}
		
		
		pTmp = (unsigned char*)CMDReadString(&Cmd);
		printf("topicPrefix:%s\r\n",pTmp);
		cnt = CMDReadByte(&Cmd);
		printf("topicCount:%d\r\n",cnt);
		for(i=0; i<cnt; i++){
			iTemp = CMDReadShort(&Cmd);
			printf("cmdCode[%d]:%d\r\n",i,iTemp);
			pTmp = (unsigned char*)CMDReadString(&Cmd);
			printf("Topic:%s\r\n",pTmp);
		}
	}
	else{
		printf("Login FAIL, result from server:%d\r\n",result);
	}
	return result;
}*/


//find if the string contains digit num 1-9
char is_id_valid(char* buf, int len)
{
	int i;
	for(i=0; i<len; i++){
		if (isDigit(buf[i]) || isUpperLtr(buf[i]) || isHexLowerLtr(buf[i]))
			return 1;
	}
	return 0;
}
unsigned char g_server_No[11];
unsigned char g_LightserverAdress[16];

char g_erased = 0;

//获取定长字符串的第一个非空格字符的起始位置
char* getRealStart(char* str){
	int result = 0;
	int len = strlen(str);
	int i = 0;
	if(len > 0){
		for(i=0; i<len; i++){
			if(str[i] != ' '){
				return str+i;
			}
		}
	}
	else{
		return NULL;
	}
}

char is_id_error(char* buf, int len){
	int i = 0;
	if(buf[0] == 0)
		return 0;
	for(i=0; i<len; i++){
		if(!(isDigit(buf[i]) || isUpperLtr(buf[i]) || isHexLowerLtr(buf[i]) || (buf[i] == 0x20))){
			printBuff((unsigned char*)buf, len, "RoadIdError");
			printf("System Reset because road id is error.\r\n");
			NVIC_SystemReset();
			return 1;
		}
	}
	return 0;
}


//发送方：设备 
//接收方：服务器
//功能：查询灯时MQTT的服务器信息
/*
int CheckLightMQTT_Information_serialize(unsigned char* buff, int buflen)
{
	char i;
	u16 K=0;
	CheckLightInfor_request* pReq;
	if (sizeof(CheckLightInfor_request)+1 > buflen){	//缓冲区容量不够
		return -1;
	}
	SeralizeHead(buff, buflen, 10035, 10035);	//初始化报文头
	
	//填充固定长度部分内容
	pReq = (CheckLightInfor_request*)(buff + PACK_HEAD_LEN);
	pReq->deviceType = DEVICE_TYPE_FONTTSC;
	memcpy(pReq->deviceNo, g_dev_id_0, 10);
	memcpy(pReq->Road, g_road_id_0,10);
 
	//填充非固定长度部分内容
	 
 
  printf("CheckLightInfor_request HEAD Size = %d\r\n",PACK_HEAD_LEN);
	printf("CheckLightInfor_request Size = %d\r\n",sizeof(CheckLightInfor_request));
	printf("CheckLightInfor_information Size = %d\r\n CheckLight_request information:\r\n",PACK_HEAD_LEN+sizeof(CheckLightInfor_request));
	
	for(K = 0;K<PACK_HEAD_LEN+sizeof(CheckLightInfor_request);K++){
	    printf("%2x ",buff[K]);
		  if(K%10== 0)
			{
				printf("\r\n");
			}
	}
	for(K = 0;K<PACK_HEAD_LEN+sizeof(CheckLightInfor_request);K++)
	{
	    printf("%c ",buff[K]);
		  if(K%10== 0)
			{
				printf("\r\n");
			}
	}
	return PACK_HEAD_LEN+sizeof(CheckLightInfor_request);
}

extern uint32_t g_lightPort ;
int CheckLightInfor_deserialize(unsigned char* buff, int buflen)
{
	unsigned char tmp[32];
	 
	unsigned char day,hour,min,sec;
	char* topicPrefix = NULL;
	CheckLightInfor_reply* pReply = NULL;
	int strLen = 0;
	unsigned char topicCount = 0;
	unsigned int serverTime;
	int i=0;
	
	
	
	pReply = (CheckLightInfor_reply*)(buff);
	if (pReply->result == 1)
	{
		 
		printf("CheckLightInfor result:%d\r\n",pReply->result);
		//printf(dbgbuffer);
		 
		
		memcpy(g_LightserverAdress,pReply->serverAddr,15);
		g_LightserverAdress[15] = 0;
		printf("LightServerIP:%s\r\n",pReply->serverAddr);
 
    printf("LightServerPort = %d\r\n",revbytes_uint32(pReply->serverPort));
		g_lightPort = revbytes_uint32(pReply->serverPort);
		
		return 1;
	}
	else{
	    return 0;
	}

}



int SetDeviceParam_Information_serialize(unsigned char* buff, int buflen)
{
	char i;
	u16 K=0;
	SetDeviceParamInfor_request* pReq;
	if (sizeof(SetDeviceParamInfor_request)+1 > buflen){	//缓冲区容量不够
		return -1;
	}
	SeralizeHead(buff, buflen, 20030, 20030);	//初始化报文头
	
	//填充固定长度部分内容
	pReq = (SetDeviceParamInfor_request*)(buff + PACK_HEAD_LEN);
	pReq->result = 1;
	 
 
	//填充非固定长度部分内容
	 
 
  printf("SetDeviceParamInfor_request HEAD Size = %d\r\n",PACK_HEAD_LEN);
	printf("SetDeviceParamInfor_request Size = %d\r\n",sizeof(SetDeviceParamInfor_request));
	printf("SetDeviceParamInfor_information Size = %d\r\n SetDeviceParamInforRequest information:\r\n",PACK_HEAD_LEN+sizeof(SetDeviceParamInfor_request));
	
	for(K = 0;K<PACK_HEAD_LEN+sizeof(SetDeviceParamInfor_request);K++)
	{
	    printf("%2x ",buff[K]);
		  if(K%10== 0)
			{
				printf("\r\n");
			}
	}
	for(K = 0;K<PACK_HEAD_LEN+sizeof(SetDeviceParamInfor_request);K++)
	{
	    printf("%c ",buff[K]);
		  if(K%10== 0)
			{
				printf("\r\n");
			}
	}
	return PACK_HEAD_LEN+sizeof(SetDeviceParamInfor_request);
}
*/

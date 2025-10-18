#include "delay.h"
#include "sys.h"
#include "string.h"
#include "stdio.h"
#include "stdarg.h"
#include "uart.h"
#include "24c08.h"
#include "config.h"
#include "lora.h"
#include <stdlib.h>
#include "gpio.h"
#include "wdt.h"

extern uint16_t g_uart2_recv_len;
extern uint8_t g_uart2_buff[128];

uint8_t gFlagMaster =0;
void Test24C64RW()
{
	char buf[32]="0123456789ABCDEF0123456789ABCDEF";
	int i=0;int j=0;
	u8 gFlagMaster =AT24C08_ReadOneByte(0x1FF0);
	for(i=0;i<8*1024/16;i++)
	{
		AT24C08_WriteByte(i*16,16,buf+((j++)%15));
		//AT24C08_WriteByte(i*16,16,buf+gFlagMaster%15);
	}
	buf[16]=0;
	for(i=0;i<8*1024/16;i++)
	{
		AT24C08_ReadByte(i*16,16,buf);
		printf("%s\n",buf);
	}
}
void Test24C64()
{
	//24C64测试
	MQTTCfg pMqttCfg;
	pMqttCfg.iPort = 1883;
	strcpy(pMqttCfg.ServerAddr,"mqtt.ydxf.net");
	strcpy(pMqttCfg.UserName,"GID_Equip@@@e_100_000121");
	strcpy(pMqttCfg.PassWord,"123456");
	WriteServerCfg(&pMqttCfg);
    //I2C_EE_WriteBuffer(write_data,0,5);
	//delayms(10);
	//I2C_EE_ReadBuffer(read_data,0,5);
}
/*
写MQTT服务器配置信息
pMqttCfg:服务器配置信息
返回值：0成功，<0失败
*/
int WriteServerCfg(MQTTCfg *pMqttCfg)
{
			int i = 0;
			int tmp = 0;
			u8 buffer[64] = {0};
			int addr = 0;

	
			MQTTCfg *pMqttCfgbuf = pMqttCfg;
	
			if(pMqttCfgbuf == NULL)
			{
				printf("%s:%d\r\n",__func__,__LINE__);
				return -1;
			}
			printf("%s:%d\r\n",__func__,__LINE__);
		addr =MQTTCfg24C08addr; 

//存储服务器地址
		tmp = strlen(pMqttCfgbuf->ServerAddr);
		if(tmp > ADDR_LEN-1)
		{	
			printf("%s:%d\r\n",__func__,__LINE__);
			return -1;
		}
		printf("%s:%d\r\n",__func__,__LINE__);
		buffer[0] = tmp;
		for(i = 0;i < tmp;i++)
		{			
				buffer[i+1] = pMqttCfgbuf->ServerAddr[i];	
		}
	  AT24C08_WriteByte(addr, tmp+1,buffer);		
		printf("%s:%d\r\n",__func__,__LINE__);
//存储服务器端口号
		addr += sizeof(pMqttCfgbuf->ServerAddr);
		memset(buffer,0,sizeof(buffer));
		if(pMqttCfgbuf->iPort < 0)
		{
			printf("%s:%d\r\n",__func__,__LINE__);
			return -1;
		}
		printf("%s:%d\r\n",__func__,__LINE__);
		for(i = 0; i<sizeof(pMqttCfgbuf->iPort); i++)
		{ 
			tmp = pMqttCfgbuf->iPort;
			buffer[i] = ((tmp & (0xFF000000 >> 8*i)) >> (24-8*i));
		}
		printf("%s:%d\r\n",__func__,__LINE__);
		AT24C08_WriteByte(addr,sizeof(pMqttCfgbuf->iPort),buffer);
		printf("%s:%d\r\n",__func__,__LINE__);
//存储用户名
		addr += sizeof(pMqttCfgbuf->iPort);
		tmp = strlen(pMqttCfgbuf->UserName);
		memset(buffer,0,sizeof(buffer));
		if(tmp > SEC_INFO_LEN-1)
		{
			printf("%s:%d\r\n",__func__,__LINE__);
			return -1;
		}
		printf("%s:%d\r\n",__func__,__LINE__);
		buffer[0] = tmp;
		for(i = 0;i < tmp;i++)
		{
				buffer[i+1] = pMqttCfgbuf->UserName[i];
		}
		printf("%s:%d\r\n",__func__,__LINE__);
		AT24C08_WriteByte(addr, tmp+1,buffer);		


//存储密码
		addr += sizeof(pMqttCfgbuf->UserName);
		tmp = strlen(pMqttCfgbuf->PassWord);
		memset(buffer,0,sizeof(buffer));

		if(tmp > SEC_INFO_LEN-1)
		{
			printf("%s:%d\r\n",__func__,__LINE__);
			return -1;
		}
		printf("%s:%d\r\n",__func__,__LINE__);
    buffer[0] = tmp;
		for(i = 0;i < tmp;i++)
		{
				buffer[i+1] = pMqttCfgbuf->PassWord[i];		
		}	
		AT24C08_WriteByte(addr, tmp+1,buffer);		
//写服务器订阅主题
		addr += sizeof(pMqttCfgbuf->PassWord);
		tmp = strlen(pMqttCfgbuf->ServerTopic);
		memset(buffer,0,sizeof(buffer));
		if(tmp > 31)
		{
			printf("%s:%d\r\n",__func__,__LINE__);
			return -1;
		}
		buffer[0] = tmp;
		for(i = 0;i < tmp;i++)
		{
				buffer[i+1] = pMqttCfgbuf->ServerTopic[i];		
		}	
		AT24C08_WriteByte(addr, tmp+1,buffer);	
//写MQTT组
		addr += sizeof(pMqttCfgbuf->ServerTopic);
		tmp = strlen(pMqttCfgbuf->MqttGroup);
		memset(buffer,0,sizeof(buffer));
		if(tmp > 23)
		{
			printf("%s:%d\r\n",__func__,__LINE__);
			return -1;
		}
		buffer[0] = tmp;
		for(i = 0;i < tmp;i++)
		{
				buffer[i+1] = pMqttCfgbuf->MqttGroup[i];		
			
		}	
		AT24C08_WriteByte(addr, tmp+1,buffer);	
		printf("%s:%d\r\n",__func__,__LINE__);
	
		return 0;


}



/*
读MQTT服务器配置信息
pMqttCfg:服务器配置信息
返回值：0成功，<0失败
*/
int ReadServerCfg(MQTTCfg *pMqttCfg)
{
		int i =0;
	  int addr = 0;
	  int tmp =0;
		u8 Serverbuf[ADDR_LEN] = {0};
	  u8 buffer[16] = {0};

	
		MQTTCfg* pMqttCfgbuf = pMqttCfg;
	
		addr =MQTTCfg24C08addr; 
		
//读取服务器地址
	    AT24C08_ReadByte(addr,1,&buffer[0]);	
			tmp = buffer[0];
		  if(tmp > 64)
			{
				 return -1;
			}
			memset(Serverbuf,0,sizeof(Serverbuf));		
			AT24C08_ReadByte(addr+1,tmp,Serverbuf);	
		  Serverbuf[tmp] = '\0';
			strncpy(pMqttCfgbuf->ServerAddr,(char*)Serverbuf,tmp);
			//printf("读取服务器地址：IP = %s \r\n",pMqttCfgbuf->ServerAddr);	
		
//读取服务器端口号
		  addr += sizeof(pMqttCfgbuf->ServerAddr);
			tmp = 0;
			for(i = 0; i<sizeof(pMqttCfgbuf->iPort); i++)//	先读取高四位，读取顺序是从高到低
			{
					AT24C08_ReadByte(addr+i,1,&buffer[i]);	
					tmp |= buffer[i] << (24-8*i);		
			}		
			pMqttCfgbuf->iPort = tmp;
//			printf("读取服务器端口号= %d \r\n",pMqttCfgbuf->iPort); 	
//读取用户名
			addr += sizeof(pMqttCfgbuf->iPort);
			AT24C08_ReadByte(addr,1,&buffer[0]);
			tmp = buffer[0];
			if(tmp > 16)
			{
					return -1;
			}
			memset(Serverbuf,0,sizeof(Serverbuf));
			AT24C08_ReadByte(addr+1,tmp,Serverbuf);
			Serverbuf[tmp] = '\0';
			strncpy(pMqttCfgbuf->UserName,(char*)Serverbuf,tmp);

			//printf("读取用户名 = %s  \r\n",pMqttCfgbuf->UserName);	


//读取密码	
			addr += sizeof(pMqttCfgbuf->UserName);			
			AT24C08_ReadByte(addr,1,&buffer[0]);
			tmp = buffer[0];
			if(tmp > 64)
			{
					return -1;
			}
			memset(Serverbuf,0,sizeof(Serverbuf));
			AT24C08_ReadByte(addr+1,tmp,Serverbuf);
			Serverbuf[tmp] = '\0';
			strncpy(pMqttCfgbuf->PassWord,(char*)Serverbuf,tmp);
//			printf("读取密码 = %s\r\n",pMqttCfgbuf->PassWord);			
//读服务器订阅主题		
			addr += sizeof(pMqttCfgbuf->PassWord);
			AT24C08_ReadByte(addr,1,&buffer[0]);
			tmp = buffer[0];
			if(tmp > 32)
			{
				return -1;
			}
			memset(Serverbuf,0,sizeof(Serverbuf));
			AT24C08_ReadByte(addr+1,tmp,Serverbuf);
			Serverbuf[tmp] = '\0';
			strncpy(pMqttCfgbuf->ServerTopic,(char*)Serverbuf,tmp);		
//      printf("订阅主题 = %s\r\n",pMqttCfgbuf->ServerTopic);				

//写MQTT组
			addr += sizeof(pMqttCfgbuf->ServerTopic);
			AT24C08_ReadByte(addr,1,&buffer[0]);
			tmp = buffer[0];
			if(tmp > 24)
			{
				return -1;
			}
			memset(Serverbuf,0,sizeof(Serverbuf));
			AT24C08_ReadByte(addr+1,tmp,Serverbuf);
			Serverbuf[tmp] = '\0';
			strncpy(pMqttCfgbuf->MqttGroup,(char*)Serverbuf,tmp);			
//			printf("MQTT组 = %s\r\n",pMqttCfgbuf->MqttGroup);	
		
			return 0;
}






 /*
写设备基本信息,设备信息在24C08的0地址起始位开始存储。
返回值：0成功，<0失败
 24C08 一共可以写入1024字节，每页16字节，共有64页
写字符串时在首地址先写字符串长度值，为了读取操作时读取正确长度的数据提供依据。
*/
int WriteDevInfo(DevInfo *pDevInfo)
{
	
		DevInfo *pDevInfobuf = pDevInfo;
	
		int addr = 0;
	  int tmp = 0;
		u8 buffer[32] = {0};
		int i =0;
		int j =0;
		int isalvenum= 0;
		u8 DeviceNObuf[16][16] = {0};

		if(pDevInfo == NULL)
		{
			return -1;
		}
		addr = DevInfo24C08addr;
//存储设备ID	
		tmp = strlen(pDevInfobuf->cDeviceId);
		if((tmp >= 16) && (pDevInfobuf->cDeviceId[0] != 0xFF))//目前预留给设备ID16字节，如果扩充则更改.0XFF表示EEPROM还没有被写过，是第一次写
		{
				return -1;
		
		}
		buffer[0] = tmp;
		for(i = 0;i < tmp;i++)
		{
				buffer[i+1] = pDevInfobuf->cDeviceId[i];	
		}
		AT24C08_WriteByte(addr, strlen((char*)pDevInfobuf->cDeviceId)+1,buffer);
//		printf("写cDeviceId = %s  %d  %d\r\n",buffer,buffer[0],sizeof(pDevInfobuf->cDeviceId));
				
//存储数据上报时间
			addr += sizeof(pDevInfobuf->cDeviceId);
			if(pDevInfobuf->iReportInterval < 0)
			{
				return -1;
			}
			for(i = 0; i<sizeof(pDevInfobuf->iReportInterval); i++)
			{
				tmp = pDevInfobuf->iReportInterval;
				buffer[i] = ((tmp & (0xFF000000 >> 8*i)) >> (24-8*i));
//				printf("写buffer[%d] = %d  \r\n",i,buffer[i]);
			}
//			printf("写iReportInterval = %d  \r\n",pDevInfobuf->iReportInterval);
				AT24C08_WriteByte(addr,sizeof(pDevInfobuf->iReportInterval),buffer);
		
		  
//存储主设备
			addr += sizeof(pDevInfobuf->iReportInterval);
			AT24C08_WriteByte(addr,sizeof(pDevInfobuf->iIsMaster),&pDevInfobuf->iIsMaster);
//printf("写iIsMaster = %d\r\n",pDevInfobuf->iIsMaster);
//保留字节里用161字节存储10个从设备的ID和设备个数
//存储从设备ID个数
			addr += sizeof(pDevInfobuf->iIsMaster);
			AT24C08_WriteByte(addr,sizeof(pDevInfobuf->cSlaveNum),(u8*)&pDevInfobuf->cSlaveNum);
//			printf("写cSlaveNum = %d\r\n",pDevInfobuf->cSlaveNum);
//主设备存储10个从设备ID号
			addr += sizeof(pDevInfobuf->cSlaveNum);
			isalvenum = pDevInfobuf->cSlaveNum;
			if(pDevInfobuf->iIsMaster == HOSTDEVICE)
			{
					for(i = 0; i < isalvenum;i++)//isalvenum
					{
						  FeedDog();
							tmp = strlen(pDevInfobuf->cSlaveDeviceId[i]);//设备ID字符串的长度
//							printf("设备ID字符串的长度[%i] = %d\r\n",i,tmp);
						  DeviceNObuf[i][0] = tmp;//字符串长度放在存储的第一位
						
							if(tmp > 16)
							{
									return -1;					
							}						
							for(j = 0;j < tmp;j++)
							{	
								  DeviceNObuf[i][j+1] = pDevInfobuf->cSlaveDeviceId[i][j];
							}
							AT24C08_WriteByte(addr,tmp+1,DeviceNObuf[i]);//addr+sizeof(pDevInfobuf->cSlaveDeviceId[i])*i
							addr += sizeof(pDevInfobuf->cSlaveDeviceId[i]);
							vTaskDelay(10);
					}				
			
			}			
//写mqttGroup
			memset(buffer,0,sizeof(buffer));
			tmp = strlen(pDevInfobuf->cMqttGroup);
			if((tmp > 15) && (pDevInfobuf->cMqttGroup[0] != 0xFF))
			{
					printf("MQTT组ID长度过长\r\n");
					return -1;

			}
			printf("%s:%d\r\n",__func__,__LINE__);
			buffer[0] = tmp;
			for(i = 0;i < tmp;i++)
			{
					buffer[i+1] = pDevInfobuf->cMqttGroup[i];	
			}
					AT24C08_WriteByte(addr,tmp+1,buffer);//tmp+1
			
//			printf("cMqttGroup =%s %d    %d\r\n",&buffer[1],buffer[0],sizeof(pDevInfobuf->cSlaveDeviceId));
			
					printf("%s:%d\r\n",__func__,__LINE__);
				return 0;
}

 
 
 
 
 /*
读设备基本信息
设备信息在24C08的0地址起始位开始存储
返回值：0成功，<0失败
*/
int ReadDevInfo(DevInfo *pDevInfo)  
{
	 int i = 0;
	 int j =0;
	 int addr = 0;
	 u8  buffer[256] = {0};
	 u8  cDeviceIdbuf[18];
	 int time = 0;
	 
	 int tmp = 0;
	 int count = 0;
 
	 DevInfo *pDevInfobuf = pDevInfo;
	 if(pDevInfobuf == NULL)
	 {
				return -1;
	 
	 }
	
//读取设备ID	
    addr = DevInfo24C08addr;
	  AT24C08_ReadByte(addr,1,&buffer[0]);
	  tmp = buffer[0];
		memset(cDeviceIdbuf,0,sizeof(cDeviceIdbuf));
	  AT24C08_ReadByte(addr+1,tmp,cDeviceIdbuf);
		cDeviceIdbuf[tmp] ='\0';
		strncpy(pDevInfobuf->cDeviceId,(char*)cDeviceIdbuf,18);//不限定大小会导致溢出的硬件错误
//		printf("读 DcDeviceId  = %s , %d\r\n",cDeviceIdbuf,tmp);

		
//读取设备数据上报时间
		addr += sizeof(pDevInfobuf->cDeviceId);
		for(i = 0; i<sizeof(pDevInfobuf->iReportInterval); i++)//	先读取时间的高八位，读取顺序是从高到低
		{
				AT24C08_ReadByte(addr+i,1,&buffer[i]);
			  time |= (buffer[i] << (24-8*i));
		}		
		pDevInfobuf->iReportInterval = time;
		
//读取设备是否为主设备
		addr += sizeof(pDevInfobuf->iReportInterval);
		AT24C08_ReadByte(addr,sizeof(pDevInfobuf->iIsMaster),&buffer[0]);
		pDevInfobuf->iIsMaster = (unsigned char)buffer[0];
//		printf("读 DiIsMaster  = %d \r\n",buffer[0]);
		
//读取从机的起始地址
		addr += sizeof(pDevInfobuf->iIsMaster);
		
//读取保留字节，第一次扩充使用
		if(pDevInfobuf->iIsMaster == HOSTDEVICE)
		{
//读取从机数量
					AT24C08_ReadByte(addr,sizeof(pDevInfobuf->cSlaveNum),&buffer[0]);
					tmp = buffer[0];
					pDevInfobuf->cSlaveNum = tmp;
			
					//从机数据起始地址
					addr += sizeof(pDevInfobuf->cSlaveNum);
					for(i = 0; i < tmp;i++)//从机个数tmp
					{
							FeedDog();
						    //读取ID字符长度
						  AT24C08_ReadByte(addr,1,&buffer[1]);
							count = buffer[1];
							AT24C08_ReadByte(addr+1,count,cDeviceIdbuf);
							memset(pDevInfobuf->cSlaveDeviceId[i],0,sizeof(pDevInfobuf->cSlaveDeviceId[i]));
							cDeviceIdbuf[count] = '\0';
							strncpy(pDevInfobuf->cSlaveDeviceId[i],(char*)cDeviceIdbuf,count);
							memset(cDeviceIdbuf,0,sizeof(cDeviceIdbuf));
							addr += sizeof(pDevInfobuf->cSlaveDeviceId[i]);
//							printf("读 cSlaveDeviceId =  %s\r\n",pDevInfobuf->cSlaveDeviceId[i]);	
							
					}	
		}
			
//读取mqttGroup
		
	  AT24C08_ReadByte(addr,1,&buffer[0]);
	  tmp = buffer[0];
		if(tmp <= sizeof(pDevInfobuf->cMqttGroup))
		{
			 AT24C08_ReadByte(addr+1,tmp,&cDeviceIdbuf[j]);
//			 printf("11111读cMqttGroupcDeviceIdbuf[%d] =  %c \r\n",j,cDeviceIdbuf[j]);
		}
		cDeviceIdbuf[tmp] = '\0';
		strcpy(pDevInfobuf->cMqttGroup,(char*)cDeviceIdbuf);

		return 0;
 
}




/*
写液位报警配置
返回值：0成功，<0失败
*/
int WriteLiquidAlarmInfo(LiquidAlarmInfo *pInfo)
{
			int i = 0;
			int tmp = 0;
			u8 buffer[256] = {0};
			int addr = 0;
	
			LiquidAlarmInfo *pInfobuf = pInfo;
	
			if(pInfobuf == NULL)
			{
					return -1;
			}
			 addr =LiquidAlarmInfo24C08addr; 
// 写量程数据
			for(i = 0; i<sizeof(pInfobuf->iRange); i++)
			{
				tmp = pInfobuf->iRange;
				buffer[i] = ((tmp & (0xFF000000 >> 8*i)) >> (24-8*i));				
			}
			AT24C08_WriteByte(addr,sizeof(pInfobuf->iRange),buffer);

//写报警上限数据
			for(i = 0; i<sizeof(pInfobuf->iUpThreshold); i++)
			{
				tmp = pInfobuf->iUpThreshold;
				buffer[i] = ((tmp & (0xFF000000 >> 8*i)) >> (24-8*i));
			}
			AT24C08_WriteByte(addr+sizeof(pInfobuf->iRange),sizeof(pInfobuf->iUpThreshold),buffer);

//写报警下限数据
			for(i = 0; i<sizeof(pInfobuf->iDownThreshold); i++)
			{
				tmp = pInfobuf->iDownThreshold;
				buffer[i] = ((tmp & (0xFF000000 >> 8*i)) >> (24-8*i));
			}
			AT24C08_WriteByte(addr+sizeof(pInfobuf->iRange)+sizeof(pInfobuf->iUpThreshold),sizeof(pInfobuf->iDownThreshold),buffer);
			
			return 0;
			
}
 
 /*
读液位报警配置
返回值：0成功，<0失败
*/
int ReadLiquidAlarmInfo(LiquidAlarmInfo *pInfo)
{
		int i = 0;
		int tmp = 0;
		u8 buffer[256] = {0};
		int addr = 0;
	
	
		LiquidAlarmInfo *pInfobuf = pInfo;
	
	
		addr = LiquidAlarmInfo24C08addr;
//读取量程数据
		for(i = 0; i<sizeof(pInfobuf->iRange); i++)//	先读取高8位，读取顺序是从高到低
		{
				AT24C08_ReadByte(addr+i,sizeof(pInfobuf->iRange),&buffer[i]);
			  tmp |= buffer[i] << (24-8*i);
			
		}		
		if((tmp & 0X80000000) == 0X80000000)
		{
			pInfobuf->iRange = -tmp;
		
		}
		pInfobuf->iRange = tmp;

//读取上限
		tmp = 0;
		for(i = 0; i<sizeof(pInfobuf->iUpThreshold); i++)//	先读取高8位，读取顺序是从高到低
		{
				AT24C08_ReadByte(addr+sizeof(pInfobuf->iRange)+i,sizeof(pInfobuf->iUpThreshold),&buffer[i]);
			  tmp |= buffer[i] << (24-8*i);
			
		}		
		if((tmp & 0X80000000) == 0X80000000)
		{
			pInfobuf->iUpThreshold = -tmp;
		
		}
		pInfobuf->iUpThreshold = tmp;

//读取下限
		tmp = 0;
		for(i = 0; i<sizeof(pInfobuf->iDownThreshold); i++)//	先读取高8位，读取顺序是从高到低
		{
				AT24C08_ReadByte(addr+sizeof(pInfobuf->iRange)+sizeof(pInfobuf->iUpThreshold)+i,sizeof(pInfobuf->iDownThreshold),&buffer[i]);
			  tmp |= buffer[i] << (24-8*i);	
		}		
		if((tmp & 0X80000000) == 0X80000000)
		{
			pInfobuf->iDownThreshold = -tmp;
		
		}
		pInfobuf->iDownThreshold = tmp;

		return 0;
}

 

/*
写LORA信道信息
返回值：0成功，<0失败
更新通道信息到EEPROM，并且对Lora模块设置新通道参数
*/
int WriteLORAChn(LoraCfg *pLoraCfg)
{
			LoraCfg *pLoraCfgbuf = pLoraCfg;
      u8 i = 2;
			int iChn = 0;  
	    int tmp = 0;
			char buf[20] = {0};
			char setcmdbuff[20] = {0};
			char responsebuff[20] = {0};
			u8 buffer[256] = {0};
			int addr = 0;

			
			if(pLoraCfgbuf == NULL)
			{
				  return -1;
			}
			if(pLoraCfg->iChn > 40 || pLoraCfgbuf->iChn < 1)
			{
//					printf("输入非法的信道号\r\n");
					return -1;
			}
	
			iChn = pLoraCfgbuf->iChn;
			
			while(i)
			{
				SendCmdToLora("AT");//查询模块是否进入了AT模式
				if(strstr((char*)g_uart2_buff,"OK"))
				{
					break;		
				}
				i--;
			}
			if(i == 0 && (strstr((char*)g_uart2_buff,"OK") == NULL))
			{
//				printf("未进入AT模式:%i %s  \r\n",i,(char*)g_uart2_buff);
				return -1;
			}

			sprintf(setcmdbuff, "AT+C0%i",iChn);	
			strcpy(responsebuff,SendCmdToLora(setcmdbuff));	
			
			sprintf(buf,"OK+C:%i",iChn);

			
			if(strncmp(buf,responsebuff,strlen(buf)) == 0)
			{
//				printf("设置Lora信号通道正常 = %s",responsebuff);
				GPIO_SetBits(GPIOC,GPIO_Pin_2);//退出AT模式，保存设置参数
				
				//更新信道值到EEPROM。
				addr = LoraCfg24C08addr;
				for(i = 0; i<sizeof(pLoraCfgbuf->iChn); i++)
				{
					tmp = pLoraCfgbuf->iChn;
					buffer[i] = ((tmp & (0xFF000000 >> 8*i)) >> (24-8*i));	
				}
				AT24C08_WriteByte(addr,sizeof(pLoraCfgbuf->iChn),buffer);
			
			}
			return 0;
			
}



/*
读LORA信道信息
信道范围1-40
返回值：0成功，<0失败
*/
int ReadLORAChn(LoraCfg *pLoraCfg)
{
	
		LoraCfg *pLoraCfgbuf = pLoraCfg;
		uint16_t i = 2;
		char setcmdbuff[20] = {0};
		char responsebuff[20] = {0};
		int iChn = 0;
		int addr = 0;
		int tmp =0;
		u8 buffer[256] = {0};
		
		
		if(pLoraCfgbuf == NULL)
		{
				return -1;
		}

		while(i)
			{
				SendCmdToLora("AT");//查询模块是否进入了AT模式
				if(strstr((char*)g_uart2_buff,"OK"))
				{
					break;		
				}
				i--;
			}
			if(i == 0 && (strstr((char*)g_uart2_buff,"OK") == NULL))
			{
//				printf("Recv,未进入AT模式:%i %s  \r\n",i,(char*)g_uart2_buff);
				return -1;
			}
			
			sprintf(setcmdbuff, "AT+C?");	
			strcpy(responsebuff,SendCmdToLora(setcmdbuff));	
			
			if(strstr(responsebuff,"OK+C:"))
			{
				iChn = atoi(&responsebuff[strlen("OK+C:")]);
				if(iChn > 40 || iChn < 0)
				{
//					printf("读取信道不正确\n");
					return -1;	
				}
				//从EEPROM读取信道值，如果Lora返回值和存储值不一致返回错误码-2.
				addr = LoraCfg24C08addr;

				for(i = 0; i<sizeof(pLoraCfgbuf->iChn); i++)//	先读取高8位，读取顺序是从高到低
				{
						AT24C08_ReadByte(addr+i,sizeof(pLoraCfgbuf->iChn),&buffer[i]);
						tmp |= buffer[i] << (24-8*i);	
				}	

				if(iChn == tmp)
				{
					pLoraCfgbuf->iChn = tmp;		
				}
				else{
				
					return -2;//24C08读取得到信道和HC-5实际返回信道不一致，返回-2
				}
				
			
			}
					
			GPIO_SetBits(GPIOC,GPIO_Pin_2);//退出AT模式
	
			return 0;

}















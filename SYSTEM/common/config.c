#include "delay.h"
#include "sys.h"
#include "string.h"
#include "stdio.h"
#include "stdarg.h"

#include "uart.h"
#include "24c08.h"
#include "config.h"

#include <stdlib.h>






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
					return -1;
			}
			
			 addr =MQTTCfg24C08addr; 
			strlen(pMqttCfgbuf->ServerAddr);

//存储服务器地址
		if(strlen(pMqttCfgbuf->ServerAddr) > ADDR_LEN-1)
		{
			
			return -1;
		}
		buffer[0] = strlen(pMqttCfgbuf->ServerAddr);//记录存入字符串的长度
		for(i = 0;i < strlen(pMqttCfgbuf->ServerAddr);i++)
		{			
				buffer[i+1] = pMqttCfgbuf->ServerAddr[i];		
		}
		AT24C08_WriteByte(addr, strlen(pMqttCfgbuf->ServerAddr)+1,buffer);		

//存储服务器端口号
			memset(buffer,0,sizeof(buffer));
			if(pMqttCfgbuf->iPort < 0)
			{
					return -1;
			}
			for(i = 0; i<sizeof(pMqttCfgbuf->iPort); i++)
			{ 
				tmp = pMqttCfgbuf->iPort;
				buffer[i] = ((tmp & (0xFF000000 >> 8*i)) >> (24-8*i));
//				printf("tmp = %d,buffer[%d] = %d \r\n",tmp,i,buffer[i]);
			}
			AT24C08_WriteByte(addr+sizeof(pMqttCfgbuf->ServerAddr),sizeof(pMqttCfgbuf->iPort),buffer);

//存储用户名
			memset(buffer,0,sizeof(buffer));
			if(strlen(pMqttCfgbuf->UserName) > SEC_INFO_LEN-1)
			{
					return -1;
			}
			buffer[0] = strlen(pMqttCfgbuf->UserName);//记录存入用户名的长度
			for(i = 0;i < strlen(pMqttCfgbuf->UserName);i++)
			{
					buffer[i+1] = pMqttCfgbuf->UserName[i];
			}
		AT24C08_WriteByte(addr+sizeof(pMqttCfgbuf->ServerAddr)+sizeof(pMqttCfgbuf->iPort), strlen(pMqttCfgbuf->UserName)+1,buffer);		


//存储密码
		memset(buffer,0,sizeof(buffer));
		if(strlen(pMqttCfgbuf->PassWord) > SEC_INFO_LEN-1)
		{
					return -1;
		}
		buffer[0] = strlen(pMqttCfgbuf->PassWord);//记录存入用户名的长度
		for(i = 0;i < strlen(pMqttCfgbuf->PassWord);i++)
		{
				buffer[i+1] = pMqttCfgbuf->PassWord[i];				
		}	
		AT24C08_WriteByte(addr+sizeof(pMqttCfgbuf->ServerAddr)+sizeof(pMqttCfgbuf->iPort)+sizeof(pMqttCfgbuf->UserName), strlen(pMqttCfgbuf->PassWord)+1,buffer);		

	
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
		int j = 0;
	  int addr = 0;
	  int tmp =0;
		u8 Serverbuf[ADDR_LEN] = {0};
	  u8 buffer[256] = {0};
	
	
		MQTTCfg* pMqttCfgbuf = pMqttCfg;
	
		addr =MQTTCfg24C08addr; 
		
//读取服务器地址
	    AT24C08_ReadByte(addr,sizeof(pMqttCfgbuf->ServerAddr),&buffer[0]);
			tmp = buffer[0];	
			if(tmp <= sizeof(pMqttCfgbuf->ServerAddr))
			{
				for(j = 0; j< tmp;j++)
				{
					AT24C08_ReadByte(addr+1+j,sizeof(pMqttCfgbuf->ServerAddr),&Serverbuf[j]);		
				}
			   Serverbuf[j] = '\0';
			}
			memset(pMqttCfgbuf->ServerAddr,0,sizeof(pMqttCfgbuf->ServerAddr));
			strcpy(pMqttCfgbuf->ServerAddr,(char*)Serverbuf);

//			printf("读取服务器地址：IP = %s\r\n",pMqttCfgbuf->ServerAddr);	
		
//读取服务器端口号
			tmp = 0;
			for(i = 0; i<sizeof(pMqttCfgbuf->iPort); i++)//	先读取高四位，读取顺序是从高到低
			{
					AT24C08_ReadByte(addr+sizeof(pMqttCfgbuf->ServerAddr)+i,sizeof(pMqttCfgbuf->iPort),&buffer[i]);	
					tmp |= buffer[i] << (24-8*i);		
			}		
			pMqttCfgbuf->iPort = tmp;
//			printf("读取服务器端口号= %d \r\n",tmp); 	
//读取用户名
			AT24C08_ReadByte(addr+sizeof(pMqttCfgbuf->ServerAddr)+sizeof(pMqttCfgbuf->iPort),sizeof(pMqttCfgbuf->UserName),&buffer[0]);
			tmp = buffer[0];
			if(tmp <= sizeof(pMqttCfgbuf->UserName))
			{
					for(j =0; j<tmp; j++)
					{
						AT24C08_ReadByte(addr+sizeof(pMqttCfgbuf->ServerAddr)+sizeof(pMqttCfgbuf->iPort)+1+j,sizeof(pMqttCfgbuf->UserName),&Serverbuf[j]);
					}
					 Serverbuf[j] = '\0';
			
			}
			memset(pMqttCfgbuf->UserName,0,sizeof(pMqttCfgbuf->UserName));
			strcpy(pMqttCfgbuf->UserName,(char*)Serverbuf);
//			printf("读取用户名 = %s  \r\n",pMqttCfgbuf->UserName);	


//读取密码		
			AT24C08_ReadByte(addr+sizeof(pMqttCfgbuf->ServerAddr)+sizeof(pMqttCfgbuf->iPort)+sizeof(pMqttCfgbuf->UserName),sizeof(pMqttCfgbuf->PassWord),&buffer[0]);
			tmp = buffer[0];
			if(tmp <= sizeof(pMqttCfgbuf->PassWord))
			{
					for(j = 0; j < tmp; j++)
					{
						AT24C08_ReadByte(addr+sizeof(pMqttCfgbuf->ServerAddr)+sizeof(pMqttCfgbuf->iPort)+sizeof(pMqttCfgbuf->UserName)+1+j,sizeof(pMqttCfgbuf->PassWord),&Serverbuf[j]);
					
					}
					Serverbuf[j] = '\0';
			}
			memset(pMqttCfgbuf->PassWord,0,sizeof(pMqttCfgbuf->PassWord));
			strcpy(pMqttCfgbuf->PassWord,(char*)Serverbuf);
//			printf("读取密码 = %s\r\n",pMqttCfgbuf->PassWord);			
		
		
			return 0;
}






 /*
写设备基本信息,设备信息在24C08的0地址起始位开始存储。
返回值：0成功，<0失败
 24C08 一共可以写入1024字节，每页16字节，共有64页
*/
int WriteDevInfo(DevInfo *pDevInfo)
{
	
		DevInfo *pDevInfobuf = pDevInfo;
	
		int addr = 0;
	  int tmp = 0;
		u8 buffer[256] = {0};
		u8 cDeviceIdbuf[16] = {0};
		int len =0;
		int i = 0;
		int mp;

		
		if(pDevInfo == NULL)
		{
			return -1;
		}
		addr = DevInfo24C08addr;
//存储设备ID	
		if(strlen(pDevInfobuf->cDeviceId) > 16)//目前预留给设备ID16字节，如果扩充则更改
		{
				return -1;
		
		}
		buffer[0] = strlen(pDevInfobuf->cDeviceId);
		for(i = 0;i < strlen(pDevInfobuf->cDeviceId);i++)
		{
				buffer[i+1] = pDevInfobuf->cDeviceId[i];	
		}
					
				AT24C08_WriteByte(addr, strlen((char*)pDevInfobuf->cDeviceId)+1,buffer);
					
//存储数据上报时间
			if(pDevInfobuf->iReportInterval < 0)
			{
				return -1;
			}
			for(i = 0; i<sizeof(pDevInfobuf->iReportInterval); i++)
			{
				tmp = pDevInfobuf->iReportInterval;
				buffer[i] = ((tmp & (0xFF000000 >> 8*i)) >> (24-8*i));
			}
			AT24C08_WriteByte(addr+sizeof(pDevInfobuf->cDeviceId),sizeof(pDevInfobuf->iReportInterval),buffer);
		
		
		  
//存储主设备
			
			AT24C08_WriteByte(addr+sizeof(pDevInfobuf->cDeviceId)+sizeof(pDevInfobuf->iReportInterval),sizeof(pDevInfobuf->iIsMaster),&pDevInfobuf->iIsMaster);

	
//写入保留字节,此处按照256字节写入，后续以实际扩展需求修改写入数据///////////////
			
//			for(i = 0; i < strlen((char*)pDevInfobuf->Reserved); i++)
//			{
//				buffer[i] = pDevInfobuf->Reserved[i];
//				printf("保留= %c i =%i len = %i\r\n",buffer[i],i,sizeof(pDevInfobuf->Reserved));		
//			}
//		
//		  AT24C08_WriteByte(addr+sizeof(pDevInfobuf->cDeviceId)+sizeof(pDevInfobuf->iReportInterval)+sizeof(pDevInfobuf->iIsMaster),strlen((char*)pDevInfobuf->Reserved),pDevInfobuf->Reserved);
//////////////////写入保留字节结束/////////////////////////////////////////////				
					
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
	 u8  cDeviceIdbuf[16] = {0};
	 int time = 0;
	 
	 int tmp = 0;
 
	 DevInfo *pDevInfobuf = pDevInfo;
	 if(pDevInfobuf == NULL)
	 {
				return -1;
	 
	 }
	 addr = DevInfo24C08addr;
//读取设备ID	
	  AT24C08_ReadByte(addr+i,sizeof(pDevInfobuf->cDeviceId),&buffer[0]);
	  tmp = buffer[0];
		if(tmp <= sizeof(pDevInfobuf->cDeviceId))
		{
			for(j = 0; j< tmp;j++)
			{
			 AT24C08_ReadByte(addr+j+1,sizeof(pDevInfobuf->cDeviceId),&cDeviceIdbuf[j]);
			
			}
			cDeviceIdbuf[j] = '\0';
		}

		strcpy(pDevInfobuf->cDeviceId,(char*)cDeviceIdbuf);

		
//读取设备数据上报时间
		for(i = 0; i<sizeof(pDevInfobuf->iReportInterval); i++)//	先读取时间的高八位，读取顺序是从高到低
		{
				AT24C08_ReadByte(addr+sizeof(pDevInfobuf->cDeviceId)+i,sizeof(pDevInfobuf->iReportInterval),&buffer[i]);
			  time |= buffer[i] << (24-8*i);
			
		}		
		pDevInfobuf->iReportInterval = time;
		
//读取设备是否为住设备
		
		AT24C08_ReadByte(addr+sizeof(pDevInfobuf->cDeviceId)+sizeof(pDevInfobuf->iReportInterval),sizeof(pDevInfobuf->iIsMaster),&buffer[0]);
		pDevInfobuf->iIsMaster = (unsigned char)buffer[0];
//读取保留字节，后续扩充使用
//			 for(i = 0; i < sizeof(pDevInfobuf->Reserved); i++)
//			 {
//				 AT24C08_ReadByte(addr+sizeof(pDevInfobuf->cDeviceId)+sizeof(pDevInfobuf->iReportInterval)+sizeof(pDevInfobuf->iIsMaster)+i,sizeof(pDevInfobuf->Reserved),&buffer[i]);	
//			 }		
//				strcpy((char*)pDevInfobuf->Reserved,(char*)buffer);
//			 printf("读取保留1111 = %s i =%i\r\n",pDevInfobuf->Reserved,i);
//读取保留字节结束			 
			 	 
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
//				printf("读取量程11111 = %i\r\n",buffer[i]);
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

 
















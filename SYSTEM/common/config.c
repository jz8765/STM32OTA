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
//		printf("len = %d  写服务器地址数据 =  %s\r\n",buffer[0],&buffer[1]);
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




























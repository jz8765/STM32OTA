#ifndef __MYIIC_H_
#define __MYIIC_H_
//#include "mysystem.h"  

//*********************************************************************************
//IIC驱动
//淘宝店铺:https://shop296378919.taobao.com/
//修改日期:2018/6/25
//版本：V1.0
//版权所有，盗版必究。
//All rights reserved
//*********************************************************************************


//IO操作函数	 
#define IIC_SCL    PBout(5) //SCL
#define IIC_SDA    PBout(6) //SDA	 
#define READ_SDA   PBin(6)  //输入SDA 



//IIC所有操作函数
void sht30_IIC_Init(void);                //初始化IIC的IO口				 
void IIC_Start(void);				//发送IIC开始信号
void IIC_Stop(void);	  			//发送IIC停止信号
void IIC_Send_Byte(unsigned char txd);			//IIC发送一个字节
unsigned char IIC_Read_Byte(unsigned char ack);//IIC读取一个字节
unsigned char IIC_Wait_Ack(void); 				//IIC等待ACK信号
void IIC_Ack(void);					//IIC发送ACK信号
void IIC_NAck(void);				//IIC不发送ACK信号

void IIC_Write_One_Byte(unsigned char daddr,unsigned char addr,unsigned char data);
unsigned char IIC_Read_One_Byte(unsigned char daddr,unsigned char addr);	  
#endif

/*******************************************************************************
 * Copyright (c) 2014 IBM Corp.
 *
 * All rights reserved. This program and the accompanying materials
 * are made available under the terms of the Eclipse Public License v1.0
 * and Eclipse Distribution License v1.0 which accompany this distribution.
 *
 * The Eclipse Public License is available at
 *    http://www.eclipse.org/legal/epl-v10.html
 * and the Eclipse Distribution License is available at
 *   http://www.eclipse.org/org/documents/edl-v10.php.
 *
 * Contributors:
 *    Ian Craggs - initial API and implementation and/or initial documentation
 *    Sergio R. Caprile - "commonalization" from prior samples and/or documentation extension
 *******************************************************************************/

#include "transport.h"
#include "type.h"
#include "sys.h"
#include <stdio.h>
#include "uart.h"
#include <string.h>
#include "MQTTConnect.h"
#include "delay.h"
//extern int MQTT_GETData(unsigned char* buf, int len);
//extern int MQTT_Send(unsigned char* buf, int len);
//extern void print(unsigned char* buf, unsigned int len);
extern uint8_t Uart3IntRxbuf[UART3_BUFF_LEN];
extern uint16_t Uart3RxIndex;
extern uint16_t Uart3ParseBegin;
extern int MQTTSerialize_disconnect(unsigned char* buf, int buflen);
int getDataLen()
{
	if(Uart3RxIndex >= Uart3ParseBegin){
		return Uart3RxIndex - Uart3ParseBegin;
	}
	else{
		return UART3_BUFF_LEN + Uart3RxIndex - Uart3ParseBegin + 1;
	}
	return 0;
}

int MQTT_Disconnect(void)
{	
	tk_uint8 buff[8];
	int ret;
	ret = MQTTSerialize_disconnect(buff,8);
	ret = transport_sendPacketBuffer(buff, ret);
	return ret;
}

int MQTT_Ping(void)
{
	tk_uint8 buff[8];
	int ret;
	ret = MQTTSerialize_pingreq(buff,8);
	ret = transport_sendPacketBuffer(buff, ret);
	return ret;
}

int MQTT_GETData(unsigned char* dst, int len)
{
	//int i;
	vTaskDelay(300);//去掉这处延时，会导致接收节奏混乱
	int datalen = getDataLen();
	//printf("USART3 PARSE BEGIN:%d\r\n",Uart3ParseBegin);
	if (datalen >= len){
		if(Uart3ParseBegin+len < UART3_BUFF_LEN){
			memcpy(dst, (void*)(Uart3IntRxbuf+Uart3ParseBegin), len);
			Uart3ParseBegin += len;
			
		}
		else{
			memcpy(dst, (void*)(Uart3IntRxbuf+Uart3ParseBegin), UART3_BUFF_LEN-Uart3ParseBegin);
			memcpy(dst+UART3_BUFF_LEN-Uart3ParseBegin, (void*)Uart3IntRxbuf, (Uart3ParseBegin+len)%UART3_BUFF_LEN);
			Uart3ParseBegin = (Uart3ParseBegin+len)%UART3_BUFF_LEN;
			
		}
		if((dst[0] == 0x0D) &&(dst[1] == 0x0A)){
			char tmp[12] = "NO CARRIER";
			if(!memcmp(dst+2,tmp,10)){
				printf("EC20 Error:NO CARRIER!! Reconnect the TCP Connection..\r\n");
				//WriteLog("TCP Closed:NO CARRIER");
				MQTT_Disconnect();
				while(1);//出现NO CARRIER 重启
				//CC_EC20_4G.MQTT_ConnectState = 0;
				
				return -2;
			}
		}
		return len;
	}
	return 0;
}


void MQTT_Send(unsigned char* buff, int len){
	usart3_send(buff,len);
}

int transport_sendPacketBuffer(/*int sock, */unsigned char* buf, int buflen)
{
	int rc = 0;
	MQTT_Send(buf, buflen);
	printf("transport_send %d bytes.\r\n",buflen);
	return rc;
}


int transport_getdata(unsigned char* buf, int count)
{
//	int i=0;
	int rc = MQTT_GETData(buf,count);//recv(mysock, buf, count, 0);	//todo:实现接收
	//printf("received %d bytes count %d", rc, (int)count);
	/*for(i=0; i<rc; i++){
		if(i%10==0)
			printf("\r\n");
		printf("%02X ",buf[i]);
	}*/
	return rc;
}

int transport_getdatanb(void *sck, unsigned char* buf, int count)
{
	int sock = *((int *)sck); 	/* sck: pointer to whatever the system may use to identify the transport */
	/* this call will return after the timeout set on initialization if no bytes;
	   in your system you will use whatever you use to get whichever outstanding
	   bytes your socket equivalent has ready to be extracted right now, if any,
	   or return immediately */
	int rc = count;//recv(sock, buf, count, 0);		//todo:实现接收
	if (rc == -1) {
		/* check error conditions from your system here, and return -1 */
		return 0;
	}
	return rc;
}

/**
return >=0 for a socket descriptor, <0 for an error code
@todo Basically moved from the sample without changes, should accomodate same usage for 'sock' for clarity,
removing indirections
*/
int transport_open(char* addr, int port)
{
	//TODO:实现该函数
		 //return EC20_Conn1(addr, port);
			
	
	return -1;
}

int transport_close(int sock)
{
	int rc = 0;
	//todo: 关闭网络连接
	return rc;
}


#define BUFSIZE     300
int MQTT_Connect(char* clientId, unsigned short keepAliveInterval, unsigned char cleansession, char* username, char* password, char willflag, char* willTopic, char* willMsg)
{
	//连接MQTT
	int iWaitCnt = 0;
	tk_uint8 buff[BUFSIZE];//300B
	tk_uint8 err;
	MQTTPacket_connectData data = MQTTPacket_connectData_initializer;//连接参数
	MQTTString topicString = MQTTString_initializer;
	int req_qos = 0;
	int ret;
					
	data.clientID.cstring = clientId;//唯一的客户ID
	data.keepAliveInterval = keepAliveInterval;//保存存活时间
	data.cleansession = cleansession;//重新连接之后是否保留以前信息 0不清除 1清除
	data.username.cstring = username;//MQTT服务器用户名密码
	data.password.cstring = password;
	printf("%s:%d\r\n",__func__,__LINE__);
	//will
	if (willflag){
		data.willFlag = willflag;
		data.will.message.cstring = willMsg;
		data.will.qos = 1;
		data.will.retained = 1;
		data.will.topicName.cstring = willTopic;
	}
	ret = MQTTSerialize_connect(buff, BUFSIZE, &data);
	//
	ret = transport_sendPacketBuffer(buff, ret);
	while(Uart3RxIndex <4){				//连接的返回信息固定为4个字节
		//printf("RxLen:%d\r\n",Uart3RxIndex);
		vTaskDelay(100);
		if (iWaitCnt++ > 30)//3秒超时以后，退出。
		{
			break;
		}
	}
	printf("%s:%d\r\n",__func__,__LINE__);
	
	if (MQTTPacket_read(buff, BUFSIZE, transport_getdata) == CONNACK){
		unsigned char sessionPresent, connack_rc;
		if (MQTTDeserialize_connack(&sessionPresent, &connack_rc, buff, BUFSIZE) != 1 || connack_rc != 0)
		{
			printf("Unable to connect.\r\n");
		}
		else
		{
			printf("MQTT Connect success.\r\n");
		}
		return connack_rc;
	}
	return -1;
}

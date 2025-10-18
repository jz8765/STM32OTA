#include "OTA.h"
#include "uart.h"
#include "delay.h"
#include "stdio.h"
#include "md5.h" // 添加MD5头文件

typedef void (*iapfun) (void);  
iapfun jump2app;
void iap_load_app(uint32_t app_addr)
{
		// 检查栈顶地址是否合法.
	if(((*(vu32*)app_addr)&0x2FFE0000)==0x20000000)	
	{
		jump2app = (iapfun)*(vu32*)(app_addr + 4);
		//MSR_MSP(*(vu32*)app_addr);
		__set_MSP(*(__IO uint32_t *)app_addr);
		//__disable_irq();
		SCB->VTOR=FLASH_BASE | app_addr;
		//Serial_SendString("addr=%xapp_addr\n");
		jump2app();
	}
}


// 判断备份区是否有程序（简单校验，可根据实际需求完善）
int backup_has_app() {
    volatile uint32_t *backup_addr = (volatile uint32_t *)BACKUP_FLAG_ADDR;
    // 检查备份区前4字节是否为有效指令（如不为0xFFFFFFFF）
    if (*backup_addr != 0xFFFFFFFF) return 1;
    return 0;
}

// 擦除备份区（按实际备份区大小擦除）
int erase_backup() {
	Erase_page(BACKUP_FLAG_ADDR,50);return 0;
    // 以0x08050000为起始，擦除24页，每页2K
    for (int i = 0; i < 24; i++) {
        if (FLASH_ErasePage(BACKUP_FLAG_ADDR + i * 0x800) != FLASH_COMPLETE)
            return -1;
    }
    return 0;
}

// 拷贝运行区到备份区
int copy_run_to_backup() {
    uint32_t *src = (uint32_t *)RUN_FLAG_ADDR;
    uint32_t *dst = (uint32_t *)BACKUP_FLAG_ADDR;
    for (int i = 0; i < (0x30000 / 4); i++) { // 运行区192K /8为了躲避失败地址
        	FLASH_Unlock();							//解锁
					if (FLASH_ProgramWord((uint32_t)&dst[i], src[i]) != FLASH_COMPLETE)
					{printf("error addr=%d\n",i);return -1;}//0x01E800时失败？
					FLASH_Lock();							//加锁
    }
    return 0;
}

// 擦除运行区（按实际运行区大小擦除）
int erase_run() {
	Erase_page(RUN_FLAG_ADDR,50);return 0;
    for (int i = 0; i < 24; i++) { // 192K/8K=24页
        if (FLASH_ErasePage(RUN_FLAG_ADDR + i * 0x800) != FLASH_COMPLETE)
            return -1;
    }
    return 0;
}

// 拷贝备份区到运行区
int copy_backup_to_run() {
    uint32_t *src = (uint32_t *)BACKUP_FLAG_ADDR;
    uint32_t *dst = (uint32_t *)RUN_FLAG_ADDR;
    for (int i = 0; i < (0x30000 / 4); i++) {  // 192K备份区拷贝到运行区
       	FLASH_Unlock();							//解锁
        if (FLASH_ProgramWord((uint32_t)&dst[i], src[i]) != FLASH_COMPLETE)
            return -1;
				FLASH_Lock();							//加锁
    }
    return 0;
}

// 跳转到用户程序
void load_user_app() {
    void (*app_entry)(void);
    app_entry = (void (*)(void))(*((uint32_t *)(RUN_FLAG_ADDR + 4)));
    __set_MSP(*(volatile uint32_t *)RUN_FLAG_ADDR);
    app_entry();
}

// 主流程入口
void boot_main() {
    uint8_t update_flag = AT24C08_ReadOneByte(FLASH_UPDATE_FLAG_ADDR);
    uint8_t update_status = AT24C08_ReadOneByte(FLASH_UPDATE_STATUS_ADDR);

	printf("FLAG:%d status:%X resCNT:%d at %x\n",AT24C08_ReadOneByte(0X03D0),AT24C08_ReadOneByte(0x03D2),AT24C08_ReadOneByte(0X03E0),SCB->VTOR);
	// 是否有更新标志 0x01=WANT_UPADTE 有则清除 0x00 无则去检查更新状态
	if(update_flag != 0x00) {
		// 清除更新标志
		AT24C08_WriteOneByte(FLASH_UPDATE_FLAG_ADDR, 0x00);
		// 擦除备份区
		if(erase_backup() != 0) {
			AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, 0x03); // 更新时擦除备份区失败
			NVIC_SystemReset();//失败需要重启再次尝试
		}
		// 拷贝运行区到备份区
		if(copy_run_to_backup() != 0) {
			AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, 0x04); // 更新时拷贝失败
			NVIC_SystemReset();//失败需要重启再次尝试
		}
	//printf("update_flag:%x\r\n", update_flag);
		// 擦除运行区
		if(erase_run() != 0) {
			AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, UPDATE_ERASE);	// 更新时擦除运行区失败
			NVIC_SystemReset();//失败需要重启再次尝试
		}
		// 执行更新
		AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, UPDATE_OK);
		return;
	}

	// 更新状态为0xE*或0xFE
	if(update_status == UPDATE_FE || (update_status & 0xE0) == 0xE0) {
		// 判断备份区是否有程序有则表明更新中出错了，程序需要回滚
		if(backup_has_app()) {
			// 擦除运行区，开始回滚操作
			if(erase_run() != 0) {
				AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, UPDATE_ERASE);
				NVIC_SystemReset();//失败需要重启再次尝试
			}
			// 拷贝备份区到运行区
			if(copy_backup_to_run() != 0) {
				AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, UPDATE_COPY);
				NVIC_SystemReset();//失败需要重启再次尝试
			}
			//回滚成功准备重新进入用户程序
			//return;
			printf("Rool Back ok\n");
		} else {
			// 备份区无程序，设置更新标志0，退出函数后重新更新
			AT24C08_WriteOneByte(FLASH_UPDATE_FLAG_ADDR, 0x00);
			printf("NO backup\n");
			return;
		}
	}
	else if(update_status == UPDATE_OK) {
		// 更新成功，升级标志1，准备运行新程序，设置FE的目的在于防止用户程序不能
		AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR, UPDATE_FE);
		//AT24C08_WriteOneByte(FLASH_UPDATE_FLAG_ADDR, 0x01);
		//return;
		} 
			//没有更新需求，正常进入用户程序
		//AT24C08_WriteOneByte(FLASH_UPDATE_FLAG_ADDR, 0x01);
		//return;
			

	// 主循环加载用户程序
	//	load_user_app();
		if(((*(vu32*)(FLASH_APP2_ADDR+4))&0xFF000000)==0x08000000)
		{//判断地址是否合法
				printf("Enter App2!\n");
				iap_load_app(FLASH_APP2_ADDR);
		}
		else  printf("FLASH2 address is error!\n");
}

extern uint16_t Uart3RxLen;
extern uint16_t Uart3RxOKFlag;
extern uint16_t Uart3IntRxLen;
extern uint8_t Uart3Rxbuf[UART3_BUFF_LEN];
extern uint8_t Uart3IntRxbuf[UART3_BUFF_LEN];
u8 ResetCnt()
{
	u8 gFlagMaster =AT24C08_ReadOneByte(RESET_CNT_ADDR);//读取连续复位次数+1后存储
	gFlagMaster++;
	AT24C08_WriteOneByte(RESET_CNT_ADDR,gFlagMaster);
	gFlagMaster--;
	return gFlagMaster;
}
void read_uid(uint32_t *uid) {
    // UID基地址
    uint32_t *uid_address = (uint32_t *)0x1FFFF7E8;
    
    // 读取96位UID（3个32位字）
    uid[0] = uid_address[0];  // 低32位
    uid[1] = uid_address[1];  // 中间32位
    uid[2] = uid_address[2];  // 高32位
}

uint32_t OTA_Erase()
{
	int i=0;
	uint32_t AppSelect=FLASH_APP2_ADDR;  //升级地址			
	for(i=0;i<50;i++){  //目前机器码在71k，这里擦除38=76k
		printf(" erase address=0x0%x,d2=%d\n",AppSelect,i);	
		Erase_page(AppSelect,1);
		AppSelect=AppSelect+0x800;
		FeedDog();			}
}

uint32_t EraseOTA()
{
	int i=0;
	uint32_t AppSelect=START_ADDRESS;  //升级地址			
	for(i=0;i<50;i++){  //目前机器码在71k，这里擦除38=76k
		printf(" erase address=0x0%x,d2=%d\n",AppSelect,i);	
		Erase_page(AppSelect,1);
		AppSelect=AppSelect+0x800;
		FeedDog();			}
}

int Flash_Write_App2(int index)
{
		int Pack_Index=0;
		int Pack_Length=0;
		int result=1024;
		int offset=33;//find_first((char *)Uart3Rxbuf,"eq\",\"")+5;
				//printf("len=%d idx=%d \n",Uart3Rxbuf[18],Uart3Rxbuf[19]);
if(Uart3Rxbuf[20]==44) offset=34; //','=44 or 2c	100000+
if(Uart3Rxbuf[18]==44) offset=32; //','=44 or 2c 	1000+
if(Uart3Rxbuf[17]==44) offset=31; //','=44 or 2c	100+
if(Uart3Rxbuf[16]==44) offset=30; //','=44 or 2c	10+

			Pack_Index =Uart3Rxbuf[0+offset] | 
							Uart3Rxbuf[1+offset] << 8 | 
							Uart3Rxbuf[2+offset] << 16 | 
							Uart3Rxbuf[3+offset] << 24;		
		Pack_Length=Uart3Rxbuf[4+offset] | 
							Uart3Rxbuf[5+offset] << 8 | 
							Uart3Rxbuf[6+offset] << 16 | 
							Uart3Rxbuf[7+offset] << 24;		
	result =Uart3Rxbuf[8+offset] | 
							Uart3Rxbuf[9+offset] << 8 | 
							Uart3Rxbuf[10+offset] << 16 | 
							Uart3Rxbuf[11+offset] << 24;		
		int i=0;
printf("--------------------len=%d idx=%d result=%d\n",Pack_Length,Pack_Index,result);
	if(result>1024) return -1;
	//uint32_t Addr=0X0803E800;
	if(Pack_Index==0 && result==1024) 
	{
		//OTA_Erase();
	}
	uint32_t App=FLASH_APP2_ADDR;
/* 	int page=*((__IO uint8_t*)(Addr));//使用指针访问指定地址下的数据
	if(page==1) App=FLASH_APP2_ADDR;
	else App=0X08005000;
 */
	printf("write=%x idx=%d \n",App+i+Pack_Index*1024,Pack_Index);
/*对Flash写入数据的时候，不能采用字节单位的写入方式，至少要以双字节的方式，才能保证不会写入错误。*/
	for(i=0;i<result/2;i++)
	{
		MyFLASH_ProgramHalfWord(App+i*2+Pack_Index*1024,Uart3Rxbuf[i*2+12+offset]|Uart3Rxbuf[i*2+13+offset]<<8);
	}
	if(Pack_Index==Pack_Length-1 && index==Pack_Index) 
	{
		printf("reboot by MQTT addr=%x,result=%d \n",App,result);
		OTA_Reboot();
	}
	return Pack_Index;
}
int Flash_Write_OTA(int index)
{
		int Pack_Index=0;
		int Pack_Length=0;
		int result=1024;
		int offset=33;//find_first((char *)Uart3Rxbuf,"eq\",\"")+5;
				//printf("len=%d idx=%d \n",Uart3Rxbuf[18],Uart3Rxbuf[19]);
if(Uart3Rxbuf[20]==44) offset=34; //','=44 or 2c	100000+
if(Uart3Rxbuf[18]==44) offset=32; //','=44 or 2c 	1000+
if(Uart3Rxbuf[17]==44) offset=31; //','=44 or 2c	100+
if(Uart3Rxbuf[16]==44) offset=30; //','=44 or 2c	10+

			Pack_Index =Uart3Rxbuf[0+offset] | 
							Uart3Rxbuf[1+offset] << 8 | 
							Uart3Rxbuf[2+offset] << 16 | 
							Uart3Rxbuf[3+offset] << 24;		
		Pack_Length=Uart3Rxbuf[4+offset] | 
							Uart3Rxbuf[5+offset] << 8 | 
							Uart3Rxbuf[6+offset] << 16 | 
							Uart3Rxbuf[7+offset] << 24;		
	result =Uart3Rxbuf[8+offset] | 
							Uart3Rxbuf[9+offset] << 8 | 
							Uart3Rxbuf[10+offset] << 16 | 
							Uart3Rxbuf[11+offset] << 24;		
		int i=0;
printf("--------------------len=%d idx=%d result=%d\n",Pack_Length,Pack_Index,result);
	if(result>1024) return -1;
	//uint32_t Addr=0X0803E800;
	if(Pack_Index==0 && result==1024) 
	{
		EraseOTA();
	}
	uint32_t App=START_ADDRESS;
/* 	int page=*((__IO uint8_t*)(Addr));//使用指针访问指定地址下的数据
	if(page==1) App=FLASH_APP2_ADDR;
	else App=0X08005000;
 */
	printf("write=%x idx=%d \n",App+i+Pack_Index*1024,Pack_Index);
/*对Flash写入数据的时候，不能采用字节单位的写入方式，至少要以双字节的方式，才能保证不会写入错误。*/
	for(i=0;i<result/2;i++)
	{
		MyFLASH_ProgramHalfWord(App+i*2+Pack_Index*1024,Uart3Rxbuf[i*2+12+offset]|Uart3Rxbuf[i*2+13+offset]<<8);
	}
	if(Pack_Index==Pack_Length-1 && index==Pack_Index) 
	{
		printf("OTA succeed by MQTT addr=%x,result=%d \n",App,result);
		//OTA_Reboot();
	}
	return Pack_Index;
}
uint8_t Uart3_RecvFlagOTA(void)
{
	//printf("%s:%d rxLen:%d\n",__func__,__LINE__,Uart3RxLen);
		if(Uart3RxOKFlag==0x55)
		{
			Uart3RxOKFlag=0;
			Uart3RxLen=Uart3IntRxLen;
			memcpy(Uart3Rxbuf,Uart3IntRxbuf,Uart3IntRxLen);//把缓冲区的数据，放入需要解析的数组
			Uart3IntRxLen=0;
	//printf("%s:%d rxLen:%d\n",Uart3Rxbuf,Uart3IntRxLen,Uart3RxLen);
			return 1;
		}
		return 0;
}
uint8_t Uart3_RecvFlagHttp(void)
{
	//printf("%s:%d rxLen:%d\n",__func__,__LINE__,Uart3RxLen);
		if(Uart3RxOKFlag==0x55)
		{
			Uart3RxOKFlag=0;
			Uart3RxLen=Uart3IntRxLen;
			memcpy(Uart3Rxbuf,Uart3IntRxbuf,Uart3IntRxLen);//把缓冲区的数据，放入需要解析的数组
			Uart3IntRxLen=0;
	//printf("%s:%d rxLen:%d\n",Uart3Rxbuf,Uart3IntRxLen,Uart3RxLen);
			return 1;
		}
		return 0;
}



/*串口通讯采用了字节数组作为缓冲区的方式，这样在接收大量数据的时候必然会出现丢失数据的问题，尤其是连续不间断数据量超过了缓冲区大小的时候最为明显。为了接收升级程序的bin文件（70k+字节），不得已采用了分包的形式，每包数据1k字节，才能实现程序完整接收，未来建议采用环形队列方式的作为接收缓冲区，可以很好的解决这个问题。*/
char* usart3_recvOTA(int timeout, char* expStr,char *cDeviceId)
{
	static unsigned long enter_cnt=0;
	static int length=0;
	static int index=0;
	u8 status=AT24C08_ReadOneByte(FLASH_UPDATE_STATUS_ADDR);
	int i = 0;
	int iLoopCnt = timeout/10;
	for(i=0; i<iLoopCnt; i++)
	{
		FeedDog();
		if(Uart3_RecvFlagOTA()==1)//如果接收到串口数据
		{
			if (Uart3RxLen>1020){
				length+=Uart3RxLen;
//				printf("Upgrade app recv len:%d\n",length);
				printf("Upgrade app recv len:%d\n",i);
				if(index!=Flash_Write_App2(index)) {printf("index=%d error\n",index);index=0;break;} //序号不连续，退出升级循环
				else {index++;i=0;iLoopCnt=1000;} //进入mqtt升级循环，不再退出直到重启
			}
			else
			{
				char strbuf[64];
				sprintf(strbuf,"%s Update",cDeviceId);
				if(strstr((char*)Uart3Rxbuf,strbuf)!=NULL) http_chunked_download();
//				if(strstr((char*)Uart3Rxbuf,"from C#")!=NULL) http_chunked_download();//"https://service-ydxf.oss-cn-beijing.aliyuncs.com/2025/F103.bin");
			}
			if(strstr((char*)Uart3Rxbuf,"messagePayload")!=NULL)
			{
				printf("---------------- mqtt FLAG:%d status:%X resCNT:%d at %x\n",AT24C08_ReadOneByte(FLASH_FLAG_ADDR),status,AT24C08_ReadOneByte(RESET_CNT_ADDR),SCB->VTOR);
			}
		}
		else vTaskDelay(10);
	}
	//if(enter_cnt==10) 	http_chunked_download(); //通过http向后台查询MD5，不相同则升级.因为禁止主动升级，故屏蔽
	if(enter_cnt>4000) {  //半小时以后超时重启
					printf("----------------30 min time out FLAG:%d status:%X resCNT:%d at %x\n",AT24C08_ReadOneByte(FLASH_FLAG_ADDR),status,AT24C08_ReadOneByte(RESET_CNT_ADDR),SCB->VTOR);
					AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR,0xe3); //标记升级状态标志为升级超时错误，重启恢复备份程序
					NVIC_SystemReset();
			}
	printf("+");
	enter_cnt++;
	return NULL;
}

void CheckUpdate(char *cDeviceId)
{
	static int enter_cnt=0;
	static int index=0;
	u8 status=AT24C08_ReadOneByte(FLASH_UPDATE_STATUS_ADDR);
	int i = 0;
	int iLoopCnt = 5;
	for(i=0; i<iLoopCnt; i++)
	{
		FeedDog();
		if(Uart3_RecvFlagOTA()==1)//如果接收到串口数据
		{
			if (Uart3RxLen>1020){
				printf("Upgrade OTA recv len:%d\n",Uart3RxLen);
				if(index!=Flash_Write_OTA(index)) {printf("index=%d error\n",index);index=0;break;} //序号不连续，退出升级循环
				else {index++;i=0;iLoopCnt=1000;} //进入mqtt升级循环，不再退出直到重启
//					AT24C08_WriteOneByte(FLASH_UPDATE_FLAG_ADDR,1); //标记升级状标志进入OTA程序
//					NVIC_SystemReset();
			}
			else
			{
				char strbuf[64];
				sprintf(strbuf,"%s Update",cDeviceId);
				//printf("%s\n",strbuf);
				if(strstr((char*)Uart3Rxbuf,strbuf)!=NULL)
				{
					AT24C08_WriteOneByte(FLASH_UPDATE_FLAG_ADDR,1); //标记升级状标志进入OTA程序
					NVIC_SystemReset();
				}
				if(strstr((char*)Uart3Rxbuf,"messagePayload")!=NULL)
				{
					printf("---------------- mqtt FLAG:%d status:%X resCNT:%d at %x\n",AT24C08_ReadOneByte(FLASH_FLAG_ADDR),status,AT24C08_ReadOneByte(RESET_CNT_ADDR),SCB->VTOR);
				}
			}
		}
		else vTaskDelay(10);
	}
	if(enter_cnt++>10 &&status!=0) 
	{//十秒以后认为升级正常，消除回滚标记0xfe->0
		AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR,0);
	}
	if(enter_cnt%10000 ==0) 	http_chunked_download(); //固定周期检查最新程序更新情况
	printf(".");
}

char* usart3_recvHttp()
{
	static int length=0;
	int i = 0;
	int iLoopCnt = 1000;
	for(i=0; i<iLoopCnt; i++)
	{
			//printf("app recv len:%d\n",length);				
		FeedDog();
		if(Uart3_RecvFlagHttp()==1)//如果接收到串口数据
		{
				length+=Uart3RxLen;
		}
		else vTaskDelay(10);
	}
	return NULL;
	//printf("app recv:%s\n",Uart3Rxbuf);				
}
void mqttjz(char * id)
{
	printf("mqtt id=%s\n",id);
	//使用EC800K连接阿里云mqtt说明
	SendATCmd("AT+QMTCFG=\"version\",0,4\r\n",3000,"OK");
	//阿里和公用mqtt不同，必须设置版本才能建立连接
	printf("mqtt server=%s\n","mqtt.ydxf.net");
	SendATCmd("AT+QMTOPEN=0,\"mqtt.ydxf.net\",1883\r\n",3000,"+QMTOPEN: 0,0");
	//打开服务器端口，其他返回0，1、2、3、4均表示失败	
	if((strncmp(id,"@@@",3)==0)) strcpy(id,"GID_Equip@@@e_000_000052");
	char cmd[100];
	sprintf(cmd,"AT+QMTCONN=0,%s,%s,\"123456\"\r\n",id,id);
	printf("mqttjz=%s\n",cmd);
	SendATCmd(cmd,3000,"+QMTCONN: 0,0,0");
	//SendATCmd("AT+QMTCONN=0,\"GID_Equip@@@e_100_000121\",\"GID_Equip@@@e_100_000121\",\"123456\"\r\n",3000,"+QMTCONN: 0,0,0");
	//连接服务器，id，name，pwd，必须跟要求一致，不能出错
	SendATCmd("AT+QMTSUB=0,1,\"equip_req\",1\r\n",3000,"OK");
	//订阅主题也要和后台一致
	//自编后台测试程序可以完成收发数据，分包传送二进制文件
}

void HttpjzVER()
{
	//使用EC800K通过http接收文件说明
	SendATCmd("AT+QIOPEN=1,0,\"TCP\",\"service-ydxf.oss-cn-beijing.aliyuncs.com\",80,0,1\r\n",3000,"+QIOPEN: 0,0");
	//使用公网测试地址
	//SendATCmd("AT+QISEND=0,40\r\n",3000,">");//40是长度但不能算回车换行
	SendATCmd("AT+QISEND=0,81\r\n",3000,">");//40是长度但不能算回车换行
	//设置发送命令的长度
	SendATCmd("GET /2025/1ver.txt HTTP/1.1\r\nHost: service-ydxf.oss-cn-beijing.aliyuncs.com\r\n\r\n\r\n",3000,"OK");
//	SendATCmd("GET /1.txt HTTP/1.1\r\nHost: mnif.cn\r\n\r\n\r\n",3000,"OK");
	//发送get命令即可收到返回的文件
}
void Httpjz1K()
{
	//使用EC800K通过http接收文件说明
	SendATCmd("AT+QIOPEN=1,0,\"TCP\",\"service-ydxf.oss-cn-beijing.aliyuncs.com\",80,0,1\r\n",3000,"+QIOPEN: 0,0");
	//使用公网测试地址
	//SendATCmd("AT+QISEND=0,40\r\n",3000,">");//40是长度但不能算回车换行
	SendATCmd("AT+QISEND=0,100\r\n",3000,">");//40是长度但不能算回车换行
	//设置发送命令的长度
	SendATCmd("GET /2025/F103.bin HTTP/1.1\r\nHost: service-ydxf.oss-cn-beijing.aliyuncs.com\r\nRange: bytes=0-1023\r\n\r\n\r\n",3000,"OK");
//	SendATCmd("GET /1.txt HTTP/1.1\r\nHost: mnif.cn\r\n\r\n\r\n",3000,"OK");
	//发送get命令即可收到返回的文件
}
void Httpjz()
{
	SendATCmd("AT+QIOPEN=1,0,\"TCP\",\"service-ydxf.oss-cn-beijing.aliyuncs.com\",80,0,1\r\n",3000,"+QIOPEN: 0,0");
	SendATCmd("AT+QISEND=0,81\r\n",3000,">");//40是长度但不能算回车换行
	SendATCmd("GET /2025/F103.bin HTTP/1.1\r\nHost: service-ydxf.oss-cn-beijing.aliyuncs.com\r\n\r\n\r\n",3000,"+QIURC:");
	printf("\r\n");
	printf("\r\n");
	printf("\r\n");
	FeedDog();
	SendATCmd("AT+QICLOSE=0\r\n",3000,"OK");
}
int FindOffset(char * strbuf,char * substr)
{
	int i=0;int j=0;
	for(i=0;i<strlen(strbuf);i++)
	{
		if(strbuf[i]==substr[0])
		{
			for(j=1;j<strlen(substr);j++)
			{
				if(strbuf[i+j]!=substr[j]) continue;
			}
			return i;
		}
	}
	return -1;
}
void substring(const char *source, int start, int length, char *target) {
for (int i = 0; i < length && source[start + i] != '\0'; i++) {
target[i] = source[start + i];
}
target[length] = '\0'; // 添加结束符
}

typedef struct {
    int status_code;
    long content_length;
    long range_start;
    long range_end;
    long total_size;
    char content_type[50];
    char etag[50];
    char last_modified[50];
} http_response_info;

int parse_http_response(const char *response, http_response_info *info, char **data_start) {
    // 初始化结构体
    memset(info, 0, sizeof(http_response_info));
    
    // 查找HTTP状态行
    const char *status_line = response;
    if (strstr(response, "HTTP/") == response) {
        sscanf(response, "HTTP/1.%*d %d", &info->status_code);
    }
    
    // 查找Content-Length
    const char *content_length_ptr = strstr(response, "Content-Length: ");
    if (content_length_ptr) {
        sscanf(content_length_ptr, "Content-Length: %ld", &info->content_length);
    }
    
    // 查找Content-Range
    const char *content_range_ptr = strstr(response, "Content-Range: ");
    if (content_range_ptr) {
        sscanf(content_range_ptr, "Content-Range: bytes %ld-%ld/%ld", 
               &info->range_start, &info->range_end, &info->total_size);
    }
    
    // 查找Content-Type
    const char *content_type_ptr = strstr(response, "Content-Type: ");
    if (content_type_ptr) {
        sscanf(content_type_ptr, "Content-Type: %49[^\r\n]", info->content_type);
    }
    
    // 查找ETag
    const char *etag_ptr = strstr(response, "ETag: ");
    if (etag_ptr) {
        sscanf(etag_ptr, "ETag: \"%49[^\"]\"", info->etag);
    }
    
    // 查找Last-Modified
    const char *last_modified_ptr = strstr(response, "Last-Modified: ");
    if (last_modified_ptr) {
        sscanf(last_modified_ptr, "Last-Modified: %49[^\r\n]", info->last_modified);
    }
    
    // 查找数据起始位置 (空行后的第一个字节)
    const char *empty_line = strstr(response, "\r\n\r\n");
    if (empty_line) {
        *data_start = (char *)(empty_line + 4); // 跳过\r\n\r\n
    } else {
        empty_line = strstr(response, "\n\n");
        if (empty_line) {
            *data_start = (char *)(empty_line + 2); // 跳过\n\n
        } else {
            return -1; // 未找到数据起始位置
        }
    }
    
    return 0;
}
void print_response_info(const http_response_info *info) {
    printf("HTTP状态码: %d (Partial Content)\n", info->status_code);
    printf("内容类型: %s\n", info->content_type);
    printf("内容长度: %ld 字节\n", info->content_length);
    printf("内容范围: 字节 %ld-%ld/%ld\n", 
           info->range_start, info->range_end, info->total_size);
    printf("ETag: %s\n", info->etag);
    printf("最后修改时间: %s\n", info->last_modified);
    printf("文件总大小: %ld 字节\n", info->total_size);
}

char* GetATData(char* cmdBuff, int timeout, char* expStr)
{
	char* http_response = NULL;
	if(cmdBuff)
	{
		//printf("send cmd:%s",cmdBuff);
		Uart3Recv_Clear();//发送前清除一下接收缓存
		usart3_send((unsigned char*)cmdBuff, strlen(cmdBuff));
		//return NULL;
		
		
		
		http_response = usart3_recv(timeout, expStr);
		http_response_info info;
    char *data_start;
    
    if (parse_http_response(http_response, &info, &data_start) == 0) {
        //print_response_info(&info);
        
        // 计算数据长度
        size_t data_length = info.content_length;
        printf("\nstart=: %p\n", data_start);
        printf("data length=: %zu byte\n", data_length);
				printf("range: byte %ld-%ld/%ld\n", 
           info.range_start, info.range_end, info.total_size);
        printf("\noffset=: %d\n", data_start - http_response);
        printf("All data length=: %zu byte\n", Uart3RxLen);
        
        // 这里可以处理数据内容
        // process_data(data_start, data_length);
    } else {
//        printf("解析HTTP响应失败\n");
        printf("HTTP fail\n");
    }
		
		
		/*int offset=strstr(recv,"\r\n\r\n")- recv + 4;
		printf("offlen1=%d",offset);
		int start=strstr(recv,"Content-Range: bytes ")-recv + 21;
		int end=strstr(recv,"\r\nAccept")-recv;
		char target[20];
		substring(recv, start, end-start, target);
		end=strstr(target,"-")-target;
		start=strstr(target,"/")-target;
		
		printf("offlen2=%d",offset);*/
	}
	else
	{
		return NULL;
	}
	return http_response;
}
int PackOK()
{
	char * cmd1="GET /2025/F103.bin HTTP/1.1\r\nHost: service-ydxf.oss-cn-beijing.aliyuncs.com\r\nRange: bytes=0-1023\r\n\r\n\r\n";
	char cmd0[200];
	sprintf(cmd0,"AT+QISEND=0,%d\r\n",strlen(cmd1));
	//printf("strlen=%d\n\n",strlen(cmd1));
	SendATCmd(cmd0,3000,">");//40是长度但不能算回车换行
	GetATData(cmd1,3000,"+QIURC:");
	return 0;
}
void EraseApp2()
{}
void HttpGetBin()
{
	SendATCmd("AT+QIOPEN=1,0,\"TCP\",\"service-ydxf.oss-cn-beijing.aliyuncs.com\",80,0,1\r\n",3000,"+QIOPEN: 0,0");
	EraseApp2();
	while(PackOK())
	{
		FeedDog();
	}
	SendATCmd("AT+QICLOSE=0\r\n",3000,"OK");
}






char * send_to_server(char *cmd1)
{
	char cmd0[80];
		sprintf(cmd0,"AT+QISEND=0,%d\r\n",strlen(cmd1));
	//printf("strlen=%d\n\n",strlen(cmd1));
	SendATCmd(cmd0,3000,">");//40是长度但不能算回车换行
	//vTaskDelay(300);
	//FeedDog();
	return SendATCmd(cmd1,3000,"Content-Length:");
//	return SendATCmdHttp(cmd1,3000,"Content-Length:");
}
void recv_from_server(char *response, int length)
{
			response = usart3_recv(3000, "+QIURC:");

}

// 发送HEAD请求获取文件大小
// 解析HTTP响应，提取ETag等信息
static http_response_info g_http_info; // 定义为static保证全局可用
long get_file_size() {
	char request[256];
	snprintf(request, sizeof(request),
		"HEAD /2025/F103.bin HTTP/1.1\r\n"
		"Host: service-ydxf.oss-cn-beijing.aliyuncs.com\r\n"
		"Range: bytes=0-10\r\n\r\n");

	char* response = send_to_server(request);

	char *data_start = NULL;
	parse_http_response(response, &g_http_info, &data_start);

	// 解析Content-Length
	char* content_length = strstr(response, "Content-Range: bytes 0-10/");
	if (content_length) {
		long file_size = atol(content_length + 26); // 跳过"Content-Length: "
		//printf("---------------------MD5=%s idx=%d \n",g_http_info.etag,file_size);
		return file_size;
	}
	return -2; // 未找到Content-Length
}
 #define CHUNK_SIZE 768  //1024 // 1KB分块超过模块缓冲区，512会因包数超过147出错，移远留坑，800也错

void save_to_storage(int Pack_Index, int offset, int data_len)
{
		//printf("write=%x idx=%d \n",FLASH_APP2_ADDR+Pack_Index*CHUNK_SIZE,Pack_Index);
/*对Flash写入数据的时候，不能采用字节单位的写入方式，至少要以双字节的方式，才能保证不会写入错误。*/
	int i=0;
	for(i=0;i<data_len/2;i++)
		{
			MyFLASH_ProgramHalfWord(FLASH_APP2_ADDR+i*2+Pack_Index*CHUNK_SIZE,Uart3Rxbuf[i*2+offset]|Uart3Rxbuf[i*2+offset+1]<<8);
//MyFLASH_ProgramHalfWord(FLASH_APP2_ADDR+i*2+Pack_Index*CHUNK_SIZE,Uart3Rxbuf[i*2+12+offset]|Uart3Rxbuf[i*2+13+offset]<<8);
		}
}	

int download_in_chunks(long total_size) {
    int chunk_count = (total_size + CHUNK_SIZE - 1) / CHUNK_SIZE;
//    uint8_t buffer[CHUNK_SIZE];
printf("ts=%ld\r\n",total_size);
printf("ts=%d\r\n",chunk_count);

	// 构造带Range头的GET请求。不要在循环里申请内存，会导致堆空间不足
				char request[512];//256 bytes is not enough
    
    for (int i = 0; i < chunk_count; i++) {
        long start = i * CHUNK_SIZE;
        long end = (i + 1) * CHUNK_SIZE - 1;
        if (end >= total_size) end = total_size - 1;

        sprintf(request,
            "GET /2025/F103.bin HTTP/1.1\r\n"
            "Host: service-ydxf.oss-cn-beijing.aliyuncs.com\r\n"
            "Range: bytes=%ld-%ld\r\n\r\n\r\n",  // 关键：分块请求            "Connection: close\r\n\r\n",
             start, end);
	/*		 char request[256];
    snprintf(request, sizeof(request),
        "HEAD /2025/F103.bin HTTP/1.1\r\n"
        "Host: service-ydxf.oss-cn-beijing.aliyuncs.com\r\n"
        "Range: bytes=0-10\r\n\r\n");*/
	
//printf("l=%d,%s\n",Uart3RxLen,request);
        char *response=send_to_server(request);
					//printf("\nno response=%s,%d\n",response,i);
        
        // 跳过HTTP头（查找"\r\n\r\n"）
        //char *response;
        //recv_from_server(response, sizeof(response));
        char* body_start = strstr((char*)Uart3Rxbuf, "Content-Length:");
        body_start = strstr((char*)body_start, "\r\n\r\n");
				if(i>146 ) printf("\nbuf=%s\n",Uart3Rxbuf);
        if (!body_start)
				{
					printf("\n  no continue=%s,%d\n",body_start,i);
					return -1; // 未找到数据起始位置
				}
				body_start += 4; // 跳过空行
				int offset=body_start-(char*)Uart3Rxbuf;
        if (strstr(body_start, "QIURC:")!=NULL)
				{
					//printf("recv len:%d",Uart3RxLen);
					//printf("\ncontinuel=%s,%s\n","123",(char*)body_start);
					//continue;
				}

        // 读取分块数据
        int data_len = end - start + 1;
        //memcpy(buffer, body_start, data_len);
        
        // 保存到存储介质（伪代码）
printf("\ni=%d,%d\n",Uart3RxLen,offset);
printf("\nl=%d,%s\n",i,(char*)Uart3Rxbuf+offset);
        save_to_storage(i, offset, data_len);
        //FeedDog();delayms(1000);
        //FeedDog();delayms(1000);
        //FeedDog();delayms(1000);
        // 进度显示（可选）
        printf("Downloaded %.1f%%\r", (i+1)*100.0/chunk_count);
    }
}
#define MAX_RETRY 3

void download_with_retry(int chunk_id) {
    int retry_count = 0;
    while (retry_count < MAX_RETRY) {
        if (download_in_chunks(chunk_id) > 0 ) {
            return;
        }
        retry_count++;
        vTaskDelay(1000); // 等待1秒重试
    }
    // 严重错误处理
    while(1);
}
int validate_file(long file_size)
{
	// 计算下载区MD5
	uint8_t md5_val[16];
	calc_app2_md5(FLASH_APP2_ADDR, file_size, md5_val);
	print_md5(md5_val);

	// 获取ETag（MD5字符串）
	extern http_response_info g_http_info; // 需在下载流程中赋值
	char etag_md5_str[33] = {0};
	strncpy(etag_md5_str, g_http_info.etag, 32);

	// 将本地MD5转为字符串
	char local_md5_str[33] = {0};
	for(int i=0; i<16; i++) {
		sprintf(local_md5_str+i*2, "%02X", md5_val[i]);
	}

	// 比较MD5
	if(strcasecmp(local_md5_str, etag_md5_str) == 0) {
		printf("MD5 right!\n");
		return 1;
	} else {
		printf("MD5 fail ! ETag=%s, Local=%s\n", etag_md5_str, local_md5_str);
		return 0;
	}
}
int merge_chunks(long file_size)
{
	// Implementation for merging chunks goes here
}
int NoUpgrade()
{//比较版本高低
    char request[256];
    snprintf(request, sizeof(request),
        "GET /2025/1ver.txt HTTP/1.1\r\n"
        "Host: service-ydxf.oss-cn-beijing.aliyuncs.com\r\n\r\n");
    char* response;
		response=send_to_server(request);
    char* content_length = strstr(response,"BinVer=");
    if (content_length) {
		int major = 0, minor = 0;
		printf("AT+QIURC=\"file=%s\",0\r\n",content_length);
		sscanf(content_length, "BinVer=%d.%d", &major, &minor);        
		printf("file_size=%d .  %D\r\n",major, minor);
        return 1; // 需要升级
    }
    //return 0; // 未找到Content-Length
}
void http_chunked_download() {
	// 0. 建立TCP连接
	SendATCmd("AT+QIOPEN=1,0,\"TCP\",\"service-ydxf.oss-cn-beijing.aliyuncs.com\",80,0,1\r\n",3000,"+QIOPEN: 0,0");
	if(NoUpgrade()==0) 
	{//没有升级文件
		SendATCmd("AT+QICLOSE=0\r\n",3000,"OK");
		printf("No Upgrade file! TCP closed\n");
		AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR,0xe8); //标记升级状态,前后台程序相同，无需升级
		return;
	}
	// 1. 获取文件信息
    long file_size=get_file_size();
    if ( file_size== 0) {        file_size = 70*1024; // 使用默认值   
		}
//	SendATCmd("AT+QICLOSE=0\r\n",3000,"OK");
		
//return;
    // 2. 初始化存储
    //OTA_Erase();
        //printf("Download success!\n");

		//SendATCmd("AT+QIOPEN=1,0,\"TCP\",\"service-ydxf.oss-cn-beijing.aliyuncs.com\",80,0,1\r\n",3000,"+QIOPEN: 0,0");

    // 3. 分块下载
    //for (int i = 0; i < (file_size + CHUNK_SIZE - 1) / CHUNK_SIZE; i++) {
    //    download_with_retry(file_size);
		FeedDog();
		//download_in_chunks(73520);
	printf("file_size:%d\n", file_size);
		if(download_in_chunks(file_size)==-1) 
		{
			printf("download fail!\n");
			return;
		}
    //}
	SendATCmd("AT+QICLOSE=0\r\n",3000,"OK");

    // 4. 校验与合并
    if (validate_file(file_size)) {
        merge_chunks(file_size);
        printf("Download success!\n");
		printf("reboot  by HTTP addr=%x,file_size=%ld \n",FLASH_APP2_ADDR,file_size);
		OTA_Reboot();
    } else {
        printf("CRC check failed!\n");
    }
}
void OTA_Reboot(void)
{ 
		AT24C08_WriteOneByte(FLASH_UPDATE_STATUS_ADDR,1); //标记升级状态成功，不是升级需求FLASH_UPDATE_FLAG_ADDR，标志成功
		NVIC_SystemReset();//while(1){}
}

// 示例：计算Flash升级区的MD5值
void calc_app2_md5(uint32_t addr, uint32_t size, uint8_t out_md5[16]) {
	// 分块MD5计算，适配内存限制
	#define MD5_BLOCK_SIZE 512
	uint8_t block[MD5_BLOCK_SIZE];
	uint32_t remain = size;
	uint32_t offset = 0;
	// 初始化MD5上下文
	MD5_CTX ctx;
	MD5_Init(&ctx);
	while(remain > 0) {
		uint32_t chunk = (remain > MD5_BLOCK_SIZE) ? MD5_BLOCK_SIZE : remain;
		memcpy(block, (uint8_t *)(addr + offset), chunk);
		MD5_Update(&ctx, block, chunk);
		offset += chunk;
		remain -= chunk;
	}
	MD5_Final(out_md5, &ctx);
	#undef MD5_BLOCK_SIZE
}


// 打印MD5值
void print_md5(const uint8_t md5[16]) {
	printf("MD5: ");
	for(int i=0; i<16; i++) {
		printf("%02x", md5[i]);
	}
	printf("\n");
}
char* SendATCmdHttp(char* cmdBuff, int timeout, char* expStr)
{
	char* recv = NULL;
	if(cmdBuff)
	{
		//printf("send cmd:%s",cmdBuff);
		Uart3Recv_Clear();//发送前清除一下接收缓存
		usart3_send((unsigned char*)cmdBuff, strlen(cmdBuff));
//FeedDog();vTaskDelay(1000);
		recv = usart3_recv(timeout, expStr);
	}
	else
	{
		return NULL;
	}
	if(recv)
	{
		//printf("recv len:%d",Uart3RxLen);
	}
	return recv;
}
int Erase_page(unsigned int pageaddr,unsigned int num)
{
		int i =0;
	  int state = 0;
	  
	  FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);
		FLASH_Unlock();
	  FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_PGERR | FLASH_FLAG_WRPRTERR);
		for(i = 0; i < num; i++)
		{
				state = FLASH_ErasePage(pageaddr+i*0x800);
			//FeedDog();
				if(state != FLASH_COMPLETE)
				{
					FLASH_Lock();
					return state;
				
				}
		}
		FLASH_Lock();
		
		return 0;

}
void MyFLASH_ProgramHalfWord(uint32_t Address, uint16_t Data)
{
	FLASH_Unlock();							//解锁
	FLASH_ProgramHalfWord(Address, Data);	//编程半字
	FLASH_Lock();							//加锁
}


 int mqttjz2(char * id)
{
	//使用EC800K连接阿里云mqtt说明
	SendATCmd("AT+QMTCFG=\"version\",0,4\r\n",3000,"OK");
	//阿里和公用mqtt不同，必须设置版本才能建立连接
	SendATCmd("AT+QMTOPEN=0,\"mqtt.ydxf.net\",1883\r\n",3000,"+QMTOPEN: 0,0");
	//打开服务器端口，其他返回0，1、2、3、4均表示失败	
	if((strncmp(id,"@@@",3)==0)) strcpy(id,"GID_Equip@@@e_000_000052");
	char cmd[100];
	sprintf(cmd,"AT+QMTCONN=0,%s,%s,\"123456\"\r\n",id,id);
	SendATCmd(cmd,3000,"+QMTCONN: 0,0,0");
	//连接服务器，id，name，pwd，必须跟要求一致，不能出错
	SendATCmd("AT+QMTSUB=0,1,\"equip_req\",1\r\n",3000,"OK");
	//订阅主题也要和后台一致
	//自编后台测试程序可以完成收发数据，分包传送二进制文件
	return 1;
}

#include "uart.h"
#include "string.h"
#include "stdio.h"
#include "delay.h"
#define START_ADDRESS 0X08019000
#define FLASH_FLAG_ADDR	0X0803E800

extern uint8_t Uart3Rxbuf[UART3_BUFF_LEN];
extern uint16_t Uart3RxLen;

/*====================Flash基本操作函数(start)====================*/

/*
	函数功能：擦除页
	参数：
			pageaddr 起始地址
			num      擦除的页数
			size     每页大小
*/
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

char* usart3_recvOTA2(int timeout, char* expStr)
{
	static int idx = 0;
	int i = 0;
	int iLoopCnt = timeout/10;
	for(i=0; i<iLoopCnt; i++)
	{
		if(Uart3_RecvFlag()==1)//如果接收到串口数据
		{
				printf("recv %d,len=%d cmd:%s\n",idx++,Uart3RxLen,(char*)Uart3Rxbuf);
				if((Uart3Rxbuf[18]==44 && Uart3Rxbuf[32]=='H') || 
					(Uart3Rxbuf[19]==44 && Uart3Rxbuf[33]=='H') ||
				(Uart3Rxbuf[17]==44 && Uart3Rxbuf[31]=='H'))
				{
					uint32_t Addr=FLASH_FLAG_ADDR;
					int data1=*((__IO uint8_t*)(Addr));//使用指针访问指定地址下的数据
					printf("\n\n\n\n\n\n\n\n\nrecv mqtt cmd:%d  %x\n",data1,SCB->VTOR);
					Erase_page(Addr,1);
					printf("recv mqtt cmd:%d %d %d\n",Uart3Rxbuf[18],Uart3Rxbuf[19],Uart3Rxbuf[20]);
					MyFLASH_ProgramHalfWord(Addr,2);//0或1 决定启用那套程序 jz
					printf("recv mqtt upgrade cmd:%d  %x\n",data1,Addr);
					while(1){};
				}
		}
		else vTaskDelay(10);
	}
	//printf("recv  mqtt len:%d\n",Uart3RxLen);				
	printf(".");
	return NULL;
}

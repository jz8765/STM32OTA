#include "delay.h"
#include "wdt.h"



//初始化延迟函数
//当使用OS的时候,此函数会初始化OS的时钟节拍
//配置等待时间单位为1ms
void delay_init(void)
{
	if(SysTick_Config(SystemCoreClock / 1000))//systick中断配置，1ms进入中断一次，stm32f10x_it.c 文件中的SysTick_Handler函数中调用计数
  { 	
		
  }
}								    


static __IO uint32_t TimingDelay;//时间计数值
//1ms延时
void delay_ms(__IO uint32_t  nTime)
{	 		  	  
	uint8_t cnt = 0;
  TimingDelay = nTime;
	
	
  while(TimingDelay != 0)
	{
		if (cnt++ >= 80)
		{
			FeedDog();
			cnt = 0;
		}
	}
 	    
} 

unsigned long g_Uptime = 0;
unsigned short g_ms = 0;
int flag = 0;

//1ms被调用一次
void TimingDelay_Decrement(void)
{
	g_ms++;
	if (g_ms == 1000)
	{
		g_ms = 0;
		g_Uptime++;
		flag = 1;
	}
  if (TimingDelay != 0x00)
  { 
    TimingDelay--;
  }
}














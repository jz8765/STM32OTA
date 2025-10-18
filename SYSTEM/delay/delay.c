#include "delay.h"
#include "wdt.h"

//#include "FreeRTOS.h"					//FreeRTOS使用		  
//#include "task.h"



//初始化延迟函数
//当使用OS的时候,此函数会初始化OS的时钟节拍
//配置等待时间单位为1ms
/*void delay_init(void)
{
	if(SysTick_Config(SystemCoreClock / 1000))//systick中断配置，1ms进入中断一次，stm32f10x_it.c 文件中的SysTick_Handler函数中调用计数
  { 	
		
  }
}*/								    
//初始化延迟函数
//SYSTICK的时钟固定为AHB时钟，基础例程里面SYSTICK时钟频率为AHB/8
//这里为了兼容FreeRTOS，所以将SYSTICK的时钟频率改为AHB的频率！
//SYSCLK:系统时钟频率
static u8  fac_us=0;							//us延时倍乘数			   
static u16 fac_ms=0;							//ms延时倍乘数,在ucos下,代表每个节拍的ms数
#define configTICK_RATE_HZ						(1000)                  //时钟节拍频率，这里设置为1000，周期就是1ms
	
void delay_init()
{
	u32 reload;
	SysTick_CLKSourceConfig(SysTick_CLKSource_HCLK);//选择外部时钟  HCLK
	fac_us=SystemCoreClock/1000000;				//不论是否使用OS,fac_us都需要使用
	reload=SystemCoreClock/1000000;				//每秒钟的计数次数 单位为M  
	reload*=1000000/configTICK_RATE_HZ;			//根据configTICK_RATE_HZ设定溢出时间
												//reload为24位寄存器,最大值:16777216,在72M下,约合0.233s左右	
	fac_ms=1000/configTICK_RATE_HZ;				//代表OS可以延时的最少单位	   

	SysTick->CTRL|=SysTick_CTRL_TICKINT_Msk;   	//开启SYSTICK中断
	SysTick->LOAD=reload; 						//每1/configTICK_RATE_HZ秒中断一次	
	SysTick->CTRL|=SysTick_CTRL_ENABLE_Msk;   	//开启SYSTICK    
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
			//FeedDog();
			cnt = 0;
		}
	}
 	    
} 

unsigned long g_Uptime = 0;
unsigned short g_ms = 0;
int g_flag = 0;

//1ms被调用一次
void TimingDelay_Decrement(void)
{
	g_ms++;
	if (g_ms == 1000)
	{
		g_ms = 0;
		g_Uptime++;
		g_flag = 1;
	}
  if (TimingDelay != 0x00)
  { 
    TimingDelay--;
  }
}


void Delay_us(uint32_t nus)
{
  uint32_t tickStart, tickCur, tickCnt;
  uint32_t tickMax = SysTick->LOAD;
  uint32_t udelay_value = (SysTick->LOAD/1000)*nus;

  tickStart = SysTick->VAL;
  while(1)
  {
    tickCur = SysTick->VAL;
    tickCnt = (tickStart < tickCur) ? (tickMax+tickStart-tickCur) : (tickStart-tickCur);
    if (tickCnt > udelay_value)
      break;
  }
}










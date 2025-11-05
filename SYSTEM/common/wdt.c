#include "wdt.h"
#include "delay.h"
#include "sys.h"

__IO uint32_t LsiFreq = 40000,Timecouter;
void WDT_Init(void)
{
	RCC_LSICmd(ENABLE); //低频使用内部晶振40Khz
	//FeedDog(); vTaskDelay(1000);//等待5秒
	//printf("App start 1.\r\n");
	//FeedDog(); vTaskDelay(1000);//等待5秒
	//printf("App start 2.\r\n");
	//FeedDog(); vTaskDelay(1000);//等待5秒
	//printf("App start 3.\r\n");
	//FeedDog(); vTaskDelay(1000);//等待5秒
	//printf("App start 4.\r\n");
	//FeedDog(); vTaskDelay(1000);//等待5秒
	//printf("App start 5.\r\n");
  /* Wait till LSI is ready */
  while (RCC_GetFlagStatus(RCC_FLAG_LSIRDY) == RESET)
  {}

  IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);

  /* IWDG counter clock: LSI/32 */
  IWDG_SetPrescaler(IWDG_Prescaler_32);

  /* Set counter reload value to obtain 250ms IWDG TimeOut.
     Counter Reload Value = 250ms/IWDG counter clock period
                          = 250ms / (LSI/32)
                          = 0.25s / (LsiFreq/32)
                          = LsiFreq/(32 * 4)
                          = LsiFreq/128
   */
  IWDG_SetReload(4095*4);//通过这里调节看门狗复位时间（4095*2=不能超过4秒），这个值越大，复位时间越长LsiFreq/64
  //实测改变大小没有作用，一般就在4秒以内
  /* Reload IWDG counter */
  IWDG_ReloadCounter();

  /* Enable IWDG (the LSI oscillator will be enabled by hardware) */
  IWDG_Enable();
  printf("WatchDog_Init done.\r\n");
}

void FeedDog(void)
{
	IWDG_ReloadCounter();//喂狗
}
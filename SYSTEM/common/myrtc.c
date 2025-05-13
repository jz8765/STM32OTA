#include "myrtc.h"




/**
  * 函    数：RTC初始化
  * 参    数：myrtc_time，初始化的时间
  * 返 回 值：无
  */
void MyRTC_Init(void)
{
	myrtc_struct myrtc_time;
	myrtc_time.rtc_year = 2022;
	myrtc_time.rtc_mon = 1;
	myrtc_time.rtc_day = 1;
	myrtc_time.rtc_hour = 0;
	myrtc_time.rtc_min = 0;
	myrtc_time.rtc_sec =0;
	/*开启时钟*/
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR, ENABLE);		//开启PWR的时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_BKP, ENABLE);		//开启BKP的时钟
	
	/*备份寄存器访问使能*/
	PWR_BackupAccessCmd(ENABLE);							//使用PWR开启对备份寄存器的访问
	
	if (BKP_ReadBackupRegister(BKP_DR1) != 0xA5A5)			//通过写入备份寄存器的标志位，判断RTC是否是第一次配置
															//if成立则执行第一次的RTC配置
	{
		RCC_LSEConfig(RCC_LSE_ON);							//开启LSE时钟
		while (RCC_GetFlagStatus(RCC_FLAG_LSERDY) != SET);	//等待LSE准备就绪
		
		RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);				//选择RTCCLK来源为LSE
		RCC_RTCCLKCmd(ENABLE);								//RTCCLK使能
		
		RTC_WaitForSynchro();								//等待同步
		RTC_WaitForLastTask();								//等待上一次操作完成
		
		RTC_SetPrescaler(32768 - 1);						//设置RTC预分频器，预分频后的计数频率为1Hz
		RTC_WaitForLastTask();								//等待上一次操作完成
		
		MyRTC_SetTime(&myrtc_time);									//设置时间，调用此函数，全局数组里时间值刷新到RTC硬件电路
		
		BKP_WriteBackupRegister(BKP_DR1, 0xA5A5);			//在备份寄存器写入自己规定的标志位，用于判断RTC是不是第一次执行配置
	}
	else													//RTC不是第一次配置
	{
		RTC_WaitForSynchro();								//等待同步
		RTC_WaitForLastTask();								//等待上一次操作完成
	}
}


/**
  * 函    数：RTC设置时间
  * 参    数：myrtc_time时间结构体
  * 返 回 值：成功0 失败-1
  * 说    明：
  */
int MyRTC_SetTime(myrtc_struct *myrtc_time)
{
	time_t time_cnt;		//定义秒计数器数据类型
	struct tm time_date;	//定义日期时间数据类型
	
	
	if(myrtc_time == NULL)
	{
			return -1;
	}
	
	time_date.tm_year = myrtc_time->rtc_year -1900;		
	time_date.tm_mon = myrtc_time->rtc_mon-1;
	time_date.tm_mday = myrtc_time->rtc_day;
	time_date.tm_hour = myrtc_time->rtc_hour;
	time_date.tm_min = myrtc_time->rtc_min;
	time_date.tm_sec = myrtc_time->rtc_sec;
	
	time_cnt = mktime(&time_date) - 8 * 60 * 60;	//调用mktime函数，将日期时间转换为秒计数器格式
													//- 8 * 60 * 60为东八区的时区调整
	
	
	RTC_SetCounter(time_cnt);						//将秒计数器写入到RTC的CNT中
	RTC_WaitForLastTask();							//等待上一次操作完成
	return 0;
}


/**
  * 函    数：RTC读取时间
  * 参    数：myrtc_time时间结构体
  * 返 回 值：无
  * 说    明：
  */
int MyRTC_ReadTime(myrtc_struct *myrtc_time)
{
	time_t time_cnt;		//定义秒计数器数据类型
	struct tm time_date;	//定义日期时间数据类型
	
	if(myrtc_time == NULL)
	{
			return -1;
	}
	
	time_cnt = RTC_GetCounter()+ 8 * 60 * 60;		//读取RTC的CNT，获取当前的秒计数器 + 8 * 60 * 60
													//+ 8 * 60 * 60为东八区的时区调整
	
	myrtc_time->rtc_time_stamp = time_cnt;
	time_date = *localtime(&time_cnt);				//使用localtime函数，将秒计数器转换为日期时间格式
	
	myrtc_time->rtc_year = time_date.tm_year + 1900;	
	myrtc_time->rtc_mon = time_date.tm_mon + 1;
	myrtc_time->rtc_day = time_date.tm_mday;
	myrtc_time->rtc_hour = time_date.tm_hour;
	myrtc_time->rtc_min = time_date.tm_min;
	myrtc_time->rtc_sec = time_date.tm_sec;
	return 0;
}














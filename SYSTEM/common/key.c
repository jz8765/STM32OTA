#include "stm32f10x.h"                  // Device header
#include "key.h"
#include "gpio.h"





char Get_Key_Value(void)
{  
	uint8_t KeyNum = 0;		//定义变量，默认键码值为0
	
	if (KEY_MENU_VALUE == 0)			//如果为0，则代表按键1按下
	{
		delayms(10);											//延时消抖
		while (KEY_MENU_VALUE == 0);	//等待按键松手
		delayms(10);											//延时消抖
		KeyNum = 1;												//置键码为1
	}
	if (KEY_RETURN_VALUE == 0)			//如果为0，则代表按键1按下
	{
		delayms(10);											//延时消抖
		while (KEY_RETURN_VALUE == 0);	//等待按键松手
		delayms(10);											//延时消抖
		KeyNum = 2;												//置键码为2
	}
	if (KEY_OK_VALUE == 0)			//如果为0，则代表按键1按下
	{
		delayms(10);											//延时消抖
		while (KEY_OK_VALUE == 0);	//等待按键松手
		delayms(10);											//延时消抖
		KeyNum = 3;												//置键码为3
	}
	
	return KeyNum;			//返回键码值，如果没有按键按下，所有if都不成立，则键码为默认值0
 }













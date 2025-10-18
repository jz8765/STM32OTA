#ifndef __KEY_H
#define __KEY_H
#include "24C08.h"

//按键值

//引脚和端口
#define KEY_OK_GROUP  		GPIOA
#define KEY_OK_PIN    		GPIO_Pin_5
#define KEY_MENU_GROUP    GPIOA
#define KEY_MENU_PIN      GPIO_Pin_6
#define KEY_RETURN_GROUP    	GPIOA
#define KEY_RETURN_PIN      	GPIO_Pin_1


//读取引脚状态
#define KEY_MENU_VALUE      GPIO_ReadInputDataBit(KEY_MENU_GROUP,KEY_MENU_PIN)  //按下按键为高电平
#define KEY_RETURN_VALUE    GPIO_ReadInputDataBit(KEY_RETURN_GROUP,KEY_RETURN_PIN)      //按下按键为低电平
#define KEY_OK_VALUE      GPIO_ReadInputDataBit(KEY_OK_GROUP,KEY_OK_PIN)      //按下按键为低电平

char Get_Key_Value(void);

#endif

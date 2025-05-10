#ifndef __SWITCHING_H
#define __SWITCHING_H
#include "stm32f10x.h"                  // Device header





//开关量输出
#define SWITCH_ID0           0xB0
#define SWITCH_ID1           0xB1
#define SWITCH_ID2           0xB2
#define SWITCH_ID3           0xB3
#define SWITCH_ID4           0xB5
#define SWITCH_ID5           0xB6
#define SWITCH_ID6           0xB7
#define SWITCH_ID7           0xB8
#define SWITCH_ID8           0xB9
#define SWITCH_ID9           0xBF
#define SWITCH_ID10          0xA7
#define SWITCH_ID11          0xA8
#define SWITCH_ID12          0xAB
#define SWITCH_ID13          0xBC
//开关量输入
#define SWITCH_ID14          0xA1
#define SWITCH_ID15          0xA5
#define SWITCH_ID16          0xA6



typedef struct{
		uint8_t Sw_Optype;		//开关量的操作类型	0：读取  1：设置
		uint8_t Sw_Swstate;		//设置状态。Sw_Optype=1时，Sw_Swstate=0 关闭，Sw_Swstate=1打开
		uint8_t Sw_ID;				//开关量ID
	  int8_t Return_Input_state;//Sw_Optype==0时 读取的状态
}SwitchingStruct;


int Switching_Operate(SwitchingStruct*pSwitch_Cmd);




#endif

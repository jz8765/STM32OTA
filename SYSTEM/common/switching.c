#include "stm32f10x.h"                  // Device header
#include "switching.h"
#include <stdio.h>

/*
	功能：根据操作指令，实现开关量的读写操作
	参数：pSwitch_Cmd:操作指令
				             返回读取的开关量输入状态
	返回值：0 成功 -1失败
*/
int Switching_Operate(SwitchingStruct*pSwitch_Cmd)
{

		SwitchingStruct cmdbuf;
	
	
	
		if(pSwitch_Cmd == NULL)
		{
				return -1;
		}
		
		cmdbuf.Sw_ID = pSwitch_Cmd->Sw_ID;
		cmdbuf.Sw_Optype = pSwitch_Cmd->Sw_Optype;
	  cmdbuf.Sw_Swstate = pSwitch_Cmd->Sw_Swstate;
		
	
		if(cmdbuf.Sw_Optype == 0)
		{

					switch(cmdbuf.Sw_ID)
					{
						  case 0xA1:
							    pSwitch_Cmd->Return_Input_state = GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_4);
									break;
							case 0xA5:
									pSwitch_Cmd->Return_Input_state = GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_5);
								  break;
							case 0xA6:
									pSwitch_Cmd->Return_Input_state = GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_6);
									break;
							default:
									break;					
					}
						
		
		}
		if(cmdbuf.Sw_Optype == 1)
		{
				if(cmdbuf.Sw_Swstate == 0)//关闭
				{
						switch(cmdbuf.Sw_ID)
						{
								case 0xB0:
										GPIO_WriteBit(GPIOB, GPIO_Pin_0,Bit_RESET);
										break;
								case 0xB1:
										GPIO_WriteBit(GPIOB, GPIO_Pin_1,Bit_RESET);
										break;
								case 0xB2:
										GPIO_WriteBit(GPIOB, GPIO_Pin_2,Bit_RESET);
										break;
								case 0xB3:
										GPIO_WriteBit(GPIOB, GPIO_Pin_3,Bit_RESET);
										break;
								case 0xB5:
										GPIO_WriteBit(GPIOB, GPIO_Pin_5,Bit_RESET);
										break;
								case 0xB6:
										GPIO_WriteBit(GPIOB, GPIO_Pin_6,Bit_RESET);
										break;
								case 0xB7:
										GPIO_WriteBit(GPIOB, GPIO_Pin_7,Bit_RESET);
										break;
								case 0xB8:
										GPIO_WriteBit(GPIOB, GPIO_Pin_8,Bit_RESET);
										break;
								case 0xBF:
										GPIO_WriteBit(GPIOB, GPIO_Pin_15,Bit_RESET);
										break;
								case 0xA7:
										GPIO_WriteBit(GPIOA, GPIO_Pin_7,Bit_RESET);
										break;								
								case 0xA8:
										GPIO_WriteBit(GPIOA, GPIO_Pin_8,Bit_RESET);
										break;								
								case 0xAB:
										GPIO_WriteBit(GPIOA, GPIO_Pin_11,Bit_RESET);
										break;									
								case 0xBC:
										GPIO_WriteBit(GPIOB, GPIO_Pin_12,Bit_RESET);
										break;									
								default:
										break;					
						}
				}
				if(cmdbuf.Sw_Swstate == 1)//打开
				{
						switch(cmdbuf.Sw_ID)
						{
								case 0xB0:
										GPIO_WriteBit(GPIOB, GPIO_Pin_0,Bit_SET);
										break;
								case 0xB1:
										GPIO_WriteBit(GPIOB, GPIO_Pin_1,Bit_SET);
										break;
								case 0xB2:
										GPIO_WriteBit(GPIOB, GPIO_Pin_2,Bit_SET);
										break;
								case 0xB3:
										GPIO_WriteBit(GPIOB, GPIO_Pin_3,Bit_SET);
										break;
								case 0xB5:
										GPIO_WriteBit(GPIOB, GPIO_Pin_5,Bit_SET);
										break;
								case 0xB6:
										GPIO_WriteBit(GPIOB, GPIO_Pin_6,Bit_SET);
										break;
								case 0xB7:
										GPIO_WriteBit(GPIOB, GPIO_Pin_7,Bit_SET);
										break;
								case 0xB8:
										GPIO_WriteBit(GPIOB, GPIO_Pin_8,Bit_SET);
										break;
								case 0xBF:
										GPIO_WriteBit(GPIOB, GPIO_Pin_15,Bit_SET);
										break;
								case 0xA7:
										GPIO_WriteBit(GPIOA, GPIO_Pin_7,Bit_SET);
										break;								
								case 0xA8:
										GPIO_WriteBit(GPIOA, GPIO_Pin_8,Bit_SET);
										break;								
								case 0xAB:
										GPIO_WriteBit(GPIOA, GPIO_Pin_11,Bit_SET);
										break;									
								case 0xBC:
										GPIO_WriteBit(GPIOB, GPIO_Pin_12,Bit_SET);
										break;									
								default:
										break;					
						}
				
				}
		
		}


		return 0;
}



















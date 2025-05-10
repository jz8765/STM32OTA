#include "stm32f10x.h"                  // Device header
#include "gpio.h"
#include "delay.h"
#include "sys.h"
#include <stdio.h>

//PB.4 £º LED
int Flag_Open_Led1min = 0;

int Open_Led(void)
{	
		GPIO_WriteBit(GPIOB, GPIO_Pin_4,Bit_SET);

		return 0;
}


int Close_Led(void)
{

		GPIO_WriteBit(GPIOB, GPIO_Pin_4,Bit_RESET);
		return 0;
}
































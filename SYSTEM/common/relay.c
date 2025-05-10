#include "stm32f10x.h"                  // Device header
#include "gpio.h"
#include "delay.h"
#include "sys.h"
#include <stdio.h>

//PC.1 £¨¿ØÖÆ¼ÌµçÆ÷£© 
int Open_Relay(void)
{	
		GPIO_WriteBit(GPIOC, GPIO_Pin_1,Bit_SET);

		return 0;
}


int Close_Relay(void)
{

		GPIO_WriteBit(GPIOC, GPIO_Pin_1,Bit_RESET);
		return 0;
}

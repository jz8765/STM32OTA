#ifndef __DELAY_H
#define __DELAY_H 			   
#include "sys.h"  

void delay_init(void);
void vTaskDelay(__IO uint32_t  nTime);
void Delay_us(uint32_t nus);
#endif






























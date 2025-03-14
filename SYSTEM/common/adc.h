#ifndef _ADC_H_
#define _ADC_H_
#include "sys.h"
extern void ADC_Config_Init(void);
extern void ADC_GPIO_Config_Init(void);
extern uint16_t GetVoltage(void);
extern float GetLiquidDepth(void);
#endif

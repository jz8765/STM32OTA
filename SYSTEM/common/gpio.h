#ifndef _GPIO_H_
#define _GPIO_H_
#include "sys.h"
extern void GPIO_Config_InitPB4(void);
extern void GPIO_Config_InitPB(void);

extern void GPIO_Config_InitPAInput(void);
extern uint8_t ReadPA1(void);
extern uint8_t ReadPA0(void);
extern uint8_t ReadPA5(void);

extern void GPIO_Config_InitPAOutput(void);
extern void GPIO_Config_InitPCOutput(void);

extern void GPIO_Config_InitPCInput(void);
extern uint8_t ReadPC3(void);
#endif


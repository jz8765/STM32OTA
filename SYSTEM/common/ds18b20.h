#ifndef DS18B20_H_
#define DS18B20_H_


#define DS18B20_CLK     RCC_APB2Periph_GPIOA
#define DS18B20_GPIO		GPIOA
#define DS18B20_PIN			GPIO_Pin_0
#include "sys.h"







void Config18b20 (int Temp_Upper_Limit,int Temp_Lower_Limit,int Temp_Resolution);
int Init18B20_GPIO(void);
float DS18B20_Get_Temp(void);




#endif

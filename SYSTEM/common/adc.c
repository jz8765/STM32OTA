#include "sys.h"
#include "delay.h"
#include <string.h>
#include <stdio.h>
#include "config.h"


#define ADBUFFLEN 10

uint8_t g_buffIdx = 0;
uint16_t g_adbuffer[ADBUFFLEN];
extern LiquidAlarmInfo gLiquidAlarmInfoBuff;
//ADC配置，ADC1通道4
void ADC_Config_Init(void)
{
	
	
	ADC_InitTypeDef  ADC_InitStructure;
  ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;
  ADC_InitStructure.ADC_ScanConvMode = DISABLE;
  ADC_InitStructure.ADC_ContinuousConvMode = DISABLE;
  ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None;
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
  ADC_InitStructure.ADC_NbrOfChannel = 1;
  ADC_Init(ADC1, &ADC_InitStructure);
	
	memset(g_adbuffer,0,sizeof(g_adbuffer));
  /* ADC1 regular channel4 configuration */ 
  ADC_RegularChannelConfig(ADC1, ADC_Channel_4, 1, ADC_SampleTime_13Cycles5);

  ADC_Cmd(ADC1, ENABLE);

  /* Enable ADC1 reset calibration register */   
  ADC_ResetCalibration(ADC1);
  /* Check the end of ADC1 reset calibration register */
  while(ADC_GetResetCalibrationStatus(ADC1));

  /* Start ADC1 calibration */
  ADC_StartCalibration(ADC1);
  /* Check the end of ADC1 calibration */
  while(ADC_GetCalibrationStatus(ADC1));

  /* Start ADC1 Software Conversion */ 
  ADC_SoftwareStartConvCmd(ADC1, ENABLE);//启动ADC1,软件方式
	
}
//GPIO初始化，PA4配置成ADC模拟输入
void ADC_GPIO_Config_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_ADC1|RCC_APB2Periph_AFIO,ENABLE);
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN;//模拟输入
  GPIO_Init(GPIOA,&GPIO_InitStructure);
}


int ADCData;//ADC寄存器值
uint16_t Vol_Value = 0;//ADC电压值

uint16_t GetVoltage(void)
{
	vTaskDelay(200);//等待200ms
	ADC_SoftwareStartConvCmd(ADC1,ENABLE); //启动ADC1 的软件转换功能
	vTaskDelay(200);
	while(!ADC_GetFlagStatus(ADC1,ADC_FLAG_EOC ));//等待转换结束
	ADCData=ADC_GetConversionValue(ADC1);//获取ADC采集值
	Vol_Value=ADCData*3300/4095;//ADC采集值转换成电压值，单位mV
	return Vol_Value;
}

float GetLiquidDepth(void)
{
	int i=0;
	uint16_t sum = 0;
	float depth = 0;
	g_adbuffer[g_buffIdx] = GetVoltage();
	g_buffIdx++;
	g_buffIdx %= ADBUFFLEN;
	for(i=0; i<ADBUFFLEN; i++)
	{
		sum += g_adbuffer[i];
	}
//	depth = (float)sum*1.5/ADBUFFLEN*0.6;
	
//	depth = (float)(sum*3/ADBUFFLEN*33 - 8613)/1000;//单位cm
	if(gLiquidAlarmInfoBuff.iRange == 3)
	{
			 depth = (float)(sum*3/ADBUFFLEN*33 - 8613)/1000;//单位cm  3米量程
		
	}
	else if(gLiquidAlarmInfoBuff.iRange == 5)
	{
			depth = (float)(sum*5/ADBUFFLEN*33 - 14355)/1000;//单位cm  5米量程
		
	}
	if(depth < 0)
	{
			depth = 0;
	}
	return depth;
}


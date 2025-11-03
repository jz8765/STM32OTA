/**********************************************************************	 
* 公司名称 : 深圳蜘蛛物联科技有限公司
* 模块名称 : STM32F103
* 系统主频 : 72 MHz
* 淘宝店铺 : 蜘蛛电子
* 淘宝网址 : http://zhizhudianzi.taobao.com
* 版权声明 : 版权所有 未经允许 禁止传播
***********************************************************************/

#include "med_ADS1220.h"						//ADS1220
#include <stdio.h>
/**********************************************************************
* 名称 : adc_Reset(void)
* 功能 : ADC 复位
* 输入 : 无
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_Reset(void)
{
	spi_cs_cfg(0);		Delay_us(3);			//CS = 0
	adc_Write_Byte(CMD_RESET);					//写入复位命令
	spi_cs_cfg(1);		Delay_us(3);			//CS = 1
}
/**********************************************************************
* 名称 : adc_Start(void)
* 功能 : ADC 启动转换
* 输入 : 无
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_Start(void)
{
	spi_cs_cfg(0);		Delay_us(3);			//CS = 0
	adc_Write_Byte(CMD_START);					//启动转换命令
	spi_cs_cfg(1);		Delay_us(3);			//CS = 1	
}
/**********************************************************************
* 名称 : adc_Read_Register(unsigned char Addr)
* 功能 : ADC 读单个寄存器函数
* 输入 : Addr -- 地址
* 输出 ：无
* 说明 : 无
***********************************************************************/
unsigned char adc_Read_Register(unsigned char Addr)
{
	unsigned char rData = 0x00;
	spi_cs_cfg(0);		Delay_us(3);			//CS = 0
	adc_Write_Byte(CMD_RREG | (Addr << 2));		//写入命令+地址
	rData = adc_Read_Byte();
	spi_cs_cfg(1);		Delay_us(3);			//CS = 1	
	return(rData);			
}
/**********************************************************************
* 名称 : adc_Write_Register(unsigned char Addr,unsigned char Data)
* 功能 : ADC 写单个寄存器函数
* 输入 : Addr -- 地址，Data -- 数据
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_Write_Register(unsigned char Addr,unsigned char Data)
{
	spi_cs_cfg(0);		Delay_us(3);				//CS = 0
	adc_Write_Byte(CMD_WREG | (Addr << 2));		//写入命令+地址
	adc_Write_Byte(Data); Delay_us(5);			//写入数据
	spi_cs_cfg(1);		Delay_us(3);				//CS = 1				
}
/**********************************************************************
* 名称 : adc_Write_Config_Register_0(unsigned char MUX,unsigned char GAIN,unsigned char PGA)
* 功能 : ADC 配置寄存器0
* 输入 : MUX -- 通道设置，GAIN -- 增益，PGA -- 运放设置 
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_Write_Config_Register_0(unsigned char MUX,unsigned char GAIN,unsigned char PGA)
{
	unsigned char REG_Value = 0x00;

	//1.数据处理
	if(MUX >= AIN0_AVSS && MUX <= AIN3_AVSS)	//这四种情况AINN = AVSS,强行禁用PGA
	{
		PGA = PGA_DISABLE;						//禁止	
	}

	if(PGA == PGA_DISABLE && GAIN > ADC_G004)	//禁用PGA的情况下只能使用1,2,4
	{
		GAIN = ADC_G001;						//强行修改为1	
	}
	
	//2.组合数据
	REG_Value = REG_Value | (MUX  << 4); 		//通道
   	REG_Value = REG_Value | (GAIN << 1);		//增益
	REG_Value = REG_Value | (PGA  << 0);		//运放

	//3.写入寄存器
	adc_Write_Register(0x00,REG_Value);			//写配置数据到寄存器
}
/**********************************************************************
* 名称 : adc_Write_Config_Register_1(unsigned char ADC_DR)
* 功能 : ADC 配置寄存器1
* 输入 : ADC_DR -- ADC速度
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_Write_Config_Register_1(unsigned char ADC_DR)
{
	unsigned char REG_Value = 0x00;

	//1.组合数据
	REG_Value = REG_Value | (ADC_DR  << 5);		//ADC速度
	REG_Value = REG_Value | (OP_MODE << 3);		//操作模式
	REG_Value = REG_Value | (CONVERSION_MODE << 2);	//转换模式
	REG_Value = REG_Value | (Temp_Sensor << 1);	//温度传感器
	REG_Value = REG_Value | (BCS_CONFIG << 0);	//电流源

	//2.写入寄存器
	adc_Write_Register(0x01,REG_Value);			//写配置数据到寄存器	
}
/**********************************************************************
* 名称 : adc_Write_Config_Register_2(unsigned char VERF,,unsigned char PSW)
* 功能 : ADC 配置寄存器2
* 输入 : VERF -- 参考电压,IDAC -- IDAC电流,PSW -- 开关
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_Write_Config_Register_2(unsigned char VERF,unsigned char IDAC,unsigned char PSW)
{
	unsigned char REG_Value = 0x00;
	//1.组合数据
	REG_Value = REG_Value | (VERF << 6);		//基准电压
	REG_Value = REG_Value | (ADC_FIR << 4);		//FIR滤波
	REG_Value = REG_Value | (PSW << 3);			//PSW开关
	REG_Value = REG_Value | (IDAC << 0);		//IDAC电流

	//2.写入寄存器
	adc_Write_Register(0x02,REG_Value);			//写配置数据到寄存器	
}
/**********************************************************************
* 名称 : adc_Write_Config_Register_3(unsigned char IDAC1,unsigned char IDAC2)
* 功能 : ADC 配置寄存器3
* 输入 : IDACn -- IDACn参数
* 输出 ：无
* 说明 : 无
***********************************************************************/
void adc_Write_Config_Register_3(unsigned char IDAC1,unsigned char IDAC2)
{
	unsigned char REG_Value = 0x00;
	//1.组合数据
	REG_Value = REG_Value | (IDAC1 << 5);		//IDAC1
	REG_Value = REG_Value | (IDAC2 << 2);		//IDAC2
	REG_Value = REG_Value | (DRDY_MODE << 1);	//DRDY模式

	//2.写入寄存器
	adc_Write_Register(0x03,REG_Value & 0xFE);	//写配置数据到寄存器(D0必须写0)		
}
/**********************************************************************
* 名称 : adc_Initl(void)
* 功能 : ADC 初始化
* 输入 : 无
* 输出 ：无
* 说明 : 1.如需测试官方典型应用电路，请务必先按官方手册修改电路
         2.修改程序时请仔细阅读相关寄存器的宏定义
***********************************************************************/
void adc_Initl(void)
{
	adc_io_Initl();								//端口初始化
	delay_ms(1);
	
	adc_Reset();								//复位ADC
	delay_ms(1);
	delay_ms(1);
	delay_ms(1);

	//1.K型热电偶测试参数配置(需修改电路！！！详见中文手册9.2.1 K型热电偶测量)
#ifdef APP_K_TYPE								
	
	adc_Write_Config_Register_0(AIN0_AIN1,ADC_G032,PGA_ENABLE);			//AINP = AIN0，AINN = AIN1，增益= 32，PGA 启用
	adc_Write_Config_Register_1(DR_20Hz);								//DR = 20SPS，正常模式，连续转换模式
	adc_Write_Config_Register_2(INT_2_048V,IDAC_SHUT,PSW_DISABLE);	  	//内部电压基准，同时抑制50Hz和60Hz
	adc_Write_Config_Register_3(IDAC1_SHUT,IDAC2_SHUT);	  				//未使用IDAC

#endif

	//2.RTD电阻测量参数配置(需修改电路！！！详见中文手册9.2.2 三线制RTD 测量)
#ifdef APP_RTD								

	adc_Write_Config_Register_0(AIN1_AIN0,ADC_G008,PGA_ENABLE);			//AINP = AIN1，AINN = AIN0，增益= 8，PGA 启用
	adc_Write_Config_Register_1(DR_20Hz);								//DR = 20SPS，正常模式，连续转换模式
	adc_Write_Config_Register_2(REFP_N0,IDAC_500ua,PSW_DISABLE);		//外部基准（REFP0、REFN0），
																		//同时抑制50Hz 和60Hz，IDAC = 500μA
	adc_Write_Config_Register_3(IDAC1_AIN2,IDAC2_AIN3);	  				//IDAC1 = AIN2，IDAC2 = AIN3

#endif

	//3.电阻桥式测量参数配置(需修改电路！！！详见中文手册9.2.2 电阻桥式测量)
#ifdef APP_BRIDGE1								

	adc_Write_Config_Register_0(AIN1_AIN2,ADC_G128,PGA_ENABLE);			//AINP = AIN1，AINN = AIN2，增益= 128，PGA 启用
	adc_Write_Config_Register_1(DR_20Hz);								//DR = 20SPS，正常模式，连续转换模式
	adc_Write_Config_Register_2(REFP_N1,IDAC_SHUT,PSW_ENABLE);	  		//外部基准（REFP1、REFN1），同时抑制50Hz 和60Hz，PSW = 1
	adc_Write_Config_Register_3(IDAC1_SHUT,IDAC2_SHUT);	  				//未使用IDAC

#endif

	//4.称重传感器测试程序
#ifdef APP_BRIDGE2								

	adc_Write_Config_Register_0(AIN0_AIN1,ADC_G128,PGA_DISABLE);			//AINP = AIN0，AINN = AIN1，增益= 128，PGA 关闭！！！
	adc_Write_Config_Register_1(DR_20Hz);								//DR = 20SPS，正常模式，连续转换模式
	adc_Write_Config_Register_2(INT_2_048V,IDAC_SHUT,PSW_DISABLE);	  	//内部2.048V基准，同时抑制50Hz 和60Hz，PSW = 0
	adc_Write_Config_Register_3(IDAC1_SHUT,IDAC2_SHUT);	  				//未使用IDAC

#endif

	//5.单端输入AIN0测试程序
#ifdef APP_SINGLEENDEDINPUT							
 
  	adc_Write_Config_Register_0(AIN0_AVSS,ADC_G001,PGA_DISABLE);			//AINP = AIN0，AINN = AIN1，增益= 1，PGA 关闭
	adc_Write_Config_Register_1(DR_20Hz);								//DR = 20SPS，正常模式，连续转换模式
	adc_Write_Config_Register_2(REFP_N0,IDAC_SHUT,PSW_DISABLE);		//外部基准（REFP0、REFN0），//同时抑制50Hz 和60Hz，IDAC = 500μA
	adc_Write_Config_Register_3(IDAC1_SHUT,IDAC2_SHUT);	  				//未使用IDAC

#endif

 	adc_Start();								//启动ADC转换	
}
/**********************************************************************
* 名称 : adc_Read_Data_Register(void)
* 功能 : ADC 转换结果读取函数
* 输入 : 无
* 输出 ：无
* 说明 : 无
***********************************************************************/
signed long int adc_Read_Data_Register(void)
{
	signed long int Data = 0x00;
	unsigned char x = 0x00;
	int iWaitCnt = 0;
	while(RDY != 0)
	{
		iWaitCnt++;							//DRDY = 0??
		delay_ms(10);
		if (iWaitCnt > 100)
		{
			printf("Error:ADS1220 Can not ready!!!!!!!!!!!!!!\r\n");
			break;
		}
	}
	
	spi_cs_cfg(0);		Delay_us(3);			//CS = 0
	for(x = 0;x < 3;x ++)
	{
		Data = (Data << 8) + adc_Read_Byte();	//连续读取3个Byte
	}
	spi_cs_cfg(1);		Delay_us(3);			//CS = 1		
	return(Data);	
}





//AD转换相关的宏定义
#define PGA          1.0                 // Programmable Gain = 1
#define VREF         5.0           // Internal reference of 2.048V
#define VFSR         VREF/PGA
#define FULL_SCALE   8388607.0

char OffsetVal[20] ; 
long double SumVal;


/**********************************************************************
* 名称 : convertToMilliV(int32_t i32data)
* 功能 : ADC值转电压值函数
* 输入 : ADC转换通道获取的数值
* 输出 ：电压值，单位mv
* 说明 : 无
***********************************************************************/
float convertToMilliV(int32_t i32data)   //ADC采集值转电压函数
{
    return (float)((i32data*VFSR*1000.0)/FULL_SCALE);
}

/**********************************************************************
* 名称 : adc_Sample(void)
* 功能 : ADC测试函数
* 输入 : 无
* 输出 ：无
* 说明 : 串口设置为115200波特率，字符显示！
***********************************************************************/
long double adc_Sample(void)
{
	signed long int s_Value = 0x00;
	
	//获取传感器返回的模拟电压值
	s_Value = adc_Read_Data_Register();	//获取ADC转换通道的值
	//printf("value:%ld\r\n",s_Value);
	SumVal = convertToMilliV(s_Value);
	//SumVal= (s_Value*5.0*1000.0)/8388607.0;
	//sprintf(OffsetVal,"%0.2f",SumVal);  //数字转字符串
	//printf("Voltage:%Lf\r\n",SumVal);
	return SumVal;
	
}


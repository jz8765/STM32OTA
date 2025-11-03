#ifndef  __MED_ADS1220_H__
#define  __MED_ADS1220_H__

#include "adc_spi.h"
/*****************************端口定义*********************************/
//1.端口定义

#define 	RDY		PCin(7)						//转换完成信号

/*****************************参数定义*********************************/ 
//1.命令定义

#define 	CMD_RESET			0x06			//复位器件
#define 	CMD_START			0x08			//启动或重启转换
#define 	CMD_SYNC			0x08			//同步
#define 	CMD_POWERDOWN		0x02			//进入掉电模式
#define 	CMD_RDATA			0x10			//通过命令读取数据					
#define 	CMD_RREG			0x20			//读取nn 寄存器(起始地址：rr)								   	
#define 	CMD_WREG			0x40			//写入nn 寄存器(起始地址：rr)	

//2.配置寄存器0参数定义

typedef enum
{
	AIN0_AIN1 = 0x00,							//默认设置
	AIN0_AIN2,
	AIN0_AIN3,
	AIN1_AIN2,
	AIN1_AIN3,
	AIN2_AIN3,
	AIN1_AIN0,
	AIN3_AIN2,
	AIN0_AVSS,
	AIN1_AVSS,
	AIN2_AVSS,
	AIN3_AVSS			
}ADC_MUX;	   								

//1.1100：(V(REFPx) – V(REFNx)) / 4 监视(旁路PGA)
//2.1101：(AVDD – AVSS) / 4 监视(旁路PGA)
//3.1110：AINP 和AINN 短接至(AVDD + AVSS) / 2
//4.1111：保留
//以上四种情况极少使用，因此，本程序中未定义，需用户根据需要自行增加！！！

typedef enum
{
	ADC_G001 = 0x00,							//默认设置
	ADC_G002,
	ADC_G004,
	ADC_G008,
	ADC_G016,
	ADC_G032,
	ADC_G064,
	ADC_G128
}ADC_GAIN;

#define 	PGA_ENABLE		0					//使能PGA
#define 	PGA_DISABLE		1					//禁用PGA

//3.配置寄存器1参数定义

#define 	N_MODE			0x00				//正常脉冲输出模式
#define 	D_MODE			0x01				//占空比模式
#define 	T_MODE			0x02				//Turbo 模式

#define		OP_MODE			N_MODE				//ADC操作模式	

typedef	enum		  							//正常模式下速度参数定义
{
	DR_20Hz	= 0x00,								//默认配置
	DR_45Hz,
	DR_90Hz,
	DR_175Hz,
	DR_330Hz,
	DR_600Hz,
	DR_1000Hz	
}ADC_DR;

#define 	S_MODE			0x00				//单次转换模式
#define 	C_MODE			0x01				//连续转换模式

#define 	CONVERSION_MODE	C_MODE				//转换模式

#define 	TS_DISABLE		0x00				//禁止温度传感器
#define 	TS_ENABLE		0x01				//使能温度传感器

#define 	Temp_Sensor		TS_DISABLE			//温度传感器设置

#define 	BCS_DISABLE		0x00				//关断电流源
#define 	BCS_ENABLE		0x01				//接通电流源

#define 	BCS_CONFIG		BCS_DISABLE			//烧毁电流源设置	

//4.配置寄存器2参数定义

typedef enum
{
	INT_2_048V = 0x00,							//内部2.048V基准(默认配置)
	REFP_N0,								 	//使用专用REFP0 和REFN0 输入选择的外部基准电压
	REFP_N1,								  	//使用AIN0/REFP1 和AIN3/REFN1 输入选择的外部基准电压
	AVDD									   	//用作基准的模拟电源(AVDD – AVSS)
}ADC_REF;

#define 	ADC_VREF		INT_2_048V			//本例程采用内部基准

typedef enum
{
	NO_50_60Hz = 0x00,							//无50Hz 或60Hz 抑制(默认设置)
	SIM_50_60Hz,  								//同时抑制50Hz 和60Hz
	ONLY_50Hz,									//只抑制50Hz
	ONLY_60Hz									//只抑制60Hz
}ADC_FILTER;

#define 	ADC_FIR			SIM_50_60Hz			//同时抑制50Hz 和60Hz

#define 	PSW_DISABLE		0x00				//开关始终处于断开状态(默认设置)
#define 	PSW_ENABLE		0x01				//开关会在发送START/SYNC 命令时自动闭	

#define 	PSW_CONFIG		PSW_DISABLE			//关闭PSW

typedef enum
{
	IDAC_SHUT = 0x00,							//关断(默认设置)
	IDAC_10ua,
	IDAC_50ua,
	IDAC_100ua,
	IDAC_250ua,
	IDAC_500ua,
	IDAC_1000ua,
	IDAC_1500ua
}ADC_IDAC;	
				  
//5.配置寄存器3参数定义

typedef enum									//IDAC1 路由配置
{
	IDAC1_SHUT = 0x00,							//已禁用(默认设置)
	IDAC1_AIN0_REFP1,							//IDAC1 已连接至AIN0/REFP1
	IDAC1_AIN1,									//已连接至AIN1
	IDAC1_AIN2,									//已连接至AIN2
	IDAC1_AIN3_REFN1,							//已连接至AIN3/REFN1
	IDAC1_REFP0,								//已连接至REFP0
	IDAC1_REFN0									//已连接至REFN0
}ADC_I1MUX;

typedef enum									//IDAC2 路由配置
{
	IDAC2_SHUT = 0x00,							//已禁用(默认设置)
	IDAC2_AIN0_REFP1,							//IDAC1 已连接至AIN0/REFP1
	IDAC2_AIN1,									//已连接至AIN1
	IDAC2_AIN2,									//已连接至AIN2
	IDAC2_AIN3_REFN1,							//已连接至AIN3/REFN1
	IDAC2_REFP0,								//已连接至REFP0
	IDAC2_REFN0									//已连接至REFN0
}ADC_I2MUX;

#define 	ONLY_RDY		0x00				//仅专用DRDY 引脚用于指示数据何时就绪(默认设置)
#define 	RDY_DOUT		0x01	   			//同时通过DOUT/DRDY 和DRDY 指示数据就绪

#define 	DRDY_MODE		ONLY_RDY			//仅输出RDY信号

//6.ADS1X20数据手册典型应用相关信息

//#define	APP_K_TYPE		0					    //K型热电偶应用
//#define 	APP_RTD			1					    //三线RTD测量
//#define 	APP_BRIDGE1		2  					//TI官方称重电桥应用
//#define 	APP_BRIDGE2		3  					//称重电桥测试(接称重传感器)
#define 	APP_SINGLEENDEDINPUT		4  	//单端输入AIN0测试程序(模拟信号输出接到ADS1220的AIN0口)

/*****************************接口函数*********************************/

void adc_Reset(void);							//复位ADC
void adc_Start(void);							//启动转换
unsigned char adc_Read_Register(unsigned char Addr);		//读寄存器函数
void adc_Write_Config_Register_0(unsigned char MUX,unsigned char GAIN,unsigned char PGA);	//写配置寄存器0
void adc_Write_Config_Register_1(unsigned char ADC_DR);										//写配置寄存器1
void adc_Write_Config_Register_2(unsigned char VERF,unsigned char IDAC,unsigned char PSW);	//写配置寄存器2
void adc_Write_Config_Register_3(unsigned char IDAC1,unsigned char IDAC2);					//写配置寄存器3
void adc_Initl(void);							//ADC初始化
signed long int adc_Read_Data_Register(void);	//ADC转换结果读取函数
long double adc_Sample(void);
#endif




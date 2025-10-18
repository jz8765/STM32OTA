#include "gpio.h"
#include "sys.h"

//LED 初始化PB4， PB4较为特殊，与PB口其它引脚的初始化方式不同
void GPIO_Config_InitPB4(void)
{
 GPIO_InitTypeDef  GPIO_InitStructure;
 RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	 //使能PB端口时钟使能
 GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;				 //PB4 端口配置
 GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; //推挽输出
 GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//IO口速度为50MHz
 GPIO_Init(GPIOB, &GPIO_InitStructure);					 //根据设定参数初始化GPIOB4
 //GPIO_ResetBits(GPIOB,GPIO_Pin_4);						  //PB4 输出低
 RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE ); //配置复用时钟
 GPIO_PinRemapConfig(GPIO_Remap_SWJ_NoJTRST, ENABLE); //全功能SW+JTAG，禁用JTRST，PB4可用
}

//配置PB的输出引脚
void GPIO_Config_InitPB(void)
{
	uint16_t pin = GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8|GPIO_Pin_9|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;
 GPIO_InitTypeDef  GPIO_InitStructure;
 RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);	 //使能PB端口时钟使能
 GPIO_InitStructure.GPIO_Pin = pin;				 //PB5 端口配置
 GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; //推挽输出
 GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	//IO口速度为50MHz
 GPIO_Init(GPIOB, &GPIO_InitStructure);					 //根据设定参数初始化GPIOB4
 RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO, ENABLE ); //配置复用时钟
}

//配置PA的输入引脚
void GPIO_Config_InitPAInput(void)
{ 
 GPIO_InitTypeDef  GPIO_InitStructure;
	
 RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	  //使能PA端口时钟使能
 GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1|GPIO_Pin_0|GPIO_Pin_5|GPIO_Pin_6;				 				//PA输入端口配置
 GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; 						//上拉输入，按键按下是低电平，所以需要一个上拉稳定I/O读取
 GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;				//IO口速度为50MHz
 GPIO_Init(GPIOA, &GPIO_InitStructure);					 					//根据设定参数初始化GPIOA1

}
//读取三个输入引脚的状态
uint8_t ReadPA1(void)
{
	return GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_1);
}

uint8_t ReadPA0(void)
{
	return GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_0);
}

uint8_t ReadPA5(void)
{
	return GPIO_ReadInputDataBit(GPIOA,GPIO_Pin_5);
}

//配置PA的输出引脚
void GPIO_Config_InitPAOutput(void)
{ 
 GPIO_InitTypeDef  GPIO_InitStructure;
	
 RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	  //使能PA端口时钟使能
 GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8|GPIO_Pin_11|GPIO_Pin_12;				 				//PA输出端口配置
 GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 						//上拉输入，按键按下是低电平，所以需要一个上拉稳定I/O读取
 GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;				//IO口速度为50MHz
 GPIO_Init(GPIOA, &GPIO_InitStructure);					 					//根据设定参数初始化GPIOA1

}


//配置PC的输出引脚
void GPIO_Config_InitPCOutput(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);	  //使能PC端口时钟使能
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_13;				 				//PC输出端口配置
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; 						//上拉输入，按键按下是低电平，所以需要一个上拉稳定I/O读取
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;				//IO口速度为50MHz
  GPIO_Init(GPIOC, &GPIO_InitStructure);					 					//根据设定参数初始化GPIOA1
}

//配置PC的输入引脚
void GPIO_Config_InitPCInput(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);	  //使能PC端口时钟使能
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3;				 				//PC输出端口配置
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU; 						//上拉输入，按键按下是低电平，所以需要一个上拉稳定I/O读取
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;				//IO口速度为50MHz
  GPIO_Init(GPIOC, &GPIO_InitStructure);					 					//根据设定参数初始化GPIOA1
}

uint8_t ReadPC3(void)
{
	return GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_3);
}
/*****************************************************************************
  文件: main.c
  作者: Zhengyu https://gzwelink.taobao.com
  版本: V1.0.0
  时间: 20200401
	平台:MINI-STM32F103RCT6

*******************************************************************************/
#include "delay.h"
#include "sys.h"
#include "string.h"
#include "stdio.h"
#include "stdarg.h"

volatile uint8_t UartRxData;
uint8_t Uart3Txbuf[512]={1,2,3,4,5,6,7,8,9,10};//发送缓冲
uint8_t Uart3Rxbuf[512],Uart3IntRxbuf[512];//接收缓冲
uint16_t Uart3RxIndex=0,Uart3RxFlag,Uart3RxLen=0,Uart3RxTimer,Uart3RxOKFlag,Uart3IntRxLen;

//串口清除
uint8_t Uart3Recv_Clear(void)
{
	Uart3RxOKFlag=0;
	Uart3RxLen=0;
	Uart3IntRxLen=0;
	Uart3RxIndex=0;
	return 1;
}

//接收标志函数，返回0说明没收据接收，返回1说明有数据收到
uint8_t Uart3_RecvFlag(void)
{
		if(Uart3RxOKFlag==0x55)
		{
			Uart3RxOKFlag=0;
			Uart3RxLen=Uart3IntRxLen;
			memcpy(Uart3Rxbuf,Uart3IntRxbuf,Uart3IntRxLen);//把缓冲区的数据，放入需要解析的数组
			Uart3IntRxLen=0;
			return 1;
		}
		return 0;
}
//串口3在1字节接收完成回调函数，中断服务程序USART3_IRQHandler
void HAL_UART3_RxCpltCallback(void)
{
	

		Uart3RxFlag=0x55;//接收标志置位
		Uart3IntRxbuf[Uart3RxIndex]= USART_ReceiveData(USART3);//数据写入缓冲区
		Uart3RxIndex++;//记载数目加1
		if(Uart3RxIndex>=512)//缓冲区是512字节，如果存满，归零
		{
			Uart3RxIndex=0;
		}
		  USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);//接收中断打开
}

//1ms调用一次，用来判断是否收完一帧
void UART3_RecvDealwith(void)
{
	if(Uart3RxFlag==0x55)
	{
		if(Uart3IntRxLen<Uart3RxIndex)//UartIntRxLen小于UartRxIndex，说明有收到新的数据，把接收长度增加
		{
		Uart3IntRxLen=Uart3RxIndex;
		}else
		{
			Uart3RxTimer++;
			if(Uart3RxTimer>=50)//50ms,等待，没收到新数据，说明已经收完一帧
			{
				Uart3RxTimer=0;
				Uart3RxFlag=0;
				Uart3RxOKFlag=0x55;
				Uart3RxIndex=0;
			}
		}
	}
}

//USART3管脚初始化
void USART3_GPIO_Config_Init(void)
{
 
	GPIO_InitTypeDef GPIO_InitStructure;
  /* Configure USART3 Rx as input floating */
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOC, &GPIO_InitStructure);
  
  /* Configure USART3 Tx as alternate function push-pull */
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
  GPIO_Init(GPIOC, &GPIO_InitStructure);

	GPIO_PinRemapConfig(GPIO_PartialRemap_USART3, ENABLE); //PC10,PC11作为串口，需要重映射

}

void USART3_RCC_Configuration(void)
{
  /* Enable GPIO clock */
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);
  /* Enable USART3 Clock */
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);  
}

void USART3_Config_Init(void)
{
	USART_InitTypeDef USART_InitStructure;
	
  USART_InitStructure.USART_BaudRate = 9600;
  USART_InitStructure.USART_WordLength = USART_WordLength_8b;
  USART_InitStructure.USART_StopBits = USART_StopBits_1;
  USART_InitStructure.USART_Parity = USART_Parity_No;
  USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
  USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
  USART_Init(USART3, &USART_InitStructure);
  /* Enable USARTy Receive  interrupts */
  USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
  /* Enable the USART3 */
  USART_Cmd(USART3, ENABLE);
}

void USART3_NVIC_Configuration(void)
{
  NVIC_InitTypeDef NVIC_InitStructure;

  /* Configure the NVIC Preemption Priority Bits */  
  NVIC_PriorityGroupConfig(NVIC_PriorityGroup_0);
  
  /* Enable the USART1 Interrupt */
  NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);

}

void usart3_init()
{
	USART3_RCC_Configuration();//USART3时钟使能，GPIO时钟使能
	USART3_NVIC_Configuration();//中断接收使能
	USART3_GPIO_Config_Init();	//USART3管脚PC10,PC11初始化
	USART3_Config_Init();//USART3配置，波特率9600，8位数据，1位停止位，无校验
}

//以下是USART1相关的代码
uint16_t g_uart1_recv_len = 0;

#if 1  
#pragma import(__use_no_semihosting)               
//标准库需要的支持函数
struct __FILE   
{   
    int handle;   
    /* Whatever you require here. If the only file you are using is */   
    /* standard output using printf() for debugging, no file handling */   
    /* is required. */   
};   
/* FILE is typedef’ d in stdio.h. */   
FILE __stdout;
//定义_sys_exit()以避免使用半主机模式 
void _sys_exit(int x)   
{   
    x = x;   
}   
//重定向fputc函数  
//printf的输出，指向fputc，由fputc输出到串口  
//这里使用串口1(USART1)输出printf信息  
int fputc(int ch, FILE *f)  
{        
    while((USART1->SR&0X40)==0);//循环发送,直到发送完毕   
    USART1->DR = (u8) ch; 
    return ch;  
}  
#endif
 


//串口1在1字节接收完成回调函数，中断服务程序USART1_IRQHandler
void HAL_UART1_RxCpltCallback(void)
{
		//buff = USART_ReceiveData(USART1);//数据写入缓冲区
		g_uart1_recv_len ++;
		if(g_uart1_recv_len>=512)//缓冲区是512字节，如果存满，归零
		{
			g_uart1_recv_len=0;
		}
		USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//接收中断打开
}

void uart1_init(u32 bound){
  //GPIO端口设置（初始化）
  GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	 
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1|RCC_APB2Periph_GPIOA, ENABLE);	
	//使能USART1，GPIOA时钟
  
	//USART1_TX   GPIOA.9
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; //PA.9
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;	//复用推挽输出
  GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.9
   
  //USART1_RX	  GPIOA.10初始化
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;//PA10
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//浮空输入
  GPIO_Init(GPIOA, &GPIO_InitStructure);//初始化GPIOA.10  
 
  //Usart1 NVIC 配置
	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=3 ;//抢占优先级3
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 3;		//子优先级3
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器
  
  //USART 初始化设置
	USART_InitStructure.USART_BaudRate = bound;//串口波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;//字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;//一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;//无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;//无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;	//收发模式
 
  USART_Init(USART1, &USART_InitStructure); //初始化串口1
  USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);//开启串口接受中断
  USART_Cmd(USART1, ENABLE);                    //使能串口1 
}

//以下是uart2相关代码
uint16_t g_uart2_recv_len = 0;

//串口2在1字节接收完成回调函数，中断服务程序USART2_IRQHandler
void HAL_UART2_RxCpltCallback(void)
{
		g_uart2_recv_len ++;
	//buff = USART_ReceiveData(USART2);//数据写入缓冲区
		if(g_uart2_recv_len>=512)//缓冲区是512字节，如果存满，归零
		{
			g_uart2_recv_len=0;
		}
		USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);//接收中断打开
}

void uart2_init(u32 baud){
  		// 定义GPIO初始化结构体，用于配置GPIO
	GPIO_InitTypeDef gpio_initstruct;

	// 定义USART初始化结构体，用于配置USART
	USART_InitTypeDef usart_initstruct;

	// 定义NVIC（嵌套向量中断控制器）初始化结构体，用于配置中断
	NVIC_InitTypeDef nvic_initstruct;

	// 启用GPIOA的时钟，GPIOA位于APB2总线上
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

	// 启用USART2的时钟，USART2位于APB1总线上
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

	// 设置GPIOA的第2脚（PA2）为串口2的发送引脚（TXD）
	gpio_initstruct.GPIO_Mode = GPIO_Mode_AF_PP;      // 设置为复用推挽输出模式
	gpio_initstruct.GPIO_Pin = GPIO_Pin_2;            // 指定为第2脚
	gpio_initstruct.GPIO_Speed = GPIO_Speed_50MHz;    // 设置速度为50MHz
	GPIO_Init(GPIOA, &gpio_initstruct);               // 应用设置

	// 设置GPIOA的第3脚（PA3）为串口2的接收引脚（RXD）
	gpio_initstruct.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 设置为浮空输入模式
	gpio_initstruct.GPIO_Pin = GPIO_Pin_3;             // 指定为第3脚
	gpio_initstruct.GPIO_Speed = GPIO_Speed_50MHz;     // 速度同样设置为50MHz
	GPIO_Init(GPIOA, &gpio_initstruct);                // 应用设置

	// 配置USART2
	usart_initstruct.USART_BaudRate = baud;                     // 设置波特率
	usart_initstruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件流控
	usart_initstruct.USART_Mode = USART_Mode_Rx | USART_Mode_Tx; // 同时启用接收和发送
	usart_initstruct.USART_Parity = USART_Parity_No;             // 无校验位
	usart_initstruct.USART_StopBits = USART_StopBits_1;          // 1位停止位
	usart_initstruct.USART_WordLength = USART_WordLength_8b;     // 数据位数为8位
	USART_Init(USART2, &usart_initstruct);                       // 应用USART设置

	// 使能USART2
	USART_Cmd(USART2, ENABLE);

	// 使能USART2接收中断
	USART_ITConfig(USART2, USART_IT_RXNE, ENABLE); // USART_IT_RXNE中断在接收到数据时触发

	// 配置USART2中断
	nvic_initstruct.NVIC_IRQChannel = USART2_IRQn;              // 指定中断通道为USART2
	nvic_initstruct.NVIC_IRQChannelCmd = ENABLE;                // 启用该中断通道
	nvic_initstruct.NVIC_IRQChannelPreemptionPriority = 0;      // 设置抢占优先级
	nvic_initstruct.NVIC_IRQChannelSubPriority = 0;             // 设置子优先级
	NVIC_Init(&nvic_initstruct);        
}

//主函数，采用外部8M晶振，72M系统主频，可以在void SetSysClock(void)函数中选择主频率设置
int main(void)
 {	
	int i;
	 char temp[24];
	delay_init();	    	//延时函数初始化,通过Systick中断实现1ms延时功能  
	usart3_init();
	uart1_init(9600);
	uart2_init(9600);
	
	
	 
	while(1)
	{
		if(Uart3_RecvFlag()==1)//如果接收到串口数据
		{
			 for(i=0;i<Uart3RxLen;i++)
				{
					USART_SendData(USART3, Uart3Rxbuf[i]);//发送数据
					
					while (RESET == USART_GetFlagStatus(USART3, USART_FLAG_TC));//发送完成判断
				}
		}
		printf("hello %d,%d\n",g_uart1_recv_len, g_uart2_recv_len);
		memset(temp,0,sizeof(temp));
		sprintf(temp,"uart2 recvlen:%d\n",g_uart2_recv_len);
		for(i=0; i< strlen(temp); i++)
		{
			USART_SendData(USART2,temp[i]);
			while (RESET == USART_GetFlagStatus(USART2, USART_FLAG_TC));//发送完成判断
		}
		delay_ms(1000);//等待100ms
	}
 }


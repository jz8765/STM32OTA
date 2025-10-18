/**
  ******************************************************************************
  * @file    GPIO/IOToggle/stm32f10x_it.c 
  * @author  MCD Application Team
  * @version V3.5.0
  * @date    08-April-2011
  * @brief   Main Interrupt Service Routines.
  *          This file provides template for all exceptions handler and peripherals
  *          interrupt service routine.
  ******************************************************************************
  * @attention
  *
  * THE PRESENT FIRMWARE WHICH IS FOR GUIDANCE ONLY AIMS AT PROVIDING CUSTOMERS
  * WITH CODING INFORMATION REGARDING THEIR PRODUCTS IN ORDER FOR THEM TO SAVE
  * TIME. AS A RESULT, STMICROELECTRONICS SHALL NOT BE HELD LIABLE FOR ANY
  * DIRECT, INDIRECT OR CONSEQUENTIAL DAMAGES WITH RESPECT TO ANY CLAIMS ARISING
  * FROM THE CONTENT OF SUCH FIRMWARE AND/OR THE USE MADE BY CUSTOMERS OF THE
  * CODING INFORMATION CONTAINED HEREIN IN CONNECTION WITH THEIR PRODUCTS.
  *
  * <h2><center>&copy; COPYRIGHT 2011 STMicroelectronics</center></h2>
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "stm32f10x_it.h" 

extern void TimingDelay_Decrement(void);//Systick 时间计数，1ms调用一次
extern void UART3_RecvDealwith(void);
extern void UART1_RecvDealwith(void);
extern void HAL_UART3_RxCpltCallback(void);
extern void HAL_UART1_RxCpltCallback(void);
extern void HAL_UART2_RxCpltCallback(void);

 
void NMI_Handler(void)
{
}
 
void HardFault_Handler(void)
{
  /* Go to infinite loop when Hard Fault exception occurs */
  while (1)
  {
  }
}
 
void MemManage_Handler(void)
{
  /* Go to infinite loop when Memory Manage exception occurs */
  while (1)
  {
  }
}

 
void BusFault_Handler(void)
{
  /* Go to infinite loop when Bus Fault exception occurs */
  while (1)
  {
  }
}
 
void UsageFault_Handler(void)
{
  /* Go to infinite loop when Usage Fault exception occurs */
  while (1)
  {
  }
}
 
void DebugMon_Handler(void)
{
}

/*void SVC_Handler(void)
{
}
 
 
void PendSV_Handler(void)
{
}
 
void SysTick_Handler(void)
{
	TimingDelay_Decrement();
	UART3_RecvDealwith();//1ms调用查询一次是否有新数据
	UART1_RecvDealwith();
}
*/
void USART3_IRQHandler(void)
{
  if(USART_GetITStatus(USART3, USART_IT_RXNE) != RESET)//判断是否中断接收
  {
		USART_ClearITPendingBit(USART3,USART_IT_RXNE);//清除标志
		HAL_UART3_RxCpltCallback();//处理接收数据
  }
}

void USART1_IRQHandler(void)
{
  if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)//判断是否中断接收
  {
		USART_ClearITPendingBit(USART1,USART_IT_RXNE);//清除标志
		HAL_UART1_RxCpltCallback();//处理接收数据
  }
}

void USART2_IRQHandler(void)
{
  if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)//判断是否中断接收
  {
		USART_ClearITPendingBit(USART2,USART_IT_RXNE);//清除标志
		HAL_UART2_RxCpltCallback();//处理接收数据
  }
}


/******************************************************************************/
/*                 STM32F10x Peripherals Interrupt Handlers                   */
/*  Add here the Interrupt Handler for the used peripheral(s) (PPP), for the  */
/*  available peripheral interrupt handler's name please refer to the startup */
/*  file (startup_stm32f10x_xx.s).                                            */
/******************************************************************************/

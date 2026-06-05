/*
**----------------------------------ļϢ------------------------------------
** ļ: NVIC.c
** Ա: 
** : 2021-6-21
** ĵ:
**
**----------------------------------汾Ϣ------------------------------------
** 汾: V0.1
** 汾˵: ʼ汾
**
**------------------------------------------------------------------------------
*/

#include "NVIC.H"
#include "usart.h"
#include "adc.h"
#include "dma.h"
#include "GPIO.h"
#include "delay.h"
#include "power.h"
extern QueueHandle_t Queuehandler_USART;
extern queue_data Queue_Uart3Buff; // uart3ջ
extern queue_data Queue_USART; // uartջ
queue_data Queue_Uart3Buff;

/*-------------------- 串口中断接收备份区 BEGIN --------------------*/
uint8_t USART3_ISR_RX_BUFF[4][USART_REC_IDLE_LEN];
uint8_t USART3_ISR_RX_INDEX = 0;
/*-------------------- 串口中断接收备份区 END --------------------*/
// о
void NVIC_init_all()
{
	NVIC_InitTypeDef NVIC_InitStructure;			// ṹ
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); // ȼ

	//////////////////////////////////////////////////////////////////////////////////////////
	/****************************-DMAжϳʼ*****************************************/

//	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;		  //	жԴUSART1_RX
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7; // ռȼ
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // ȼ
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQͨʹ
//	NVIC_Init(&NVIC_InitStructure);							  // ָĲʼVICĴ

	// NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;				//	жԴUSART2_RX
	// NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;//ռȼ
	// NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		//ȼ
	// NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQͨʹ
	// NVIC_Init(&NVIC_InitStructure);	//ָĲʼVICĴ

	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;		  //	жԴUSART3_RX
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7; // ռȼ
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // ȼ
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQͨʹ
	NVIC_Init(&NVIC_InitStructure);							  // ָĲʼVICĴ

	// Usart1_TX NVIC 
//	NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel4_IRQn;  //	жԴUSART1_TXͨDMA1ch4
//	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7; // ռȼ
//	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // ȼ
//	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQͨʹ
//	NVIC_Init(&NVIC_InitStructure);							  // ָĲʼVICĴ

	// //Usart2_TX NVIC 
	// NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel7_IRQn;				//	жԴUSART2_TXͨDMA1ch7
	// NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=2 ;//ռȼ
	// NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//ȼ
	// NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQͨʹ
	// NVIC_Init(&NVIC_InitStructure);	//ָĲʼVICĴ

	// Usart3_TX NVIC 
	NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel2_IRQn;  //	жԴUSART3_RXͨDMA1ch3
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 9; // ռȼ
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // ȼ
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQͨʹ
	NVIC_Init(&NVIC_InitStructure);							  // ָĲʼVICĴ

	// ADC1 NVIC 
	NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel1_IRQn;  //	жԴADC1ͨDMA1ch1
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7; // ռȼ
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // ȼ
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQͨʹ
	NVIC_Init(&NVIC_InitStructure);							  // ָĲʼVICĴ

	NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;			   // TIM4ж
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5; // ռȼ3
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		   // ȼ1
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			   // IRQͨʹ
	NVIC_Init(&NVIC_InitStructure);							   // ʼNVICĴ



	//
	///**************************ʱжϳʼ-END***************************************/
}

/**********************************жϷ*******************************************/

// ʱ4жϷ
void TIM4_IRQHandler(void) // TIM4ж
{
	if (TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET) // TIM4жϷ
	{
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update); // TIMxжϱ־
        #if configGENERATE_RUN_TIME_STATS 
		FreeRTOSRunTimeTicks++;
        #endif
	}
}

// ʱ3жϷ
void TIM3_IRQHandler(void) // TIM1ж
{
	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) // TIM3жϷ
	{
		TIM_ClearITPendingBit(TIM3, TIM_IT_Update); // TIMxжϱ־
	}
}

// ʱ2жϷ
void TIM2_IRQHandler(void) // TIM2ж
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET) // TIM2жϷ
	{
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update); // TIMxжϱ־
	}
}
// DMA1ch1жϷADCɼ
void DMA1_Channel1_IRQHandler(void) // DMA1ͨ1ж,ADC
{
	if (DMA_GetFlagStatus(DMA1_FLAG_TC1) != RESET) // DMA1жϷ
	{
		DMA_ClearFlag(DMA1_FLAG_GL1); // DMA1жϱ־
		// ADC_Cmd(ADC1, DISABLE);															//ʧָADC1
		// DMA_Cmd(DMA1_Channel1, DISABLE);									//DMA_Mode_NormalʱҪʧDMA,ݳȡٴ
		// DMA_SetCurrDataCounter (DMA1_Channel1,N*M );			//DMA_Mode_NormalʱҪʧDMA,ݳȡٴ
	}
}
// DMA1ch4жϷUSART1_TX
void DMA1_Channel4_IRQHandler(void) // DMA1ͨ4ж,USART1_TX
{
	if (DMA_GetFlagStatus(DMA1_FLAG_TC4) != RESET) // DMA1жϷ
	{
		DMA_ClearFlag(DMA1_FLAG_GL4);	 // DMA1жϱ־
		DMA_Cmd(DMA1_Channel4, DISABLE); // DMA_Mode_NormalʱҪʧDMA,ݳȡٴ
		// DMA_SetCurrDataCounter (DMA1_Channel4,USART_TX_LEN);//DMA_Mode_NormalʱҪʧDMA,ݳȡٴ
	}
}

// DMA1ch7жϷUSART2_TX
// void DMA1_Channel7_IRQHandler(void)   //DMA1ͨ7ж,USART2_TX
//{
//	if (DMA_GetFlagStatus(DMA1_FLAG_TC7) != RESET)  //DMA1жϷ
//		{
//			DMA_ClearFlag(DMA1_FLAG_GL7);  //DMA1жϱ־
//			DMA_Cmd(DMA1_Channel7, DISABLE);										//DMA_Mode_NormalʱҪʧDMA,ݳȡٴ
//			//DMA_SetCurrDataCounter (DMA1_Channel7,USART2_TX_LEN);//DMA_Mode_NormalʱҪʧDMA,ݳȡٴ
//
//		}
// }

// DMA1ch2жϷUSART3_TX
void DMA1_Channel2_IRQHandler(void) // DMA1ͨ4ж,USART3_TX
{
	if (DMA_GetFlagStatus(DMA1_FLAG_TC2) != RESET) // DMA1жϷ
	{
		DMA_ClearFlag(DMA1_FLAG_GL2);	 // DMA1жϱ־
		DMA_Cmd(DMA1_Channel2, DISABLE); // DMA_Mode_NormalʱҪʧDMA,ݳȡٴ
		// DMA_SetCurrDataCounter (DMA1_Channel2,USART_TX_LEN);//DMA_Mode_NormalʱҪʧDMA,ݳȡٴ
	}
}

//void USART1_IRQHandler(void) // 1жϷ
//{
//	__IO u16 Res;
//	uint16_t len;
//	BaseType_t xHPTW=pdFALSE;
//	if (USART_GetITStatus(USART1, USART_IT_IDLE) != RESET)
//	{
//		Res = USART1->SR;
//		Res = USART1->DR; // һΡSR  DR

//		len = USART_REC_IDLE_LEN - DMA_GetCurrDataCounter(DMA1_Channel5);

//		DMA_Cmd(DMA1_Channel5, DISABLE);
//		DMA_SetCurrDataCounter(DMA1_Channel5, USART_REC_IDLE_LEN);
//		DMA_Cmd(DMA1_Channel5, ENABLE);

//		Queue_Uart1Buff.buff_addr = &USART_RX_BUF[0];
//		Queue_Uart1Buff.buff_size = len;

//		//öзϢ
//		xQueueOverwriteFromISR(Queuehandler_Uart1Buff, &Queue_Uart1Buff, &xHPTW);
//		// Ҫͽл
//		portYIELD_FROM_ISR(xHPTW);
//	}
//}

void USART3_IRQHandler(void) // 串口3中断服务程序
{
	__IO u16 Res;
	uint16_t len;
	uint16_t i;
	BaseType_t xHPTW=pdFALSE;
	if (USART_GetITStatus(USART3, USART_IT_IDLE) != RESET)
	{
		Res = USART3->SR;
		Res = USART3->DR; // 必须读一次。先SR 再 DR

		len = USART_REC_IDLE_LEN - DMA_GetCurrDataCounter(DMA1_Channel3);

		DMA_Cmd(DMA1_Channel3, DISABLE);
		if (len > USART_REC_IDLE_LEN)
		{
			len = USART_REC_IDLE_LEN;
		}
		for (i = 0; i < len; i++)
		{
			USART3_ISR_RX_BUFF[USART3_ISR_RX_INDEX][i] = USART3_RX_BUF[i];
		}
		DMA_SetCurrDataCounter(DMA1_Channel3, USART_REC_IDLE_LEN);
		DMA_Cmd(DMA1_Channel3, ENABLE);

		Queue_Uart3Buff.buff_addr = &USART3_ISR_RX_BUFF[USART3_ISR_RX_INDEX][0];
		Queue_Uart3Buff.buff_size = len;
		USART3_ISR_RX_INDEX++;
		if (USART3_ISR_RX_INDEX >= 4)
		{
			USART3_ISR_RX_INDEX = 0;
		}
		
		//用队列发送消息，队列长度为4，防止主机连续快速发送时丢帧
		if (Queuehandler_USART != NULL && len > 0)
		{
			xQueueSendFromISR(Queuehandler_USART, &Queue_Uart3Buff, &xHPTW);
			// 如果需要就进行任务切换
			portYIELD_FROM_ISR(xHPTW);
		}
	}
}

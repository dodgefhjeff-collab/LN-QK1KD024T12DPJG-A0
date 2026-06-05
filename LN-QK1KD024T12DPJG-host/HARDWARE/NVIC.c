/*
**----------------------------------文件信息------------------------------------
** 文件名称: NVIC.c
** 创建人员: 胡兴明
** 创建日期: 2021-6-21
** 文档描述:
**
**----------------------------------版本信息------------------------------------
** 版本代号: V0.1
** 版本说明: 初始版本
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
extern QueueHandle_t Queuehandler_USART1;
extern QueueHandle_t Queuehandler_USART3;
extern queue_data Queue_USART1; // 设置uart1接收缓冲
extern queue_data Queue_USART3; // 设置uart3接收缓冲
queue_data Queue_Uart1Buff;
queue_data Queue_Uart3Buff;

/*-------------------- 串口中断接收备份区 BEGIN --------------------*/
uint8_t USART1_ISR_RX_BUFF[4][USART_REC_IDLE_LEN];
uint8_t USART3_ISR_RX_BUFF[4][USART_REC_IDLE_LEN];
uint8_t USART1_ISR_RX_INDEX = 0;
uint8_t USART3_ISR_RX_INDEX = 0;
/*-------------------- 串口中断接收备份区 END --------------------*/
// 队列句柄
void NVIC_init_all()
{
	NVIC_InitTypeDef NVIC_InitStructure;			// 定义结构体
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4); // 设置设置优先级分组

	//////////////////////////////////////////////////////////////////////////////////////////
	/****************************串口-DMA相关中断初始化*****************************************/

	NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;		  //	设置中断源，USART1_RX
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7; // 抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // 子优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);							  // 根据指定的参数初始化VIC寄存器

	// NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;				//	设置中断源，USART2_RX
	// NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0;//抢占优先级
	// NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		//子优先级
	// NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	// NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器

	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;		  //	设置中断源，USART3_RX
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7; // 抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // 子优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);							  // 根据指定的参数初始化VIC寄存器

	// Usart1_TX NVIC 配置
	NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel4_IRQn;  //	设置中断源，USART1_TX在通道DMA1ch4上
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 9; // 抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // 子优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);							  // 根据指定的参数初始化VIC寄存器

	// //Usart2_TX NVIC 配置
	// NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel7_IRQn;				//	设置中断源，USART2_TX在通道DMA1ch7上
	// NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=2 ;//抢占优先级
	// NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		//子优先级
	// NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			//IRQ通道使能
	// NVIC_Init(&NVIC_InitStructure);	//根据指定的参数初始化VIC寄存器

	// Usart3_TX NVIC 配置
	NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel2_IRQn;  //	设置中断源，USART3_TX在通道DMA1ch2上
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 9; // 抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // 子优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);							  // 根据指定的参数初始化VIC寄存器

	// ADC1 NVIC 配置
	NVIC_InitStructure.NVIC_IRQChannel = DMA1_Channel1_IRQn;  //	设置中断源，ADC1在通道DMA1ch1上
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 7; // 抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;		  // 子优先级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);							  // 根据指定的参数初始化VIC寄存器

	NVIC_InitStructure.NVIC_IRQChannel = TIM4_IRQn;			   // TIM4中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5; // 先占优先级3级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;		   // 从优先级1级
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			   // IRQ通道被使能
	NVIC_Init(&NVIC_InitStructure);							   // 初始化NVIC寄存器



	//
	///**************************定时器相关中断初始化-END***************************************/
}

/**********************************中断服务函数*******************************************/

// 定时器4中断服务程序
void TIM4_IRQHandler(void) // TIM4中断
{
	if (TIM_GetITStatus(TIM4, TIM_IT_Update) != RESET) // 检查TIM4更新中断发生与否
	{
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update); // 清除TIMx更新中断标志
        #if configGENERATE_RUN_TIME_STATS 
		FreeRTOSRunTimeTicks++;
        #endif
	}
}

// 定时器3中断服务程序
void TIM3_IRQHandler(void) // TIM1中断
{
	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) // 检查TIM3更新中断发生与否
	{
		TIM_ClearITPendingBit(TIM3, TIM_IT_Update); // 清除TIMx更新中断标志
	}
}

// 定时器2中断服务程序
void TIM2_IRQHandler(void) // TIM2中断
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET) // 检查TIM2更新中断发生与否
	{
		TIM_ClearITPendingBit(TIM2, TIM_IT_Update); // 清除TIMx更新中断标志
	}
}
// DMA1ch1中断服务程序，作用于ADC采集
void DMA1_Channel1_IRQHandler(void) // DMA1通道1中断,ADC
{
	if (DMA_GetFlagStatus(DMA1_FLAG_TC1) != RESET) // 检查DMA1更新中断发生与否
	{
		DMA_ClearFlag(DMA1_FLAG_GL1); // 清除DMA1更新中断标志
		// ADC_Cmd(ADC1, DISABLE);													//失能指定的ADC1
		// DMA_Cmd(DMA1_Channel1, DISABLE);									//工作在DMA_Mode_Normal时，需要先失能DMA,再设置数据长度。方能再次启动
		// DMA_SetCurrDataCounter (DMA1_Channel1,N*M );			//工作在DMA_Mode_Normal时，需要先失能DMA,再设置数据长度。方能再次启动
	}
}
// DMA1ch4中断服务程序，作用于USART1_TX
void DMA1_Channel4_IRQHandler(void) // DMA1通道4中断,USART1_TX
{
	if (DMA_GetFlagStatus(DMA1_FLAG_TC4) != RESET) // 检查DMA1更新中断发生与否
	{
		DMA_ClearFlag(DMA1_FLAG_GL4);	 // 清除DMA1更新中断标志
		DMA_Cmd(DMA1_Channel4, DISABLE); // 工作在DMA_Mode_Normal时，需要先失能DMA,再设置数据长度。方能再次启动
		// DMA_SetCurrDataCounter (DMA1_Channel4,USART_TX_LEN);//工作在DMA_Mode_Normal时，需要先失能DMA,再设置数据长度。方能再次启动
	}
}

// DMA1ch7中断服务程序，作用于USART2_TX
// void DMA1_Channel7_IRQHandler(void)   //DMA1通道7中断,USART2_TX
//{
//	if (DMA_GetFlagStatus(DMA1_FLAG_TC7) != RESET)  //检查DMA1更新中断发生与否
//		{
//			DMA_ClearFlag(DMA1_FLAG_GL7);  //清除DMA1更新中断标志
//			DMA_Cmd(DMA1_Channel7, DISABLE);										//工作在DMA_Mode_Normal时，需要先失能DMA,再设置数据长度。方能再次启动
//			//DMA_SetCurrDataCounter (DMA1_Channel7,USART2_TX_LEN);//工作在DMA_Mode_Normal时，需要先失能DMA,再设置数据长度。方能再次启动
//
//		}
// }

// DMA1ch2中断服务程序，作用于USART3_TX
void DMA1_Channel2_IRQHandler(void) // DMA1通道4中断,USART3_TX
{
	if (DMA_GetFlagStatus(DMA1_FLAG_TC2) != RESET) // 检查DMA1更新中断发生与否
	{
		DMA_ClearFlag(DMA1_FLAG_GL2);	 // 清除DMA1更新中断标志
		DMA_Cmd(DMA1_Channel2, DISABLE); // 工作在DMA_Mode_Normal时，需要先失能DMA,再设置数据长度。方能再次启动
		// DMA_SetCurrDataCounter (DMA1_Channel2,USART_TX_LEN);//工作在DMA_Mode_Normal时，需要先失能DMA,再设置数据长度。方能再次启动
	}
}

void USART1_IRQHandler(void) // 串口1中断服务程序，上位机通讯
{
	__IO u16 Res;
	uint16_t len;
	uint16_t i;
	BaseType_t xHPTW=pdFALSE;
	if (USART_GetITStatus(USART1, USART_IT_IDLE) != RESET)
	{
		Res = USART1->SR;
		Res = USART1->DR; // 必须读一次。先SR 再 DR

		len = USART_REC_IDLE_LEN - DMA_GetCurrDataCounter(DMA1_Channel5);

		DMA_Cmd(DMA1_Channel5, DISABLE);
		if (len > USART_REC_IDLE_LEN)
		{
			len = USART_REC_IDLE_LEN;
		}
		for (i = 0; i < len; i++)
		{
			USART1_ISR_RX_BUFF[USART1_ISR_RX_INDEX][i] = USART_RX_BUF[i];
		}
		DMA_SetCurrDataCounter(DMA1_Channel5, USART_REC_IDLE_LEN);
		DMA_Cmd(DMA1_Channel5, ENABLE);

		Queue_Uart1Buff.buff_addr = &USART1_ISR_RX_BUFF[USART1_ISR_RX_INDEX][0];
		Queue_Uart1Buff.buff_size = len;
		USART1_ISR_RX_INDEX++;
		if (USART1_ISR_RX_INDEX >= 4)
		{
			USART1_ISR_RX_INDEX = 0;
		}

		//用队列发送消息，队列长度为4，防止上位机连续快速发送时丢帧
		if (Queuehandler_USART1 != NULL && len > 0)
		{
			xQueueSendFromISR(Queuehandler_USART1, &Queue_Uart1Buff, &xHPTW);
			// 如果需要就进行任务切换
			portYIELD_FROM_ISR(xHPTW);
		}
	}
}

void USART3_IRQHandler(void) // 串口3中断服务程序，从单片机通讯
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
		
		//用队列发送消息，队列长度为4，防止从机连续上传时丢帧
		if (Queuehandler_USART3 != NULL && len > 0)
		{
			xQueueSendFromISR(Queuehandler_USART3, &Queue_Uart3Buff, &xHPTW);
			// 如果需要就进行任务切换
			portYIELD_FROM_ISR(xHPTW);
		}
	}
}

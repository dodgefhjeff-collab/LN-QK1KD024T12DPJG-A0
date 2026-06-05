/*
**----------------------------------文件信息------------------------------------
** 文件名称: DMA.c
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
#include "dma.h"
#include "adc.h"
#include "usart.h"	
void MYDMA_Config()
{
	DMA_InitTypeDef DMA_InitStructure;									//定义DMA结构体
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1, ENABLE);	//使能DMA传输
/**********************************************************************************/	
/*                              串口接收 相关DMA配置                                  */
/**********************************************************************************/		
 	

//   DMA_DeInit(DMA1_Channel6);   //将DMA的通道6寄存器重设为缺省值
// 	DMA_InitStructure.DMA_PeripheralBaseAddr =(u32)& USART2->DR ;  //DMA外设USART1数据寄存器基地址
// 	DMA_InitStructure.DMA_MemoryBaseAddr = (u32)& USART2_RX_BUF;  //DMA内存基地址
// 	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;  //数据传输方向，从外设发送到内存
// 	DMA_InitStructure.DMA_BufferSize =  USART_REC_IDLE_LEN;  //DMA通道的DMA缓存的大小
// 	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  //外设地址寄存器不变
// 	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;  //内存地址寄存器递增
// 	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;  //数据宽度为8位
// 	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; //数据宽度为8位
// 	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;  //DMA_Mode_Normal 工作在一次缓存模式，DMA_Mode_Circular循环
// 	DMA_InitStructure.DMA_Priority = DMA_Priority_Medium ; //DMA通道 x拥有中优先级 
// 	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;  //DMA通道x没有设置为内存到内存传输
// 	DMA_Init(DMA1_Channel6, &DMA_InitStructure);  
// 	DMA_ITConfig(DMA1_Channel6, DMA_IT_TC, DISABLE);		//使能中断，通道6、传输完成.
//   DMA_Cmd(DMA1_Channel6, ENABLE); //启动DMA通道
	
/******************************串口接收 相关DMA配置END**********************************/


/**********************************************************************************/	
/*                              串口发送 相关DMA配置                                  */
/**********************************************************************************/		
 	

	// DMA_DeInit(DMA1_Channel7);   //将DMA的通道7寄存器重设为缺省值
	// DMA_InitStructure.DMA_PeripheralBaseAddr =(u32)& USART2->DR;  //DMA外设USART1数据寄存器基地址
	// DMA_InitStructure.DMA_MemoryBaseAddr = (u32)& USART2_TX_BUF;  //DMA内存基地址
	// DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;  //数据传输方向，从内存发送到外设
	// DMA_InitStructure.DMA_BufferSize =  USART2_TX_LEN  ;  //DMA通道的DMA缓存的大小
	// DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  //外设地址寄存器不变
	// DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;  //内存地址寄存器递增
	// DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;  //数据宽度为8位
	// DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; //数据宽度为8位
	// DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;  //DMA_Mode_Normal 工作在一次缓存模式，DMA_Mode_Circular循环
	// DMA_InitStructure.DMA_Priority = DMA_Priority_Low ; //DMA通道 x拥有中优先级 
	// DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;  //DMA通道x没有设置为内存到内存传输
	// DMA_Init(DMA1_Channel7, &DMA_InitStructure);  
	// DMA_Cmd(DMA1_Channel7, DISABLE); //启动DMA通道，暂时关闭	
	// DMA_ITConfig(DMA1_Channel7, DMA_IT_TC, ENABLE);		//使能中断，通道4、传输完成.
/******************************串口发送 相关DMA配置 END*****************************/


/**********************************************************************************/	
/*                              ADC1 相关DMA配置                                  */
/**********************************************************************************/		
 	

    DMA_DeInit(DMA1_Channel1);                  //复位
    DMA_InitStructure.DMA_PeripheralBaseAddr=(u32)&ADC1->DR;  //外设地址，这里就是adc1的地址
    DMA_InitStructure.DMA_MemoryBaseAddr=(u32)&AD_Value;//存储器地址
    DMA_InitStructure.DMA_DIR=DMA_DIR_PeripheralSRC;//传输方向，外设-->内存

    DMA_InitStructure.DMA_BufferSize=M*N; //存储数据大小
    DMA_InitStructure.DMA_PeripheralInc=DMA_PeripheralInc_Disable;  //外设地址不增量
    DMA_InitStructure.DMA_MemoryInc=DMA_MemoryInc_Enable; //内存地址增量

    DMA_InitStructure.DMA_PeripheralDataSize=DMA_PeripheralDataSize_HalfWord;   //外设数据宽度，半字16位
    DMA_InitStructure.DMA_MemoryDataSize=DMA_MemoryDataSize_HalfWord; //外设与内存数据宽度应为一样
    DMA_InitStructure.DMA_Mode=DMA_Mode_Circular;//DMA_Mode_Normal 工作在一次缓存模式，DMA_Mode_Circular循环

    DMA_InitStructure.DMA_Priority=DMA_Priority_High; //通道优先级为高
    DMA_InitStructure.DMA_M2M=DMA_M2M_Disable;  //关闭从存储器到存储器模式
    DMA_ITConfig(DMA1_Channel1, DMA_IT_TC, DISABLE);   //使能中断，通道1、传输完成
    DMA_Init(DMA1_Channel1,&DMA_InitStructure);


/*****************************ADC1 相关DMA配置END************************************/
	
	
	
/**********************************************************************************/	
/*                              串口接收 相关DMA配置                                  */
/**********************************************************************************/		
 	

//  DMA_DeInit(DMA1_Channel5);   //将DMA的通道5寄存器重设为缺省值
//	DMA_InitStructure.DMA_PeripheralBaseAddr =(u32)& USART1->DR ;  //DMA外设USART1数据寄存器基地址
//	DMA_InitStructure.DMA_MemoryBaseAddr = (u32)& USART_RX_BUF;  //DMA内存基地址
//	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;  //数据传输方向，从外设发送到内存
//	DMA_InitStructure.DMA_BufferSize =  USART_REC_IDLE_LEN;  //DMA通道的DMA缓存的大小
//	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  //外设地址寄存器不变
//	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;  //内存地址寄存器递增
//	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;  //数据宽度为8位
//	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; //数据宽度为8位
//	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;  //DMA_Mode_Normal 工作在一次缓存模式，DMA_Mode_Circular循环
//	DMA_InitStructure.DMA_Priority = DMA_Priority_Medium ; //DMA通道 x拥有中优先级 
//	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;  //DMA通道x没有设置为内存到内存传输
//	DMA_Init(DMA1_Channel5, &DMA_InitStructure);  
//	DMA_ITConfig(DMA1_Channel5, DMA_IT_TC, ENABLE);		//使能中断，通道5、传输完成.
//  DMA_Cmd(DMA1_Channel5, ENABLE); //启动DMA通道
	
/******************************串口接收 相关DMA配置END**********************************/


/**********************************************************************************/	
/*                              串口发送 相关DMA配置                                  */
/**********************************************************************************/		
 	

//	DMA_DeInit(DMA1_Channel4);   //将DMA的通道4寄存器重设为缺省值
//	DMA_InitStructure.DMA_PeripheralBaseAddr =(u32)& USART1->DR;  //DMA外设USART1数据寄存器基地址
//	DMA_InitStructure.DMA_MemoryBaseAddr = (u32)& USART_TX_BUF;  //DMA内存基地址
//	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;  //数据传输方向，从内存发送到外设
//	DMA_InitStructure.DMA_BufferSize =  USART_TX_LEN  ;  //DMA通道的DMA缓存的大小
//	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  //外设地址寄存器不变
//	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;  //内存地址寄存器递增
//	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;  //数据宽度为8位
//	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; //数据宽度为8位
//	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;  //DMA_Mode_Normal 工作在一次缓存模式，DMA_Mode_Circular循环
//	DMA_InitStructure.DMA_Priority = DMA_Priority_Low ; //DMA通道 x拥有中优先级 
//	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;  //DMA通道x没有设置为内存到内存传输
//	DMA_Init(DMA1_Channel4, &DMA_InitStructure);  
//	DMA_Cmd(DMA1_Channel4, DISABLE); //启动DMA通道，暂时关闭	
//	DMA_ITConfig(DMA1_Channel4, DMA_IT_TC, ENABLE);		//使能中断，通道4、传输完成.
/******************************串口发送 相关DMA配置 END*****************************/

/**********************************************************************************/	
/*                              串口接收 相关DMA配置                                  */
/**********************************************************************************/		
 	

  DMA_DeInit(DMA1_Channel3);   //将DMA的通道3寄存器重设为缺省值
	DMA_InitStructure.DMA_PeripheralBaseAddr =(u32)& USART3->DR ;  //DMA外设USART3数据寄存器基地址
	DMA_InitStructure.DMA_MemoryBaseAddr = (u32)& USART3_RX_BUF;  //DMA内存基地址
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralSRC;  //数据传输方向，从外设发送到内存
	DMA_InitStructure.DMA_BufferSize =  USART_REC_IDLE_LEN;  //DMA通道的DMA缓存的大小
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  //外设地址寄存器不变
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;  //内存地址寄存器递增
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;  //数据宽度为8位
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; //数据宽度为8位
	DMA_InitStructure.DMA_Mode = DMA_Mode_Circular;  //DMA_Mode_Normal 工作在一次缓存模式，DMA_Mode_Circular循环
	DMA_InitStructure.DMA_Priority = DMA_Priority_Medium ; //DMA通道 x拥有中优先级 
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;  //DMA通道x没有设置为内存到内存传输
	DMA_Init(DMA1_Channel3, &DMA_InitStructure);  

	DMA_ITConfig(DMA1_Channel3, DMA_IT_TC, DISABLE);		//使能中断，通道5、传输完成.
  DMA_Cmd(DMA1_Channel3, ENABLE); //启动DMA通道
	
/******************************串口接收 相关DMA配置END**********************************/


/**********************************************************************************/	
/*                              串口发送 相关DMA配置                                  */
/**********************************************************************************/		
 	

	DMA_DeInit(DMA1_Channel2);   //将DMA的通道4寄存器重设为缺省值
	DMA_InitStructure.DMA_PeripheralBaseAddr =(u32)& USART3->DR;  //DMA外设USART1数据寄存器基地址
	DMA_InitStructure.DMA_MemoryBaseAddr = (u32)& USART3_TX_BUF;  //DMA内存基地址
	DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralDST;  //数据传输方向，从内存发送到外设
	DMA_InitStructure.DMA_BufferSize =  USART3_TX_LEN  ;  //DMA通道的DMA缓存的大小
	DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;  //外设地址寄存器不变
	DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;  //内存地址寄存器递增
	DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;  //数据宽度为8位
	DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte; //数据宽度为8位
	DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;  //DMA_Mode_Normal 工作在一次缓存模式，DMA_Mode_Circular循环
	DMA_InitStructure.DMA_Priority = DMA_Priority_Low ; //DMA通道 x拥有中优先级 
	DMA_InitStructure.DMA_M2M = DMA_M2M_Disable;  //DMA通道x没有设置为内存到内存传输
	DMA_Init(DMA1_Channel2, &DMA_InitStructure);  
	DMA_Cmd(DMA1_Channel2, DISABLE); //启动DMA通道，暂时关闭	
	DMA_ITConfig(DMA1_Channel2, DMA_IT_TC, ENABLE);		//使能中断，通道4、传输完成.
/******************************串口发送 相关DMA配置 END*****************************/
} 







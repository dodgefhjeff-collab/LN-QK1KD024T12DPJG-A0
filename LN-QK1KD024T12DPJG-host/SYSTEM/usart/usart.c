/*
**----------------------------------文件信息------------------------------------
** 文件名称: usart.c
** 创建人员: 胡兴明
** 创建日期: 2021-3-23
** 文档描述:
**
**----------------------------------版本信息------------------------------------
** 版本代号: V0.1
** 版本说明: 初始版本
**
**------------------------------------------------------------------------------
*/

#include "sys.h"
#include "usart.h"
#include "GPIO.h"
uint8_t USART_RX_STA = 0;
// uint8_t USART2_RX_STA = 0;
uint8_t USART3_RX_STA = 0;
u8 USART_RX_BUF[USART_REC_IDLE_LEN];
u8 USART_TX_BUF[USART_TX_LEN]={0};

// u8 USART2_RX_BUF[USART_REC_IDLE_LEN];
// u8 USART2_TX_BUF[USART2_TX_LEN];

u8 USART3_RX_BUF[USART_REC_IDLE_LEN];
u8 USART3_TX_BUF[USART3_TX_LEN];

void uart_init(u32 bound)
{
    USART_InitTypeDef USART_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE); // 使能USART1时钟
    // USART 初始化设置

    USART_InitStructure.USART_BaudRate = bound;                                        // 串口波特率
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;                     // 字长为8位数据格式
    USART_InitStructure.USART_StopBits = USART_StopBits_1;                         // 一个停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;                                // 无奇偶校验位
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件数据流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;                                 // 收发模式

    USART_Init(USART1, &USART_InitStructure); // 初始化串口1
    USART_ITConfig(USART1, USART_IT_RXNE, DISABLE );//关闭串口接受中断，使用DMA传输
    USART_ITConfig(USART1, USART_IT_IDLE, ENABLE); // 开启空闲中断
    USART_Cmd(USART1, ENABLE);                    // 使能串口1
    USART_DMACmd(USART1, USART_DMAReq_Tx, ENABLE); // 使能USART1 的 Tx DMA 请求
    USART_DMACmd(USART1, USART_DMAReq_Rx,ENABLE); //使能USART1 的 Rx DMA 请求
}

 void uart2_init(u32 bound)
 {
    USART_InitTypeDef USART_InitStructure;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE); // 使能USART2时钟
    // USART 初始化设置

    USART_InitStructure.USART_BaudRate = bound;                                        // 串口波特率
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;                     // 字长为8位数据格式
    USART_InitStructure.USART_StopBits = USART_StopBits_1;                         // 一个停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;                                // 无奇偶校验位
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件数据流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;                 // 收发模式

    USART_Init(USART2, &USART_InitStructure);        // 初始化串口2
    USART_ITConfig(USART2, USART_IT_RXNE, DISABLE); // 关闭串口接受中断，使用DMA传输
    USART_ITConfig(USART2, USART_IT_IDLE, ENABLE);  // 开启空闲中断
    USART_Cmd(USART2, ENABLE);                      // 使能串口2
    USART_DMACmd(USART2, USART_DMAReq_Tx, ENABLE);  // 使能USART2 的 Tx DMA 请求
    USART_DMACmd(USART2, USART_DMAReq_Rx, ENABLE);  // 使能USART2 的 Rx DMA 请求
 }
void uart3_init(u32 bound)
{
    USART_InitTypeDef USART_InitStructure;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE); // 使能USART3时钟
    // USART 初始化设置

    USART_InitStructure.USART_BaudRate = bound;                                        // 串口波特率
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;                     // 字长为8位数据格式
    USART_InitStructure.USART_StopBits = USART_StopBits_1;                         // 一个停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;                                // 无奇偶校验位
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件数据流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;                 // 收发模式

    USART_Init(USART3, &USART_InitStructure);        // 初始化串口3
    USART_ITConfig(USART3, USART_IT_RXNE, DISABLE); // 关闭串口接受中断，使用DMA传输
    USART_ITConfig(USART3, USART_IT_IDLE, ENABLE);  // 开启空闲中断
    USART_Cmd(USART3, ENABLE);                      // 使能串口3
    
    USART_DMACmd(USART3, USART_DMAReq_Tx, ENABLE);  // 使能USART3 的 Tx DMA 请求
    USART_DMACmd(USART3, USART_DMAReq_Rx, ENABLE);  // 使能USART3 的 Rx DMA 请求

    
}

/*****************  发送一个字节 **********************/
void Usart_SendByte(USART_TypeDef *pUSARTx, uint8_t ch)
{
    /* 发送一个字节数据到USART */
    USART_SendData(pUSARTx, ch);

    /* 等待发送数据寄存器为空 */
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET)
        ;
}

/****************** 发送8位的数组 ************************/
void Usart_SendArray(USART_TypeDef *pUSARTx, uint8_t *array, uint16_t num)
{
    uint8_t i;

    for (i = 0; i < num; i++)
    {
        /* 发送一个字节数据到USART */
        Usart_SendByte(pUSARTx, array[i]);
    }
    /* 等待发送完成 */
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TC) == RESET)
        ;
}

/*****************  发送字符串 **********************/
void Usart_SendString(USART_TypeDef *pUSARTx, char *str)
{
    unsigned int k = 0;
    do
    {
        Usart_SendByte(pUSARTx, *(str + k));
        k++;
    } while (*(str + k) != '\0');

    /* 等待发送完成 */
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TC) == RESET)
    {
    }
}

/*****************  发送一个16位数 **********************/
void Usart_SendHalfWord(USART_TypeDef *pUSARTx, uint16_t ch)
{
    uint8_t temp_h, temp_l;

    /* 取出高八位 */
    temp_h = (ch & 0XFF00) >> 8;
    /* 取出低八位 */
    temp_l = ch & 0XFF;

    /* 发送高八位 */
    USART_SendData(pUSARTx, temp_h);
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET)
        ;

    /* 发送低八位 */
    USART_SendData(pUSARTx, temp_l);
    while (USART_GetFlagStatus(pUSARTx, USART_FLAG_TXE) == RESET)
        ;
}


void usart_Sen_dma(uint8_t uartx,uint8_t *buff,uint16_t len)
{
    switch (uartx)
    {
        case 1:
            DMA_Cmd(DMA1_Channel4, DISABLE);
            DMA1_Channel4->CMAR=(uint32_t)buff;
            DMA_SetCurrDataCounter(DMA1_Channel4,len);
            DMA_Cmd(DMA1_Channel4, ENABLE);
            break;
        case 2:
            DMA_Cmd(DMA1_Channel7, DISABLE);
            DMA1_Channel7->CMAR=(uint32_t)buff;
            DMA_SetCurrDataCounter (DMA1_Channel7,len);
            DMA_Cmd(DMA1_Channel7, ENABLE);
            break;
        case 3:
            DMA_Cmd(DMA1_Channel2, DISABLE);
            DMA1_Channel2->CMAR=(uint32_t)buff;
            DMA_SetCurrDataCounter (DMA1_Channel2,len);
            DMA_Cmd(DMA1_Channel2, ENABLE);
            break;
        default:
            break;
    }
    
}


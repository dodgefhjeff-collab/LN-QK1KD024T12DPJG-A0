#ifndef __USART_H
#define __USART_H
#include "stdio.h" 
#include "sys.h" 
#include <stdio.h>


#define USART_REC_LEN       50  //定义最大接收字节数 4
#define USART_TX_LEN        50   //定义最大发送字节数 8

// #define USART2_REC_LEN       5     //定义最大接收字节数 5
// #define USART2_TX_LEN        20   //定义最大发送字节数 42

#define USART3_REC_LEN       50      //定义最大接收字节数 13
#define USART3_TX_LEN        50   //定义最大发送字节数 9

#define USART_REC_IDLE_LEN   50




// 串口工作参数宏定义
#define  DEBUG_USARTx                   USART1
#define  DEBUG_USART_CLK                RCC_APB2Periph_USART1
#define  DEBUG_USART_APBxClkCmd         RCC_APB2PeriphClockCmd
#define  DEBUG_USART_BAUDRATE           115200

// USART GPIO 引脚宏定义
#define  DEBUG_USART_GPIO_CLK           (RCC_APB2Periph_GPIOA)
#define  DEBUG_USART_GPIO_APBxClkCmd    RCC_APB2PeriphClockCmd
    
#define  DEBUG_USART_TX_GPIO_PORT       GPIOA   
#define  DEBUG_USART_TX_GPIO_PIN        GPIO_Pin_9
#define  DEBUG_USART_RX_GPIO_PORT       GPIOA
#define  DEBUG_USART_RX_GPIO_PIN        GPIO_Pin_10

#define  DEBUG_USART3_TX_GPIO_PORT       GPIOB  
#define  DEBUG_USART3_TX_GPIO_PIN        GPIO_Pin_10
#define  DEBUG_USART3_RX_GPIO_PORT       GPIOB
#define  DEBUG_USART3_RX_GPIO_PIN        GPIO_Pin_11

#define  DEBUG_USART_IRQ                USART1_IRQn
#define  DEBUG_USART_IRQHandler         USART1_IRQHandler
#define  USART_DR_ADDRESS        (USART1_BASE+0x04)

extern u8  USART_RX_BUF[USART_REC_IDLE_LEN]; //接收缓冲 
extern u8  USART_TX_BUF[USART_TX_LEN];

// extern u8  USART2_RX_BUF[USART_REC_IDLE_LEN]; //接收缓冲 
// extern u8  USART2_TX_BUF[USART2_TX_LEN];

extern u8  USART3_RX_BUF[USART_REC_IDLE_LEN]; //接收缓冲 
extern u8  USART3_TX_BUF[USART3_TX_LEN];
extern u8 USART_RX_STA;                 //接收状态标记 
//extern uint8_t USART2_RX_STA;
extern uint8_t USART3_RX_STA;               //接收状态标记 
#define Slave_RX_BUF USART3_RX_BUF
#define Slave_TX_BUF USART3_TX_BUF
#define Slave_RX_STA USART3_RX_STA



//函数声明
void uart_init(u32 bound);                                                                                      //初始化
//void uart2_init(u32 bound);                                                                                   //初始化
void uart3_init(u32 bound);                                                                                     //初始化

void usart_Sen_dma(uint8_t uartx,uint8_t *buff,uint16_t len);
void Usart_SendByte( USART_TypeDef *, uint8_t);                                             //发送一个字节 
void Usart_SendArray( USART_TypeDef * , uint8_t *, uint16_t );              //发送8位的数组
void Usart_SendString( USART_TypeDef * , char *);                                            //发送字符串
void Usart_SendHalfWord( USART_TypeDef * , uint16_t);                                    //发送一个16位数
int fputc(int, FILE *);                                                                                         //重定向c库函数printf到串口，重定向后可使用printf函数
int fgetc(FILE *);                                                                                              //重定向c库函数scanf到串口，重写向后可使用scanf、getchar等函数
#endif



#ifndef __SPI_H
#define __SPI_H
/*============================= 头文件包含 =================================*/
#include "stm32f10x.h"

/*============================= 函数声明 =================================*/
void spi1_init(void);			 //初始化SPI口
void spi1_setspeed(u8 SpeedSet); //设置SPI速度
u8 spi1_readwrite_byte(u8 TxData);//SPI总线读写一个字节

#endif

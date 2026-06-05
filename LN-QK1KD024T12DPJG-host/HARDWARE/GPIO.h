#ifndef __GPIO_H
#define __GPIO_H
#include "sys.h"


//控制类


#define EN_12V_CJ_ON   PAout(4)=0
#define EN_12V_CJ_OFF  PAout(4)=1

#define EN_N5V1_ON   PAout(0)=0
#define EN_N5V1_OFF  PAout(0)=1

#define EN_3_4V_KZ_ON   PAout(3)=0
#define EN_3_4V_KZ_OFF  PAout(3)=1

#define EN_5_5V_TX4_ON   PAout(1)=0
#define EN_5_5V_TX4_OFF  PAout(1)=1

#define EN_5_5V_TX3_ON   PAout(2)=0
#define EN_5_5V_TX3_OFF  PAout(2)=1

// APP_EN为开漏控制，悬空加电，接APPD断电
#define EN_APP_EN_ON   PAout(8)=1
#define EN_APP_EN_OFF  PAout(8)=0

#define EN_N5V2_EN_ON   PAout(11)=0
#define EN_N5V2_EN_OFF  PAout(11)=1

#define EN_12V_FJ_EN_ON   PAout(12)=0
#define EN_12V_FJ_EN_OFF  PAout(12)=1
 

#define EN_5_5V_TX2_FJ_ON   PAout(15)=0
#define EN_5_5V_TX2_FJ_OFF  PAout(15)=1

#define EN_5_5V_TX1_FJ_ON   PBout(3)=0
#define EN_5_5V_TX1_FJ_OFF  PBout(3)=1

#define EN_5_5V_RX_ON   PBout(4)=0
#define EN_5_5V_RX_OFF  PBout(4)=1

#define EN_LED_2_ON   PBout(14)=0
#define EN_LED_2_OFF  PBout(14)=1


//检测类


#define V28VIN_JCD PBin(5)

/*-------------------- 5V5外部TX/RX_CTRL输入检测区 BEGIN --------------------*/
// PB1--TX4_CTRL  PB0--TX3_CTRL  PB12--RX_CTRL  PB13--TX2_CTRL  PB15--TX1_CTRL
// 当前硬件：任意一路高电平，关断5V5五路输出；全部低电平并且无故障，重新打开5V5五路输出
// 后续如果改成高电平开启、低电平关断，只需要修改power.c中的TXRX_CTRL_HIGH_SHUTDOWN_MODE宏
#define TX4_CTRL PBin(1)
#define TX3_CTRL PBin(0)
#define RX_CTRL  PBin(12)
#define TX2_CTRL PBin(13)
#define TX1_CTRL PBin(15)
/*-------------------- 5V5外部TX/RX_CTRL输入检测区 END --------------------*/

void GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
void GPIO_init_all(void);

#endif

#ifndef __GPIO_H
#define __GPIO_H
#include "sys.h"


//������
//FAN_PWM -- PA8
//PB14--LED1


#define EN_LED1_ON   PBout(14)=0
#define EN_LED1_OFF  PBout(14)=1


//#define LED_RUN_TOGG GPIO_TogglePin(GPIOA,GPIO_Pin_8)

//PA9--3.4V2_JC   PA10--3.4V1_JC   PA11--12V_CJ_JC  PA12--N5V1_JC   PA15--5.5V_TX4_JC 
//PB3--5.5V_TX3_JC  PB4--28VIN_JCU   PB5--12V_FJ_JC   PB6--5.5V_TX2_JC   PB7--5.5V_TX1_JC  PB8--5.5V_RX_JC   PB9--N5V2_JC

//�����
#define V3_4V2_JC PAin(9)
#define V3_4V1_JC PAin(10)
#define V12V_CJ_JC PAin(11)

#define VN5V1_JC PAin(12)
#define V5_5V_TX4_JC PAin(15)
#define V5_5V_TX3_JC PBin(3)

#define V28VIN_JC PBin(4)
#define V12V_FJ_JC PBin(5)
#define V5_5V_TX2_JC PBin(6)

#define V5_5V_TX1_JC PBin(7)
#define V5_5V_RX_JC PBin(8)
#define VN5V2_JC PBin(9)




void GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin);
void GPIO_init_all(void);
void GPIO_Detect_JC_Restore(void); /* ????????????PMBus/I2C?????? */

#endif

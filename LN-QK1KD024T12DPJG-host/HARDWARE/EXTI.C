#include "exti.h"
void EXTIX_Init(void)
{
 
		EXTI_InitTypeDef EXTI_InitStructure;

  	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);	//使能复用功能时钟


		GPIO_EXTILineConfig(GPIO_PortSourceGPIOA,GPIO_PinSource3);						//PA3 24掉电检测
  	EXTI_InitStructure.EXTI_Line    = EXTI_Line3;	
  	EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;	
  	EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising;
  	EXTI_InitStructure.EXTI_LineCmd = ENABLE;
  	EXTI_Init(&EXTI_InitStructure);	 	//根据EXTI_InitStruct中指定的参数初始化外设EXTI寄存器
}

/*
**----------------------------------�ļ���Ϣ------------------------------------
** �ļ�����: GPIO.c
** ������Ա: ������
** ��������: 2021-6-21
** �ĵ�����:
**
**----------------------------------�汾��Ϣ------------------------------------
** �汾����: V0.1
** �汾˵��: ��ʼ�汾
**
**------------------------------------------------------------------------------
*/

#include "GPIO.H"

void GPIO_TogglePin(GPIO_TypeDef *GPIOx, uint16_t GPIO_Pin)
{
  /* Check the parameters */
  assert_param(IS_GPIO_PIN(GPIO_Pin));

  if ((GPIOx->ODR & GPIO_Pin) != 0x00u)
  {
    GPIOx->BRR = (uint32_t)GPIO_Pin;
  }
  else
  {
    GPIOx->BSRR = (uint32_t)GPIO_Pin;
  }
}

void GPIO_init_all()
{
  GPIO_InitTypeDef GPIO_InitStructure;
                                                                                      // ����GPIO�ṹ��
RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);  //ʹ��USART3

RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO  | RCC_APB2Periph_TIM1  | RCC_APB2Periph_USART1, ENABLE); // ʹ��GPIOA��GPIOB��GPIOC��AFIO��TIM1ʱ��
  // RCC_LSEConfig( RCC_LSE_OFF );



  /****************************�������GPIO��ʼ��*****************************************/
  // USART3_TX   GPIOB.10  //����������Ƭ��֮���ͨ��
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; // PB10
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // �����������
  GPIO_Init(GPIOB, &GPIO_InitStructure);          // ��ʼ��GPIOB.10

  // USART3_RX	  GPIOB.11
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;//PB11
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//��������
  GPIO_Init(GPIOB, &GPIO_InitStructure);//��ʼ��GPIOB.11


  /****************************ADC GPIO��ʼ��*****************************************/


	//PA1--ADC_I_N5V2     PA2--ADC_I_5.5V_RX   PA7--ADC_I_5.5V_TX4  PA6--ADC_I_5.5V_TX3
	//PA5--ADC_I_+28VIN   PA4--ADC_I_12V_FJ    PA0--ADC_I_5.5V_TX2  PA3--ADC_I_5.5V_TX1

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1|GPIO_Pin_2|GPIO_Pin_7|GPIO_Pin_6|GPIO_Pin_5|GPIO_Pin_4|GPIO_Pin_0|GPIO_Pin_3;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; // ģ������
  GPIO_Init(GPIOA, &GPIO_InitStructure);

//PB0--ADC_I_3.4V2    PB1--ADC_I_3.4V1
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_1;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; // ģ������
  GPIO_Init(GPIOB, &GPIO_InitStructure);


  /****************************�������GPIO��ʼ��*****************************************/
 GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

//PA8--FAN_PWM
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // �����������
  GPIO_Init(GPIOA, &GPIO_InitStructure);          // ��ʼ��GPIOA.8

//PB14--LED1
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14;
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; // �������
		GPIO_Init(GPIOB, &GPIO_InitStructure);          // ��ʼ��GPIOB.14


  /****************************������GPIO��ʼ��*****************************************/


//PA9--3.4V2_JC   PA10--3.4V1_JC   PA11--12V_CJ_JC  PA12--N5V1_JC   PA15--5.5V_TX4_JC 
//
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_15;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//��������
  GPIO_Init(GPIOA, &GPIO_InitStructure);


//PB3--5.5V_TX3_JC  PB4--28VIN_JCU   PB5--12V_FJ_JC   PB6--5.5V_TX2_JC   PB7--5.5V_TX1_JC  PB8--5.5V_RX_JC   PB9--N5V2_JC
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//��������
  GPIO_Init(GPIOB, &GPIO_InitStructure);


}

void GPIO_Detect_JC_Restore(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9 | GPIO_Pin_10 | GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_15;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOA, &GPIO_InitStructure);

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7 | GPIO_Pin_8 | GPIO_Pin_9;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOB, &GPIO_InitStructure);
}


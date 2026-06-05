/*
**----------------------------------ļϢ------------------------------------
** ļ: GPIO.c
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
                                                                                      // GPIOṹ
RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);  //ʹUSART3

RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB | RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO  | RCC_APB2Periph_USART1, ENABLE);
  // RCC_LSEConfig( RCC_LSE_OFF );
  //////////////////////////////////////////////////////////////////////////////////////////

 

  /****************************GPIOʼ*****************************************/
  // USART1_TX   GPIOA.9  //422ͨ
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9; // PA9
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // 
  GPIO_Init(GPIOA, &GPIO_InitStructure);          // ʼGPIOA.9

  // USART1_RX	  GPIOA.10  //422ͨ
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;//PA10
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//
  GPIO_Init(GPIOA, &GPIO_InitStructure);//ʼGPIOA.10


  // USART3_TX   GPIOB10   //Ƭ֮ͨ
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; // PB10
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // 
  GPIO_Init(GPIOB, &GPIO_InitStructure);          // ʼGPIOB.10

  // USART3_RX	 GPIOB11
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;//PB11
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//
  GPIO_Init(GPIOB, &GPIO_InitStructure);//ʼGPIOB.11

  /****************************ADC GPIOʼ*****************************************/

//PA7--ADC I +12_CJ   PA6_ADC_I_N5V1  PA5_ADC_T   
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_7|GPIO_Pin_6|GPIO_Pin_5;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AIN; // ģ
  GPIO_Init(GPIOA, &GPIO_InitStructure);


  /****************************GPIOʼ*****************************************/
 GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

//PA4--12V_cj  PA0--N5V1_kz  PA3--3.4V_KZ  PA1---5.5V_TX4_KZ    PA2---5.5V_TX3_KZ
//PB14--LED2

//PA8--APP_EN   PA11--N5V2_KZ   PA12---12V_FJ_KZ   PA15--5.5V_TX2_KZ   PB3--5.5V_TX1_KZ  PB4--5.5V_RX_KZ  
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_14 | GPIO_Pin_3 | GPIO_Pin_4;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;	//
  GPIO_Init(GPIOB, &GPIO_InitStructure);		//ʼIO

  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_0 | GPIO_Pin_3 | GPIO_Pin_1 | GPIO_Pin_2 | GPIO_Pin_11 | GPIO_Pin_12 | GPIO_Pin_15; 
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP; // 
  GPIO_Init(GPIOA, &GPIO_InitStructure);    

		//PA8--APP_EN   ռӵ磬APPDϵ
		GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
		GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
		GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD; // ©
		GPIO_Init(GPIOA, &GPIO_InitStructure);

		EN_APP_EN_ON; // APP_EN开漏释放，悬空加电


  /****************************GPIOʼ*****************************************/
/*-------------------- 5V5外部TX/RX_CTRL输入检测GPIO配置区 BEGIN --------------------*/
//PB1--TX4_CTRL  PB0--TX3_CTRL  PB12--RX_CTRL  PB13--TX2_CTRL  PB15--TX1_CTRL
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1 | GPIO_Pin_0 | GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_15;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOB, &GPIO_InitStructure);

/*-------------------- 5V5外部TX/RX_CTRL输入检测GPIO配置区 END --------------------*/

//PB5--28VIN_JCD
  GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;//
  GPIO_Init(GPIOB, &GPIO_InitStructure);


}



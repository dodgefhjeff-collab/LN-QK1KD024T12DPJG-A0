/*
**----------------------------------文件信息------------------------------------
** 文件名称: PWM.c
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
#include "PWM.h"

extern uint8_t fan_speed_value;

#define FAN_PWM_MAX_VALUE 899

//TIM1 CH1 PWM输出设置，风机PWM对应PA8，PWM频率约10kHz
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
void TIM1_PWM_Init(u16 arr,u16 psc)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;
	TIM_BDTRInitTypeDef TIM_BDTRInitStructure;

	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE); //使能GPIOA和复用时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE); //使能TIM1时钟

	// PA8--TIM1_CH1--FAN_PWM
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);

	TIM_DeInit(TIM1); //重新初始化TIM1，防止旧配置影响PA8输出

	TIM_TimeBaseStructInit(&TIM_TimeBaseStructure);
	TIM_TimeBaseStructure.TIM_Period = arr; //设置自动重装载周期值
	TIM_TimeBaseStructure.TIM_Prescaler = psc; //设置预分频值
	TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; //设置时钟分割:TDTS = Tck_tim
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
	TIM_TimeBaseInit(TIM1, &TIM_TimeBaseStructure); //根据指定的参数初始化TIMx

	TIM_OCStructInit(&TIM_OCInitStructure);
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1; //CH1 PWM模式
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; //比较输出使能
	TIM_OCInitStructure.TIM_OutputNState = TIM_OutputNState_Disable;
	TIM_OCInitStructure.TIM_Pulse = 0; //低电平有效PWM，CCR=0时输出持续高电平，风机停止
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_Low; //低电平有效，高电平风机停止
	TIM_OCInitStructure.TIM_OCNPolarity = TIM_OCNPolarity_Low;
	TIM_OCInitStructure.TIM_OCIdleState = TIM_OCIdleState_Set;
	TIM_OCInitStructure.TIM_OCNIdleState = TIM_OCNIdleState_Reset;
	TIM_OC1Init(TIM1, &TIM_OCInitStructure);  //根据指定的参数初始化外设TIMx

	TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);  //CH1 预装载使能
	TIM_ARRPreloadConfig(TIM1, ENABLE); //使能TIMx在ARR上的预装载寄存器

	//TIM1是高级定时器，必须配置并打开主输出MOE，否则PA8可能没有PWM波形
	TIM_BDTRStructInit(&TIM_BDTRInitStructure);
	TIM_BDTRInitStructure.TIM_OSSRState = TIM_OSSRState_Enable;
	TIM_BDTRInitStructure.TIM_OSSIState = TIM_OSSIState_Enable;
	TIM_BDTRInitStructure.TIM_LOCKLevel = TIM_LOCKLevel_OFF;
	TIM_BDTRInitStructure.TIM_DeadTime = 0;
	TIM_BDTRInitStructure.TIM_Break = TIM_Break_Disable;
	TIM_BDTRInitStructure.TIM_BreakPolarity = TIM_BreakPolarity_High;
	TIM_BDTRInitStructure.TIM_AutomaticOutput = TIM_AutomaticOutput_Enable;
	TIM_BDTRConfig(TIM1, &TIM_BDTRInitStructure);

	TIM_CCxCmd(TIM1, TIM_Channel_1, TIM_CCx_Enable);
	TIM_CtrlPWMOutputs(TIM1, ENABLE); //MOE 主输出使能，高级定时器必须开启这个
	TIM_Cmd(TIM1, ENABLE);  //使能TIMx

	TIM_SetCompare1(TIM1, 0); //默认风机关闭，输出持续高电平
	TIM_GenerateEvent(TIM1, TIM_EventSource_Update); //立即更新ARR/CCR预装载值
}


//TIM4 CH3/CH4 PWM输出设置，保留原来的函数，当前风机不使用TIM4
//PWM输出初始化
//arr：自动重装值
//psc：时钟预分频数
void TIM4_PWM_Init(u16 arr,u16 psc)
{
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM4, ENABLE); //使能TIMx外设

	TIM_TimeBaseStructure.TIM_Period = arr; //设置自动重装载周期值
	TIM_TimeBaseStructure.TIM_Prescaler = psc; //设置预分频值
	TIM_TimeBaseStructure.TIM_ClockDivision = 0; //设置时钟分割:TDTS = Tck_tim
	TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;  //TIM向上计数模式
	TIM_TimeBaseInit(TIM4, &TIM_TimeBaseStructure); //根据指定的参数初始化TIMx

	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM2; //PWM2模式
	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; //比较输出使能
	TIM_OCInitStructure.TIM_Pulse = 50; //设置待装入捕获比较寄存器的脉冲值
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_Low; //OC 低电平有效
	TIM_OC3Init(TIM4, &TIM_OCInitStructure);  //根据指定的参数初始化外设TIMx
	TIM_OC4Init(TIM4, &TIM_OCInitStructure);  //根据指定的参数初始化外设TIMx

	TIM_OC3PreloadConfig(TIM4, TIM_OCPreload_Enable);  //CH3 预装载使能
	TIM_OC4PreloadConfig(TIM4, TIM_OCPreload_Enable);  //CH4 预装载使能
	TIM_ARRPreloadConfig(TIM4, ENABLE); //使能TIMx在ARR上的预装载寄存器
	TIM_CtrlPWMOutputs(TIM4, ENABLE); //MOE 主输出使能，高级定时器必须开启这个
	TIM_Cmd(TIM4, ENABLE);  //使能TIMx

	TIM_SetCompare3(TIM4, 0); //默认关闭
	TIM_SetCompare4(TIM4, 0); //默认关闭
}


/*******************************************************************************
** 函数名称: Fan_Speed_Set
** 功能描述: 按通讯协议设置风机PWM档位
** 参数说明: speed_value：0全关，1为30%，2为50%，3为80%，4为100%
** 返回说明: None
** 创建人员:
** 创建日期:
**------------------------------------------------------------------------------
** 修改人员:
** 修改日期:
** 修改描述:
**------------------------------------------------------------------------------
********************************************************************************/
void Fan_Speed_Set(uint8_t speed_value)
{
	uint16_t pwm_value = 0;

	// 实测风机PWM输入：高电平停止，低电平有效
	// 协议要求：0全关，1为30%，2为50%，3为80%，4为100%
	// 这里的百分比表示低电平有效占空比
	switch (speed_value)
	{
		case 0:
			pwm_value = 0; // 0%，输出持续高电平，风机停止
			fan_speed_value = 0;
			break;
		case 1:
			pwm_value = (FAN_PWM_MAX_VALUE + 1) * 30 / 100; // 30%低电平有效
			fan_speed_value = 1;
			break;
		case 2:
			pwm_value = (FAN_PWM_MAX_VALUE + 1) * 50 / 100; // 50%低电平有效
			fan_speed_value = 2;
			break;
		case 3:
			pwm_value = (FAN_PWM_MAX_VALUE + 1) * 80 / 100; // 80%低电平有效
			fan_speed_value = 3;
			break;
		case 4:
			pwm_value = FAN_PWM_MAX_VALUE + 1; // 100%低电平有效，输出持续低电平
			fan_speed_value = 4;
			break;
		default:
			pwm_value = 0; // 非法档位，输出持续高电平，风机停止
			fan_speed_value = 0;
			break;
	}

	// 风机PWM输出：PA8--TIM1_CH1，低电平有效
	TIM_SetCompare1(TIM1, pwm_value);
	TIM_GenerateEvent(TIM1, TIM_EventSource_Update); //立即更新CCR，方便示波器观察变化
}

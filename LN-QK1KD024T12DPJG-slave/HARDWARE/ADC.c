/*
**----------------------------------文件信息------------------------------------
** 文件名称: adc.c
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
#include <stdio.h>
#include "adc.h"
#include "delay.h"
#include "usart.h"
#include "gpio.h"
#include "nvic.h"
#include "math.h"


//  R1:上电阻 R2:下电阻 Uo:输出电压 UI:输入电压
//  Uo=(R2/(R1+R2))*UI
//  R1=((R2*UI)/Uo)-R2
//  R2=(R1*Uo)/(UI-Uo)
//  temp=(1/(log(rt/Rp)/Bx+(1/T2)))-Ka+0.5;   //计算温度

/*-------------------------------- 变 量 申 明 --------------------------------*/
uint16_t AD_Value[N][M]; //用来存放ADC转换结果，也是DMA的目标地址，每完成一次转换，DMA将数据依次存放到数组
uint16_t Average[M]; //用来存放求平均值之后的结果 
uint16_t Average_filter[M]; //用来存放求平均值之后的结果 

FilterChannel channels[CHANNELS]; // 定义多通道滤波器数组
void  Adc_Init(void)
{
#if 0
  ADC_InitTypeDef ADC_InitStructure;

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);      //使能ADC1通道时钟


  RCC_ADCCLKConfig(RCC_PCLK2_Div6);   //设置ADC分频因子6 72M/6=12,ADC最大时间不能超过14M

  ADC_DeInit(ADC1);  //复位ADC1,将外设 ADC1 的全部寄存器重设为缺省值

  ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;  //ADC工作模式:ADC1和ADC2工作在独立模式
  ADC_InitStructure.ADC_ScanConvMode = DISABLE; //模数转换工作在单通道模式
  ADC_InitStructure.ADC_ContinuousConvMode = DISABLE; //模数转换工作在单次转换模式
  ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; //转换由软件而不是外部触发启动
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;  //ADC数据右对齐
  ADC_InitStructure.ADC_NbrOfChannel = 1; //顺序进行规则转换的ADC通道的数目
  ADC_Init(ADC1, &ADC_InitStructure); //根据ADC_InitStruct中指定的参数初始化外设ADCx的寄存器
  ADC_TempSensorVrefintCmd(ENABLE);

  ADC_Cmd(ADC1, ENABLE);  //使能指定的ADC1

  ADC_ResetCalibration(ADC1); //使能复位校准

  while (ADC_GetResetCalibrationStatus(ADC1)); //等待复位校准结束

  ADC_StartCalibration(ADC1);  //开启AD校准

  while (ADC_GetCalibrationStatus(ADC1));  //等待校准结束

//  ADC_SoftwareStartConvCmd(ADC1, ENABLE);   //使能指定的ADC1的软件转换启动功能
#else
  ADC_InitTypeDef ADC_InitStructure;

  RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC1, ENABLE);      //使能ADC1通道时钟

  RCC_ADCCLKConfig(RCC_PCLK2_Div6);   //设置ADC分频因子6 72M/6=12,ADC最大时间不能超过14M

  ADC_DeInit(ADC1);  //复位ADC1,将外设 ADC1 的全部寄存器重设为默认值

  ADC_InitStructure.ADC_Mode = ADC_Mode_Independent;  //ADC工作模式:ADC1独立模式
  ADC_InitStructure.ADC_ScanConvMode = ENABLE;    //模数转换工作在扫描通道模式
  ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;  //模数转换工作在连续转换模式
  ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConv_None; //转换由软件而不是外部触发启动
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;  //ADC数据右对齐
  ADC_InitStructure.ADC_NbrOfChannel = M; //顺序进行规则转换的ADC通道的数目
  ADC_Init(ADC1, &ADC_InitStructure); //根据ADC_InitStruct中指定的参数初始化外设ADCx的寄存器



	//PA1--ADC_I_N5V2     PA2--ADC_I_5.5V_RX   PA7--ADC_I_5.5V_TX4  PA6--ADC_I_5.5V_TX3
	//PA5--ADC_I_+28VIN   PA4--ADC_I_12V_FJ    PA0--ADC_I_5.5V_TX2  PA3--ADC_I_5.5V_TX1
	//PB0--ADC_I_3.4V2    PB1--ADC_I_3.4V1
		ADC_RegularChannelConfig(ADC1, ADC_Channel_0, 1, ADC_SampleTime_55Cycles5);  // PA0 - ADC_I_5.5V_TX2
		ADC_RegularChannelConfig(ADC1, ADC_Channel_1, 2, ADC_SampleTime_55Cycles5);  // PA1 - ADC_I_N5V2
		ADC_RegularChannelConfig(ADC1, ADC_Channel_2, 3, ADC_SampleTime_55Cycles5);  // PA2 - ADC_I_5.5V_RX
		ADC_RegularChannelConfig(ADC1, ADC_Channel_3, 4, ADC_SampleTime_55Cycles5);  // PA3 - ADC_I_5.5V_TX1
		ADC_RegularChannelConfig(ADC1, ADC_Channel_4, 5, ADC_SampleTime_55Cycles5);  // PA4 - ADC_I_12V_FJ
		ADC_RegularChannelConfig(ADC1, ADC_Channel_5, 6, ADC_SampleTime_55Cycles5);  // PA5 - ADC_I_+28VIN
		ADC_RegularChannelConfig(ADC1, ADC_Channel_6, 7, ADC_SampleTime_55Cycles5);  // PA6 - ADC_I_5.5V_TX3
		ADC_RegularChannelConfig(ADC1, ADC_Channel_7, 8, ADC_SampleTime_55Cycles5);  // PA7 - ADC_I_5.5V_TX4
		ADC_RegularChannelConfig(ADC1, ADC_Channel_8, 9, ADC_SampleTime_55Cycles5);  // PB0 - ADC_I_3.4V2
		ADC_RegularChannelConfig(ADC1, ADC_Channel_9, 10, ADC_SampleTime_55Cycles5); // PB1 - ADC_I_3.4V1

  
  ADC_DMACmd(ADC1, ENABLE);  //使能 ADC_DMA

  ADC_Cmd(ADC1, ENABLE);  //使能指定的ADC1

  ADC_ResetCalibration(ADC1); //使能复位校准

  while (ADC_GetResetCalibrationStatus(ADC1)); //等待复位校准结束

  ADC_StartCalibration(ADC1);  //开启AD校准

  while (ADC_GetCalibrationStatus(ADC1)) {};   //等待校准结束

  ADC_DMACmd(ADC1, ENABLE);
  DMA_Cmd(DMA1_Channel1, ENABLE);
  ADC_SoftwareStartConvCmd(ADC1, ENABLE);       //使能指定的ADC1的软件转换启动功能

#endif


}
//获得ADC值
//ch:通道值 0~17
u16 Get_Adc(u8 ch)
{
  //设置指定ADC的规则组通道，一个序列，采样时间
  ADC_RegularChannelConfig(ADC1, ch, 1, ADC_SampleTime_1Cycles5);   //ADC1,ADC通道,采样时间为239.5周期

  ADC_SoftwareStartConvCmd(ADC1, ENABLE);   //使能指定的ADC1的软件转换启动功能

  while (!ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC));//等待转换结束

  return ADC_GetConversionValue(ADC1);  //返回最近一次ADC1规则组的转换结果
}

u16 Get_Adc_Average(u8 ch, u8 times)
{
  u32 temp_val = 0;
  u8 t;
  for (t = 0; t < times; t++)
  {
    temp_val += Get_Adc(ch);
  }
  return temp_val / times;
}


void compute_Voltage(void)
{
  static uint8_t adc_i = 0, adc_j = 0;
  u32 SUM;
	adc_i=0;
	adc_j=0;
  for (adc_j = 0; adc_j < M; adc_j++) //M，通道个数
  {
    SUM = 0;
    for (adc_i = 0; adc_i < N; adc_i++) //N，每个通道采样次数
    {
      SUM += AD_Value[adc_i][adc_j]; //每个通道的数据求和，注意是二维数组的每列的数据求和
    }
    Average[adc_j] = SUM / N; //再取平均
    SUM = 0;
  }
}

uint16_t Temp_transition(uint16_t adc_data)
{
	#define Rup 
	#define Ui 3.3
   short temp=0;                               //温度值
	 float Uo;                                   //输入的工作电压
	 float rt=0;                                 //热敏电阻的阻值
	 Uo=adc_data*3.3/4096;                         //计算分压后的电压
	 #ifdef Rup 
		
		  rt=(Rp*Uo)/(Ui-Uo);                          //算出热敏在下位置的阻值
	 #else
	 rt=(Rp*Ui)/(Uo)-Rp;                          //算出热敏在上位置的阻值,
	 #endif
	 
	 temp=((1/(log(rt/Rp)/Bx+(1/T2)))-Ka+0.5);     //计算温度
	
	 return temp;
	 
	
}

// 初始化滤波器
void Filter_Init(void)
{

	uint8_t i,j;
	for (i = 0; i < CHANNELS; i++)
	{
		channels[i].filtered_value = 0;
		channels[i].index = 0;
		for (j = 0; j < FILTER_DEPTH; j++)
		{
			channels[i].history[j] = 0;
			// 线性权重分配
			channels[i].weights[j] = (j + 1) * 128 / FILTER_DEPTH; // 确保权重随深度线性增长
		}
	}
}

// 加权递推滤波算法
void Weighted_Moving_Average(uint16_t* new_data, uint16_t* filtered_data)
{
	uint32_t sum = 0;
	uint32_t weight_sum = 0;
	uint8_t i,j;
	uint16_t index;
	for (i = 0; i < CHANNELS; i++)
	{
		sum=0;
		weight_sum=0;
		// 更新历史数据
		channels[i].history[channels[i].index] = new_data[i];

		// 计算加权平均值
		for (j = 0; j < FILTER_DEPTH; j++)
		{
			index = (channels[i].index + j + 1) % FILTER_DEPTH;
			sum += channels[i].history[index] * channels[i].weights[j]; // 应用权重
			weight_sum += channels[i].weights[j];
		}
		// 更新滤波后的值
		channels[i].filtered_value = sum / weight_sum;
		
		// 将计算结果转换为16位整数并输出
		filtered_data[i] = (uint16_t)(channels[i].filtered_value);

		// 更新索引
		channels[i].index = (channels[i].index + 1) % FILTER_DEPTH;
	}
}

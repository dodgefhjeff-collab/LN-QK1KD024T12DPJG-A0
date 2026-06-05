#ifndef __ADC_H
#define __ADC_H
#include "sys.h"
#define Rp 10000      //10k
#define T2 298.15     //  T2,273.15+25.0
#define Bx 3435.0     //B值
#define Ka 273.15

#define N 50 //每通道采50次，再求平均
#define M 3 //为3个通道
#define adc_ref 3.3 //adc电压基准
//定义加权递推滤波算法
#define CHANNELS M	   // 定义通道数
#define FILTER_DEPTH 50 // 定义滤波器深度


#define ADC_TEMP     Average_filter[0]  // 序号1 - PA5
#define ADC_N5V1_I   Average_filter[1]  // 序号2 - PA6
#define ADC_12v_CJ_I Average_filter[2]  // 序号3 - PA7

extern uint16_t AD_Value[N][M]; //用来存放ADC转换结果，也是DMA的目标地址
extern uint16_t Average[M];     //用来存放求平均值之后的结果
extern uint16_t Average_filter[M]; //用来存放求平均值之后的结果 

// 定义加权递推滤波算法每个通道的数据结构
typedef struct
{
	uint16_t history[FILTER_DEPTH]; // 存储历史数据
	uint32_t filtered_value;		   // 存储滤波后的值，使用更宽的数据类型以避免溢出
	uint8_t index;				   // 当前数据索引
	uint16_t weights[FILTER_DEPTH]; // 每个通道的权重数组
} FilterChannel;



extern void Adc_Init(void); //初始化
uint16_t Get_Adc(uint8_t);
uint16_t Get_Adc_Average(uint8_t, uint8_t);
void compute_Voltage(void);
//uint16_t Temp_transition(uint16_t adc_data);
// 加权递推滤波算法
void Weighted_Moving_Average(uint16_t* new_data, uint16_t* filtered_data);
// 初始化滤波器
void Filter_Init(void);
#endif

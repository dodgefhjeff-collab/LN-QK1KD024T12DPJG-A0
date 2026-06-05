#ifndef __DS18B20_H
#define __DS18B20_H
#include "sys.h"

//IO方向设置

// #define DS18B20_IO_IN()  gpio_init(GPIOA,GPIO_MODE_IN_FLOATING,GPIO_OSPEED_MAX,GPIO_PIN_12)
// #define DS18B20_IO_OUT() gpio_init(GPIOA,GPIO_MODE_OUT_OD,GPIO_OSPEED_MAX,GPIO_PIN_12)

////IO操作函数
#define	DS18B20_DQ_OUT_H PBout(6)=1
#define	DS18B20_DQ_OUT_L PBout(6)=0

#define	DS18B20_DQ_IN  PBin(6)

uint8_t DS18B20_Init(void);//初始化DS18B20
short DS18B20_Get_Temp(void);//获取温度
void DS18B20_Start(void);//开始温度转换
void DS18B20_Write_Byte(uint8_t dat);//写入一个字节
uint8_t DS18B20_Read_Byte(void);//读出一个字节
uint8_t DS18B20_Read_Bit(void);//读出一个位
uint8_t DS18B20_Check(void);//检测是否存在DS18B20
void DS18B20_Rst(void);//复位DS18B20

void TempFilter_Init(void);// 初始化温度滤波器

short TempFilter_Update(short raw_temp);// 更新温度滤波值

// 温度滤波参数定义
#define MAX_TEMP_ERROR 500      // 最大温度偏差阈值(实际为5.00°C)
#define FILTER_ALPHA_NORMAL 20  // 正常情况下的权重系数(20表示0.2)
#define FILTER_ALPHA_FAST 50    // 温度变化剧烈时的权重系数(50表示0.5)
#define STABLE_THRESHOLD 10     // 温度稳定阈值(实际为0.10°C)
#define STABLE_SAMPLES 10       // 判断稳定所需的连续样本数
#define ALPHA_SCALE 100         // 权重系数缩放因子

typedef struct {
    short current_temp;         // 当前滤波后的温度值(放大100倍)
    short last_temp;            // 上次滤波后的温度值(放大100倍)
    uint8_t stable_count;       // 温度稳定计数器
    uint8_t alpha;              // 当前权重系数(范围0-100)
    uint8_t initialized;        // 滤波器初始化标志
} TempFilter;

extern TempFilter temp_filter;
#endif
















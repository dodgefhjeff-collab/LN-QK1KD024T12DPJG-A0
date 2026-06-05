/*
**----------------------------------文件信息------------------------------------
** 文件名称: DS18B20.c
** 创建人员: 胡兴明
** 创建日期: 2021
** 文档描述:
**
**----------------------------------版本信息------------------------------------
** 版本代号: V0.1
** 版本说明: 成熟通用版本
**
**------------------------------------------------------------------------------
*/

#include "ds18b20.h"
#include "delay.h"

TempFilter temp_filter;
// 初始化温度滤波器
void TempFilter_Init(void)
{
    memset(&temp_filter, 0, sizeof(TempFilter));
    temp_filter.alpha = FILTER_ALPHA_NORMAL;
    temp_filter.initialized = 0;
}

// 更新温度滤波值
short TempFilter_Update(short raw_temp)
{
    short deviation;
    short temp_diff;
    short filtered_temp;

    // 温度值范围检查，防止溢出
    if (raw_temp < -6000 || raw_temp > 12500)
    { // DS18B20理论范围-60°C~+125°C
        return temp_filter.current_temp;
    }

    // 首次初始化
    if (!temp_filter.initialized)
    {
        temp_filter.current_temp = raw_temp;
        temp_filter.last_temp = raw_temp;
        temp_filter.initialized = 1;
        return raw_temp;
    }

    // 计算原始温度与滤波温度的偏差
    deviation = (raw_temp > temp_filter.current_temp) ? (raw_temp - temp_filter.current_temp) : (temp_filter.current_temp - raw_temp);

    // 检测是否为异常值
    uint8_t is_outlier = (deviation > MAX_TEMP_ERROR);

    // 计算当前温度变化量
    temp_diff = (temp_filter.current_temp > temp_filter.last_temp) ? (temp_filter.current_temp - temp_filter.last_temp) : (temp_filter.last_temp - temp_filter.current_temp);

    // 动态调整权重系数
    if (temp_diff < STABLE_THRESHOLD)
    {
        temp_filter.stable_count++;
        // 温度稳定时使用较大的权重系数，对变化更敏感
        if (temp_filter.stable_count >= STABLE_SAMPLES)
        {
            temp_filter.alpha = FILTER_ALPHA_FAST;
        }
    }
    else
    {
        temp_filter.stable_count = 0;
        // 温度变化大时使用默认权重系数，减少波动
        temp_filter.alpha = FILTER_ALPHA_NORMAL;
    }

    // 保存上次温度值
    temp_filter.last_temp = temp_filter.current_temp;

    // 如果是异常值则丢弃，使用上一次的滤波值
    if (is_outlier)
    {
        return temp_filter.current_temp;
    }

    // 整数版本的指数加权移动平均计算
    filtered_temp = (temp_filter.alpha * raw_temp +
                     (ALPHA_SCALE - temp_filter.alpha) * temp_filter.current_temp) /
                    ALPHA_SCALE;

    temp_filter.current_temp = filtered_temp;
    return filtered_temp;
}

void DS18B20_IO_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;   
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOB, &GPIO_InitStructure);
}  
void DS18B20_IO_OUT(void) 
{

    GPIO_InitTypeDef GPIO_InitStructure;   
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;	
    GPIO_Init(GPIOB, &GPIO_InitStructure);	
}


//复位DS18B20
void DS18B20_Rst(void)
{
		
    DS18B20_IO_OUT(); 	//SET DQ OUTPUT
    DS18B20_DQ_OUT_L; 	//拉低DQ
    delay_us(750);    	//拉低750us
    DS18B20_DQ_OUT_H; 	//DQ=1
    delay_us(15);     	//15US
}
//等待DS18B20的回应
//返回1:未检测到DS18B20的存在
//返回0:存在
uint8_t DS18B20_Check(void)
{
    uint8_t retry=0;
    DS18B20_IO_IN();	//SET DQ INPUT
    while (DS18B20_DQ_IN&&retry<200)
    {
        retry++;
        delay_us(1);
    };
    if(retry>=200)return 1;
    else retry=0;
    while (!DS18B20_DQ_IN&&retry<240)
    {
        retry++;
        delay_us(1);
    };
    if(retry>=240)return 1;
    return 0;
}
//从DS18B20读取一个位
//返回值：1/0
uint8_t DS18B20_Read_Bit(void)
{
    uint8_t data;
    DS18B20_IO_OUT();	//SET DQ OUTPUT
    DS18B20_DQ_OUT_L;
    delay_us(2);
    DS18B20_DQ_OUT_H;
    DS18B20_IO_IN();	//SET DQ INPUT
    delay_us(12);
    if(DS18B20_DQ_IN)data=1;
    else data=0;
    delay_us(50);
    return data;
}
//从DS18B20读取一个字节
//返回值：读到的数据
uint8_t DS18B20_Read_Byte(void)
{
    uint8_t i,j,dat;
    dat=0;
    for (i=1; i<=8; i++)
    {
        j=DS18B20_Read_Bit();
        dat=(j<<7)|(dat>>1);
    }
    return dat;
}
//写一个字节到DS18B20
//dat：要写入的字节
void DS18B20_Write_Byte(uint8_t dat)
{
    uint8_t j;
    uint8_t testb;
    DS18B20_IO_OUT();	//SET DQ OUTPUT;
    for (j=1; j<=8; j++)
    {
        testb=dat&0x01;
        dat=dat>>1;
        if (testb)
        {
            DS18B20_DQ_OUT_L;	// Write 1
            delay_us(2);
            DS18B20_DQ_OUT_H;
            delay_us(60);
        }
        else
        {
            DS18B20_DQ_OUT_L;	// Write 0
            delay_us(60);
            DS18B20_DQ_OUT_H;
            delay_us(2);
        }
    }
}
//开始温度转换
void DS18B20_Start(void)
{
    DS18B20_Rst();
    DS18B20_Check();
    DS18B20_Write_Byte(0xcc);	// skip rom
    DS18B20_Write_Byte(0x44);	// convert
}

//初始化DS18B20的IO口 DQ 同时检测DS的存在
//返回1:不存在
//返回0:存在
uint8_t DS18B20_Init(void)
{
    DS18B20_IO_OUT();

    GPIO_SetBits(GPIOB,GPIO_Pin_6);

    DS18B20_Rst();

    return DS18B20_Check();
}
//从ds18b20得到温度值
//精度：0.01C
//返回值：温度值 （-550~1250）
short DS18B20_Get_Temp(void)
{
    uint8_t temp;
    uint8_t TL,TH;
    short tem;
    DS18B20_Start ();  			// ds1820 start convert
    DS18B20_Rst();
    DS18B20_Check();
    DS18B20_Write_Byte(0xcc);	// skip rom
    DS18B20_Write_Byte(0xbe);	// convert
    TL=DS18B20_Read_Byte(); 	// LSB
    TH=DS18B20_Read_Byte(); 	// MSB

    if(TH>7)
    {
        TH=~TH;
        TL=~TL;
        temp=0;					//温度为负
    } else temp=1;				//温度为正
    tem=TH; 					//获得高八位
    tem<<=8;
    tem+=TL;					//获得底八位
    tem=(float)tem*6.25;		//转换
    if(temp)return tem; 		//返回温度值
    else return -tem;
}





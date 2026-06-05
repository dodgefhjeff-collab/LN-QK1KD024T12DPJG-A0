#include "PmbusDrive.h"
#include "crc.h"
#include "delay.h"
#include <stdio.h>
#include <math.h>

uint8_t calculate_pec(uint8_t *data, uint8_t len);
static void I2C_Bus_Recovery(void);
static float pmbus_read_word_once(uint8_t com);

uint8_t ReadTheResults;
uint8_t PMBUS_Address = 0xBE;

// 【新增】重试次数配置
#define PMBUS_RETRY_COUNT  3

// 滤波器初始化
AdaptiveFilter vout_filter = {
    .param = PMBC_READ_VOUT,
    .last_filtered = 0.0f,
    .max_deviation_ratio = 0.2f,
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0
};

AdaptiveFilter vin_filter = {
    .param = PMBC_READ_VIN,
    .last_filtered = 220.0f,
    .max_deviation_ratio = 0.15f,
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0
};

AdaptiveFilter iout_filter = {
    .param = PMBC_READ_IOUT,
    .last_filtered = 0.0f,
    .max_deviation_ratio = 0.5f,
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0
};

/*********************************************************************************************************
** GPIO配置函数
********************************************************************************************************/
void GPIO_IIC_OF_PMBUS_Init(void)
{
    PMBUS_PMBUS_SDA_OUT_Cfg();
    PMBUS_SCL_OUT_Cfg();
}

void PMBUS_PMBUS_SDA_OUT_Cfg(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SDA_Pin;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_Init(PMBUS_GPIO_SDA_Port, &GPIO_InitStructure);
}

void PMBUS_SDA_IN_Cfg(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SDA_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(PMBUS_GPIO_SDA_Port, &GPIO_InitStructure);
}

void PMBUS_SCL_OUT_Cfg(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SCL_Pin;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;
    GPIO_Init(PMBUS_GPIO_SCL_Port, &GPIO_InitStructure);
}

void PMBUS_SCL_IN_Cfg(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SCL_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(PMBUS_GPIO_SCL_Port, &GPIO_InitStructure);
}

/*********************************************************************************************************
** 【新增】总线恢复函数 - 当总线卡死时尝试恢复
********************************************************************************************************/
static void I2C_Bus_Recovery(void)
{
    uint8_t i;
    
    GPIO_IIC_OF_PMBUS_Init();
    
    // 释放SDA
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    
    // 发送9个时钟脉冲，让从机释放总线
    for (i = 0; i < 9; i++)
    {
        GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
        delay_us(DL_L);
        GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
        delay_us(DL_L);
    }
    
    // 发送停止条件
    GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_L);
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_L);
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_L);
}

/*********************************************************************************************************
** 【优化】等待SCL释放（时钟拉伸支持）
********************************************************************************************************/
static uint8_t Wait_SCL_High(void)
{
    uint16_t timeout = 2000;  // 增加超时时间
    
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(2);  // 短暂等待上升沿
    
    while (!GPIO_ReadInputDataBit(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin))
    {
        delay_us(1);
        if (--timeout == 0)
        {
            return 1;
        }
    }
    return 0;
}

/*********************************************************************************************************
** 【优化】检查总线是否空闲
********************************************************************************************************/
static uint8_t I2C_Bus_Busy(void)
{
    PMBUS_SDA_IN_Cfg();
    delay_us(5);
    
    // SDA和SCL都应该为高
    if (!PMBUS_READ_SDA_SMB || !GPIO_ReadInputDataBit(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin))
    {
        return 1;  // 总线忙
    }
    return 0;
}

/*********************************************************************************************************
** I2C起始信号
********************************************************************************************************/
void I2C_Of_PMBus_Start(void)
{
    GPIO_IIC_OF_PMBUS_Init();
    
    // 确保总线空闲
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_L);
    
    // 检查SCL是否真的高
    if (!GPIO_ReadInputDataBit(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin))
    {
        delay_us(DL_L);  // 额外等待
    }
    
    // 起始条件：SCL高时SDA下降沿
    GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_L);
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
}

/*********************************************************************************************************
** I2C停止信号
********************************************************************************************************/
void I2C_Of_PMBus_Stop(void)
{
    GPIO_IIC_OF_PMBUS_Init();
    
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_L);
    
    // 停止条件：SCL高时SDA上升沿
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_L);
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_L);  // 总线空闲时间
}

/*********************************************************************************************************
** 【优化】等待ACK - 增强稳定性
********************************************************************************************************/
uint8_t I2C_Of_PMBus_WaitAck(void)
{
    uint16_t timeout = 0;
    
    // 释放SDA让从机控制
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    PMBUS_SDA_IN_Cfg();
    delay_us(DL_S);
    
    // 拉高SCL
    if (Wait_SCL_High())
    {
        GPIO_IIC_OF_PMBUS_Init();
        return 1;
    }
    delay_us(DL_S);  // 等待数据稳定
    
    // 检测ACK（SDA低为ACK）
    while (PMBUS_READ_SDA_SMB)
    {
        delay_us(2);
        timeout++;
        if (timeout > 100)  // 约200us超时
        {
            GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
            GPIO_IIC_OF_PMBUS_Init();
            return 1;
        }
    }
    
    // 拉低SCL结束时钟周期
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
    
    return 0;
}

/*********************************************************************************************************
** 主机发送NACK
********************************************************************************************************/
void I2C_Of_PMBus_MNack(void)
{
    GPIO_IIC_OF_PMBUS_Init();
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);  // SDA高=NACK
    delay_us(DL_S);
    
    Wait_SCL_High();
    delay_us(DL_L);
    
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
}

/*********************************************************************************************************
** 主机发送ACK
********************************************************************************************************/
void I2C_Of_PMBus_MAck(void)
{
    GPIO_IIC_OF_PMBUS_Init();
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    
    GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);  // SDA低=ACK
    delay_us(DL_S);
    
    Wait_SCL_High();
    delay_us(DL_L);
    
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
}

/*********************************************************************************************************
** 【优化】写一个字节 - 更稳定的时序
********************************************************************************************************/
void I2C_Of_PMBus_WriteByte(uint8_t dat)
{
    uint8_t i;
    
    GPIO_IIC_OF_PMBUS_Init();
    
    for (i = 0; i < 8; i++)
    {
        GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
        
        // SCL低时设置SDA
        if (dat & 0x80)
            GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
        else
            GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
        
        delay_us(DL_S);  // 数据建立时间
        
        dat <<= 1;
        
        // SCL高
        Wait_SCL_High();
        delay_us(DL_L);  // 数据保持时间
    }
    
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
}

/*********************************************************************************************************
** 【优化】读一个字节 - 改进采样时机
********************************************************************************************************/
uint8_t I2C_Of_PMBus_ReadByte(void)
{
    uint8_t i;
    uint8_t dat = 0;
    
    // SDA设为输入，释放总线
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    PMBUS_SDA_IN_Cfg();
    delay_us(DL_S);
    
    for (i = 0; i < 8; i++)
    {
        dat <<= 1;
        
        GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
        delay_us(DL_L);
        
        // SCL高
        if (Wait_SCL_High())
        {
            return 0xFF;
        }
        delay_us(DL_S);  // 等待稳定后采样
        
        // 采样SDA
        if (PMBUS_READ_SDA_SMB)
        {
            dat |= 0x01;
        }
        delay_us(DL_S);
    }
    
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
    
    return dat;
}

/*********************************************************************************************************
** 数据格式转换函数
********************************************************************************************************/
float FixedIndexLinear(uint8_t L, uint8_t H)
{
    uint16_t HL = ((uint16_t)H << 8) | L;
    return (float)HL * 0.001953125f;  // 2^(-9)
}

float linear(uint8_t lsb, uint8_t msb)
{
    uint16_t raw_data;
    int8_t exp;
    int16_t mantissa;

    raw_data = ((uint16_t)msb << 8) | lsb;

    exp = (int8_t)(raw_data >> 11);
    if (exp & 0x10)
        exp |= 0xE0;

    mantissa = (int16_t)(raw_data & 0x07FF);
    if (mantissa & 0x0400)
        mantissa |= 0xF800;

    if (exp >= 0)
        return (float)mantissa * (float)(1 << exp);
    else
        return (float)mantissa / (float)(1 << (-exp));
}

/*********************************************************************************************************
** PEC计算
********************************************************************************************************/
uint8_t calculate_pec(uint8_t *data, uint8_t len) 
{
    uint8_t crc = 0x00;
    uint8_t i, j;
    
    for (i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (j = 0; j < 8; j++)
        {
            if (crc & 0x80)
                crc = (crc << 1) ^ 0x07;
            else
                crc <<= 1;
        }
    }
    return crc;
}

/*********************************************************************************************************
** PMBus写操作
********************************************************************************************************/
uint8_t pmbus_write(uint8_t *PMBUS_COM, uint8_t length)
{
    uint8_t check[10];
    uint8_t count = 1;
    
    check[0] = PMBUS_Address;
    
    I2C_Of_PMBus_Start();
    I2C_Of_PMBus_WriteByte(PMBUS_Address);
    if (I2C_Of_PMBus_WaitAck() == 1)
        return 0;
    
    while (length--)
    {
        check[count++] = *PMBUS_COM;
        I2C_Of_PMBus_WriteByte(*PMBUS_COM++);
        if (I2C_Of_PMBus_WaitAck() == 1)
            return 0;
    }
    
    I2C_Of_PMBus_WriteByte(crc8(check, count));
    if (I2C_Of_PMBus_WaitAck() == 1)
        return 0;
    
    I2C_Of_PMBus_Stop();
    return 1;
}

/*********************************************************************************************************
** PMBus读一个字节
********************************************************************************************************/
uint8_t pmbus_read_byte(uint8_t com)
{
    uint8_t check[5];
    
    check[0] = PMBUS_Address;
    check[1] = com;
    check[2] = PMBUS_Address | 1;

    ReadTheResults = 0;

    I2C_Of_PMBus_Start();
    I2C_Of_PMBus_WriteByte(PMBUS_Address);
    if (I2C_Of_PMBus_WaitAck() == 1)
        return 0;
    
    I2C_Of_PMBus_WriteByte(com);
    if (I2C_Of_PMBus_WaitAck() == 1)
        return 0;

    I2C_Of_PMBus_Start();
    I2C_Of_PMBus_WriteByte(PMBUS_Address | 1);
    if (I2C_Of_PMBus_WaitAck() == 1)
        return 0;

    check[3] = I2C_Of_PMBus_ReadByte();
    I2C_Of_PMBus_MAck();

    check[4] = I2C_Of_PMBus_ReadByte();
    I2C_Of_PMBus_MNack();

    I2C_Of_PMBus_Stop();

    if (crc8(check, 4) == check[4])
    {
        ReadTheResults = 1;
        return check[3];
    }
    return 0;
}

/*********************************************************************************************************
** 【内部】PMBus读一个字（单次，不重试）
********************************************************************************************************/
static float pmbus_read_word_once(uint8_t com)
{
    uint8_t check[6];
    
    check[0] = PMBUS_Address;
    check[1] = com;
    check[2] = PMBUS_Address | 1;

    // 第一阶段：发送地址和命令
    I2C_Of_PMBus_Start();
    
    I2C_Of_PMBus_WriteByte(PMBUS_Address);
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        I2C_Of_PMBus_Stop();
        return -1.0f;
    }
    
    I2C_Of_PMBus_WriteByte(com);
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        I2C_Of_PMBus_Stop();
        return -1.0f;
    }

    // 第二阶段：重复起始，读数据
    delay_us(DL_S);
    I2C_Of_PMBus_Start();

    I2C_Of_PMBus_WriteByte(PMBUS_Address | 1);
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        I2C_Of_PMBus_Stop();
        return -1.0f;
    }

    check[3] = I2C_Of_PMBus_ReadByte();  // 数据低字节
    I2C_Of_PMBus_MAck();

    check[4] = I2C_Of_PMBus_ReadByte();  // 数据高字节
    I2C_Of_PMBus_MAck();

    check[5] = I2C_Of_PMBus_ReadByte();  // PEC
    I2C_Of_PMBus_MNack();

    I2C_Of_PMBus_Stop();

    // PEC校验
    if (calculate_pec(check, 5) == check[5])
    {
        if (com == PMBC_READ_VOUT)
            return FixedIndexLinear(check[3], check[4]);
        else
            return linear(check[3], check[4]);
    }
    
    return -1.0f;
}

/*******************************************************************************
** 【优化】PMBus读一个字 - 带重试机制
********************************************************************************/
float pmbus_read_word(uint8_t com)
{
    uint8_t retry;
    float result;
    
    ReadTheResults = 0;
    
    for (retry = 0; retry < PMBUS_RETRY_COUNT; retry++)
    {
        // 首次失败后尝试总线恢复
        if (retry > 0)
        {
            I2C_Bus_Recovery();
            delay_us(100);
        }
        
        // 检查总线是否忙
        if (I2C_Bus_Busy())
        {
            I2C_Bus_Recovery();
            delay_us(100);
        }
        
        result = pmbus_read_word_once(com);
        
        if (result >= 0)
        {
            ReadTheResults = 1;
            return result;
        }
        
        delay_us(50);  // 短暂等待后重试
    }
    
    return -1.0f;
}

/*******************************************************************************
** 滤波函数
********************************************************************************/
float adaptive_filter(AdaptiveFilter *filter, float new_val) 
{
    float w, filtered;
    
    if (new_val < 0)
        return filter->last_filtered;

    if (!filter->is_initialized)
    {
        filter->last_filtered = new_val;
        filter->is_initialized = 1;
        return new_val;
    }

    w = calculate_weight(filter, new_val);
    filtered = new_val * w + filter->last_filtered * (1.0f - w);
    filter->last_filtered = filtered;

    return filtered;
}

float calculate_weight(AdaptiveFilter *filter, float new_val) 
{
    float deviation, ratio, w;
    
    if (!filter->is_initialized)
        return filter->max_weight;

    if (filter->last_filtered == 0)
        deviation = fabs(new_val);
    else
        deviation = fabs(new_val - filter->last_filtered) / filter->last_filtered;

    if (deviation <= filter->max_deviation_ratio)
        return filter->max_weight;
    
    ratio = 1.0f - (deviation - filter->max_deviation_ratio) / (5.0f * filter->max_deviation_ratio);
    w = filter->max_weight * ratio;
    return (w < filter->min_weight) ? filter->min_weight : w;
}

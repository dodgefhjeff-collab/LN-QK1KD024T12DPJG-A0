#include "PmbusDrive.h"
#include "crc.h"
#include "delay.h"
#include <stdio.h>
#include <math.h>

uint8_t calculate_pec(uint8_t *data, uint8_t len);
uint8_t ReadTheResults;
uint8_t PMBUS_Address = 0xBE;  // 7位地址0x5F左移1位后的值

// 初始化滤波器
AdaptiveFilter vout_filter = 
{
    .param = PMBC_READ_VOUT,
    .last_filtered = 0.0f,
    .max_deviation_ratio = 0.2f,
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0
};

AdaptiveFilter vin_filter = 
{
    .param = PMBC_READ_VIN,
    .last_filtered = 220.0f,
    .max_deviation_ratio = 0.15f,
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0
};

AdaptiveFilter iout_filter = 
{
    .param = PMBC_READ_IOUT,
    .last_filtered = 0.0f,
    .max_deviation_ratio = 0.5f,
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0
};

/*********************************************************************************************************
** 函数名称: GPIO_IIC_OF_PMBUS_Init
** 功能描述: 配置I2C的IO口,SDA SCL 引脚配置成输出模式
********************************************************************************************************/
void GPIO_IIC_OF_PMBUS_Init(void)
{
    PMBUS_PMBUS_SDA_OUT_Cfg();
    PMBUS_SCL_OUT_Cfg();
}

/*********************************************************************************************************
** 函数名称: PMBUS_PMBUS_SDA_OUT_Cfg
** 功能描述: 配置I2C的SDA引脚输出(开漏)
********************************************************************************************************/
void PMBUS_PMBUS_SDA_OUT_Cfg(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SDA_Pin;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;     // 开漏输出
    GPIO_Init(PMBUS_GPIO_SDA_Port, &GPIO_InitStructure);
}

/*********************************************************************************************************
** 函数名称: PMBUS_SDA_IN_Cfg
** 功能描述: 配置I2C的SDA引脚输入
** 修复: 使用上拉输入而非浮空输入，提高信号稳定性
********************************************************************************************************/
void PMBUS_SDA_IN_Cfg(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SDA_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 【修复】改为上拉输入，提高稳定性
    GPIO_Init(PMBUS_GPIO_SDA_Port, &GPIO_InitStructure);
}

/*********************************************************************************************************
** 函数名称: PMBUS_SCL_OUT_Cfg
** 功能描述: 配置I2C的SCL引脚输出(开漏，支持时钟拉伸)
** 修复: 改为开漏输出以支持时钟拉伸
********************************************************************************************************/
void PMBUS_SCL_OUT_Cfg(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SCL_Pin;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;  // 【修复】改为开漏输出，支持时钟拉伸
    GPIO_Init(PMBUS_GPIO_SCL_Port, &GPIO_InitStructure);
}

/*********************************************************************************************************
** 函数名称: PMBUS_SCL_IN_Cfg
** 功能描述: 配置I2C的SCL引脚输入
********************************************************************************************************/
void PMBUS_SCL_IN_Cfg(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SCL_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;  // 上拉输入
    GPIO_Init(PMBUS_GPIO_SCL_Port, &GPIO_InitStructure);
}

/*********************************************************************************************************
** 函数名称: Wait_SCL_High
** 功能描述: 【新增】等待SCL释放（时钟拉伸支持）
** 返回: 0-成功; 1-超时
********************************************************************************************************/
static uint8_t Wait_SCL_High(void)
{
    uint16_t timeout = 1000;  // 超时计数
    
    // 释放SCL（设为高）
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    
    // 等待SCL实际变高（从机可能拉低进行时钟拉伸）
    while (!GPIO_ReadInputDataBit(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin))
    {
        delay_us(1);
        if (--timeout == 0)
        {
            return 1;  // 超时
        }
    }
    return 0;
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_Start
** 功能描述: 启动信号
********************************************************************************************************/
void I2C_Of_PMBus_Start(void)
{
    GPIO_IIC_OF_PMBUS_Init();
    
    // 确保SDA和SCL都为高
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_L);
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_L);
    
    // SCL高时，SDA从高变低 = 起始条件
    GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_L);
    
    // 拉低SCL，准备传输
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_Stop
** 功能描述: 停止信号
********************************************************************************************************/
void I2C_Of_PMBus_Stop(void)
{
    GPIO_IIC_OF_PMBUS_Init();
    
    // 确保SCL低
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    // SDA先拉低
    GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_L);
    
    // SCL高
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_L);
    
    // SCL高时，SDA从低变高 = 停止条件
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_ms(2);  // 总线空闲时间
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_WaitAck
** 功能描述: 等待从机ACK应答
** 返回: 0-收到ACK; 1-超时/NACK
** 修复: 增加延时和更合理的超时机制
********************************************************************************************************/
uint8_t I2C_Of_PMBus_WaitAck(void)
{
    uint16_t timeout = 0;
    
    // 释放SDA（主机停止驱动，让从机控制）
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    PMBUS_SDA_IN_Cfg();  // SDA改为输入模式
    delay_us(DL_S);
    
    // 拉高SCL，等待时钟拉伸
    if (Wait_SCL_High())
    {
        I2C_Of_PMBus_Stop();
        return 1;  // 时钟拉伸超时
    }
    delay_us(DL_S);
    
    // 检测SDA状态（低=ACK，高=NACK）
    while (PMBUS_READ_SDA_SMB)
    {
        delay_us(2);  // 【修复】增加延时
        timeout++;
        if (timeout > 500)  // 【修复】合理的超时值
        {
            I2C_Of_PMBus_Stop();
            return 1;  // NACK或超时
        }
    }
    
    // 拉低SCL，结束这个时钟周期
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
    
    return 0;  // 收到ACK
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_MNack
** 功能描述: 主机发送NACK（不应答）
********************************************************************************************************/
void I2C_Of_PMBus_MNack(void)
{
    GPIO_IIC_OF_PMBUS_Init();
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    
    // SDA高 = NACK
    GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_S);
    
    // 拉高SCL
    if (Wait_SCL_High())
    {
        return;  // 时钟拉伸超时
    }
    delay_us(DL_L);
    
    // 拉低SCL
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_MAck
** 功能描述: 主机发送ACK（应答）
********************************************************************************************************/
void I2C_Of_PMBus_MAck(void)
{
    GPIO_IIC_OF_PMBUS_Init();
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    
    // SDA低 = ACK
    GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    delay_us(DL_S);
    
    // 拉高SCL
    if (Wait_SCL_High())
    {
        return;  // 时钟拉伸超时
    }
    delay_us(DL_L);
    
    // 拉低SCL
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_WriteByte
** 功能描述: 写一个字节
** 修复: 优化时序，增加时钟拉伸支持
********************************************************************************************************/
void I2C_Of_PMBus_WriteByte(uint8_t dat)
{
    uint8_t i;
    
    GPIO_IIC_OF_PMBUS_Init();
    
    for (i = 0; i < 8; i++)
    {
        // SCL低时改变SDA
        GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
        delay_us(DL_S);
        
        // 输出数据位（MSB first）
        if (dat & 0x80)
            GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
        else
            GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
        
        dat <<= 1;
        delay_us(DL_S);
        
        // 拉高SCL（支持时钟拉伸）
        if (Wait_SCL_High())
        {
            return;  // 超时
        }
        delay_us(DL_L);
    }
    
    // 最后拉低SCL
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_ReadByte
** 功能描述: 读一个字节
** 修复: 优化时序，在SCL高电平稳定后采样
********************************************************************************************************/
uint8_t I2C_Of_PMBus_ReadByte(void)
{
    uint8_t i;
    uint8_t dat = 0;
    
    // SDA改为输入模式
    PMBUS_SDA_IN_Cfg();
    delay_us(DL_S);
    
    for (i = 0; i < 8; i++)
    {
        // SCL低
        GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
        delay_us(DL_L);
        
        // 拉高SCL（支持时钟拉伸）
        if (Wait_SCL_High())
        {
            return 0xFF;  // 超时返回无效值
        }
        delay_us(DL_S);  // 【修复】等待信号稳定后再采样
        
        // 采样SDA（MSB first）
        dat <<= 1;
        if (PMBUS_READ_SDA_SMB)
        {
            dat |= 0x01;
        }
        delay_us(DL_S);
    }
    
    // 最后拉低SCL
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_S);
    
    return dat;
}

/*********************************************************************************************************
** 函数名称: FixedIndexLinear
** 功能描述: 线性数据格式（固定指数，用于VOUT）
********************************************************************************************************/
float FixedIndexLinear(uint8_t L, uint8_t H)
{
    uint16_t HL;
    float X;
    HL = ((uint16_t)H << 8) | L;
    X = (float)HL * 0.001953125f;  // 2^(-9) = 0.001953125，避免pow函数
    return X;
}

/*********************************************************************************************************
** 函数名称: linear
** 功能描述: 线性数据格式（可变指数）
** 修复: 提高浮点计算精度
********************************************************************************************************/
float linear(uint8_t lsb, uint8_t msb)
{
    uint16_t raw_data;
    int8_t exp;
    int16_t mantissa;
    float result;

    // 合并高低字节
    raw_data = ((uint16_t)msb << 8) | lsb;

    // 取5位指数（高5位）并进行符号扩展
    exp = (int8_t)(raw_data >> 11);
    if (exp & 0x10)
    {
        exp |= 0xE0;  // 符号扩展为8位
    }

    // 取11位尾数（低11位）并进行符号扩展
    mantissa = (int16_t)(raw_data & 0x07FF);
    if (mantissa & 0x0400)
    {
        mantissa |= 0xF800;  // 符号扩展为16位
    }

    // 【修复】计算实际值，提高精度
    if (exp >= 0)
    {
        result = (float)mantissa * (float)(1 << exp);
    }
    else
    {
        // 负指数：用浮点除法避免精度丢失
        result = (float)mantissa / (float)(1 << (-exp));
    }

    return result;
}

/*********************************************************************************************************
** 函数名称: pmbus_write
** 功能描述: PMBus写操作
********************************************************************************************************/
uint8_t pmbus_write(uint8_t *PMBUS_COM, uint8_t length)
{
    uint8_t check[10];
    uint8_t count = 1;
    
    check[0] = PMBUS_Address;  // 写地址（已包含R/W=0）
    
    I2C_Of_PMBus_Start();
    I2C_Of_PMBus_WriteByte(PMBUS_Address);
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        return 0;
    }
    
    while (length--)
    {
        check[count++] = *PMBUS_COM;
        I2C_Of_PMBus_WriteByte(*PMBUS_COM++);
        if (I2C_Of_PMBus_WaitAck() == 1)
        {
            return 0;
        }
    }
    
    // 发送PEC
    I2C_Of_PMBus_WriteByte(crc8(check, count));
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        return 0;
    }
    
    I2C_Of_PMBus_Stop();
    return 1;
}

/*********************************************************************************************************
** 函数名称: pmbus_read_byte
** 功能描述: PMBus读一个字节
********************************************************************************************************/
uint8_t pmbus_read_byte(uint8_t com)
{
    uint8_t check[5];
    
    check[0] = PMBUS_Address;      // 写地址
    check[1] = com;                // 命令
    check[2] = PMBUS_Address | 1;  // 读地址

    ReadTheResults = 0;

    // 第一阶段：发送地址和命令
    I2C_Of_PMBus_Start();
    I2C_Of_PMBus_WriteByte(PMBUS_Address);
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        return 0;
    }
    
    I2C_Of_PMBus_WriteByte(com);
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        return 0;
    }

    // 第二阶段：重复起始，读数据
    I2C_Of_PMBus_Start();
    I2C_Of_PMBus_WriteByte(PMBUS_Address | 1);
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        return 0;
    }

    check[3] = I2C_Of_PMBus_ReadByte();
    I2C_Of_PMBus_MAck();

    check[4] = I2C_Of_PMBus_ReadByte();  // PEC
    I2C_Of_PMBus_MNack();

    I2C_Of_PMBus_Stop();

    // 验证PEC
    if (crc8(check, 4) == check[4])
    {
        ReadTheResults = 1;
        return check[3];
    }
    else
    {
        return 0;
    }
}

/*******************************************************************************
** 函数名称: pmbus_read_word
** 功能描述: PMBus读一个字（2字节）
** 【关键修复】移除了错误的写阶段PEC发送，修正PEC校验数据
********************************************************************************/
float pmbus_read_word(uint8_t com)
{
    uint8_t check[6];
    
    check[0] = PMBUS_Address;      // 写地址
    check[1] = com;                // 命令
    check[2] = PMBUS_Address | 1;  // 读地址

    ReadTheResults = 0;

    // ========== 第一阶段：发送从机地址(写)和命令 ==========
    I2C_Of_PMBus_Start();
    
    I2C_Of_PMBus_WriteByte(PMBUS_Address);  // 发送写地址
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        I2C_Of_PMBus_Stop();
        return -1.0f;
    }
    
    I2C_Of_PMBus_WriteByte(com);  // 发送命令
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        I2C_Of_PMBus_Stop();
        return -1.0f;
    }

    // 【关键修复】删除了这里错误的PEC发送！
    // 标准PMBus Read Word协议在写阶段不发送PEC

    // ========== 第二阶段：重复起始，读取数据 ==========
    delay_us(DL_L);  // 给从机一点准备时间
    I2C_Of_PMBus_Start();  // 重复起始条件

    I2C_Of_PMBus_WriteByte(PMBUS_Address | 1);  // 发送读地址
    if (I2C_Of_PMBus_WaitAck() == 1)
    {
        I2C_Of_PMBus_Stop();
        return -1.0f;
    }

    check[3] = I2C_Of_PMBus_ReadByte();  // 数据低字节
    I2C_Of_PMBus_MAck();

    check[4] = I2C_Of_PMBus_ReadByte();  // 数据高字节
    I2C_Of_PMBus_MAck();

    check[5] = I2C_Of_PMBus_ReadByte();  // PEC字节
    I2C_Of_PMBus_MNack();

    I2C_Of_PMBus_Stop();

    // ========== PEC校验 ==========
    // 【关键修复】正确的PEC计算：CRC8(写地址, 命令, 读地址, 数据低, 数据高)
    // check[0..4] 共5个字节参与计算
    if (calculate_pec(check, 5) == check[5])
    {
        ReadTheResults = 1;
        
        if (com == PMBC_READ_VOUT)
        {
            return FixedIndexLinear(check[3], check[4]);
        }
        else
        {
            return linear(check[3], check[4]);
        }
    }
    else
    {
        return -1.0f;  // PEC校验失败
    }
}

/*******************************************************************************
** 函数名称: calculate_pec
** 功能描述: 计算PMBus PEC (CRC-8)
********************************************************************************/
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
            {
                crc = (crc << 1) ^ 0x07;  // 多项式 x^8 + x^2 + x + 1
            }
            else
            {
                crc <<= 1;
            }
        }
    }
    return crc;
}

/*******************************************************************************
** 函数名称: adaptive_filter
** 功能描述: 自适应加权滤波
********************************************************************************/
float adaptive_filter(AdaptiveFilter *filter, float new_val) 
{
    float w;
    float filtered;
    
    // 无效值，返回历史值
    if (new_val < 0)
    {
        return filter->last_filtered;
    }

    // 首次有效采集
    if (!filter->is_initialized)
    {
        filter->last_filtered = new_val;
        filter->is_initialized = 1;
        return new_val;
    }

    // 计算权重
    w = calculate_weight(filter, new_val);

    // 加权融合
    filtered = new_val * w + filter->last_filtered * (1.0f - w);

    // 更新历史值
    filter->last_filtered = filtered;

    return filtered;
}

/*******************************************************************************
** 函数名称: calculate_weight
** 功能描述: 计算新数据权重
********************************************************************************/
float calculate_weight(AdaptiveFilter *filter, float new_val) 
{
    float deviation;
    float ratio;
    float w;
    
    if (!filter->is_initialized)
    {
        return filter->max_weight;
    }

    // 计算偏差
    if (filter->last_filtered == 0)
    {
        deviation = fabs(new_val - filter->last_filtered);
    }
    else
    {
        deviation = fabs(new_val - filter->last_filtered) / filter->last_filtered;
    }

    // 根据偏差计算权重
    if (deviation <= filter->max_deviation_ratio)
    {
        return filter->max_weight;
    }
    else
    {
        ratio = 1.0f - (deviation - filter->max_deviation_ratio) / (5.0f * filter->max_deviation_ratio);
        w = filter->max_weight * ratio;
        return (w < filter->min_weight) ? filter->min_weight : w;
    }
}

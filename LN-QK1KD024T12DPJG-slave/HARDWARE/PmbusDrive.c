#include "PmbusDrive.h"
#include "crc.h"
#include "delay.h"
#include <stdio.h>
#include <math.h>
 uint8_t calculate_pec(uint8_t *data, uint8_t len) ; 
uint8_t ReadTheResults;
uint8_t PMBUS_Address = 0Xbe;

// 初始化
AdaptiveFilter vout_filter = 
{
    .param = PMBC_READ_VOUT,
    .last_filtered = 0.0f,
    .max_deviation_ratio = 0.2f,  // 输出电压允许±20%波动
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0
};

AdaptiveFilter vin_filter = 
{
    .param = PMBC_READ_VIN,
    .last_filtered = 220.0f,
    .max_deviation_ratio = 0.15f, // 输入电压允许±15%波动
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0
};

AdaptiveFilter iout_filter = 
{
    .param = PMBC_READ_IOUT,
    .last_filtered = 0.0f,
    .max_deviation_ratio = 0.5f, // 输出电流允许±50%波动
    .min_weight = 0.1f,
    .max_weight = 0.8f,
    .is_initialized = 0 // 初始未初始化
};




/*********************************************************************************************************
** 函数名称: GPIO_IIC_OF_PMBUS_Init
** 功能描述: 配置I2C的IO口,SDA SCL 引脚配置成输出模式
** 输　  入: 无
** 输　  出: 无
********************************************************************************************************/
void GPIO_IIC_OF_PMBUS_Init(void)
{
  PMBUS_PMBUS_SDA_OUT_Cfg();
  PMBUS_SCL_OUT_Cfg();
}

/*********************************************************************************************************
** 函数名称: PMBUS_PMBUS_SDA_OUT_Cfg
** 功能描述: 配置I2C的SDA引脚输出
** 输　  入: 无
** 输　  出: 无
********************************************************************************************************/
void PMBUS_PMBUS_SDA_OUT_Cfg(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
  GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SDA_Pin; //
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_OD;     // 开漏输出
  GPIO_Init(PMBUS_GPIO_SDA_Port, &GPIO_InitStructure); // 初始化
}

/*********************************************************************************************************
** 函数名称: PMBUS_SDA_IN_Cfg
** 功能描述: 配置I2C的SDA引脚输入
** 输　  入: 无
** 输　  出: 无
********************************************************************************************************/
void PMBUS_SDA_IN_Cfg(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
  GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SDA_Pin; //
  // GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
  GPIO_Init(PMBUS_GPIO_SDA_Port, &GPIO_InitStructure);  // 初始化
}

/*********************************************************************************************************
** 函数名称: PMBUS_SCL_OUT_Cfg
** 功能描述: 配置I2C的SCL引脚输出
** 输　  入: 无
** 输　  出: 无
********************************************************************************************************/
void PMBUS_SCL_OUT_Cfg(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SCL_Pin; //
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;     // 推挽输出
  GPIO_Init(PMBUS_GPIO_SCL_Port, &GPIO_InitStructure); // 初始化
}

/*********************************************************************************************************
** 函数名称: PMBUS_SCL_IN_Cfg
** 功能描述: 配置I2C的SCL引脚输入
** 输　  入: 无
** 输　  出: 无
********************************************************************************************************/
void PMBUS_SCL_IN_Cfg(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  GPIO_InitStructure.GPIO_Pin = PMBUS_GPIO_SCL_Pin; //
  // GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
  GPIO_Init(PMBUS_GPIO_SCL_Port, &GPIO_InitStructure);  // 初始化
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_Start
** 功能描述: 启动
** 输　  入: 无
** 输　  出: 无
********************************************************************************************************/
void I2C_Of_PMBus_Start(void)
{

  GPIO_IIC_OF_PMBUS_Init(); // 把 SDA SCL 引脚配置成输出模式
  GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
  delay_us(DL_L);
  GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
  delay_us(DL_L);
  GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
  delay_us(DL_L);
  GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin); // 钳住I2C总线，准备发送或接收数据
  delay_us(DL_S);                                          // Start命令完成后，在延时4us
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_Stop
** 功能描述: 停止
** 输　  入: 无
** 输　  出: 无
********************************************************************************************************/
void I2C_Of_PMBus_Stop(void)
{
  GPIO_IIC_OF_PMBUS_Init(); // 把 SDA SCL 引脚配置成输出模式
                            //    delay_us(DL_L);
  GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
  GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
  delay_us(DL_L);
  GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
  delay_us(DL_L);
  GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
  delay_ms(2);
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_WaitAck
** 功能描述: 需应答
** 输　  入: 无
** 输　  出: 0-正常；1-故障
********************************************************************************************************/
u8 I2C_Of_PMBus_WaitAck(void)
{
  u8 ucErrTime = 0;
  PMBUS_SCL_OUT_Cfg(); // 把 SCL 引脚配置成输出模式

  GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin); // 拉高SDA，释放SDA，等待从机将其拉低

  PMBUS_SDA_IN_Cfg(); // 把 SDA 引脚配置成输入模式

  delay_us(DL_L);
  GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
  delay_us(100);
  while (PMBUS_READ_SDA_SMB)
  {
    ucErrTime++;
    if (ucErrTime > 250)
    {
      I2C_Of_PMBus_Stop();
      return 1;
    }
  }
  GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin); // 拉低时钟信号，等待写操作或者停止操作
 delay_us(DL_L);
  return 0;
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_WaitAck
** 功能描述: 需应答
** 输　  入: 无
** 输　  出: 0-正常；1-故障
**********************************************************************************************************/
void I2C_Of_PMBus_MNack(void)
{
  GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
  GPIO_IIC_OF_PMBUS_Init(); // 把 SDA SCL 引脚配置成输出模式
  GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
  delay_us(DL_L);
  GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
  delay_us(DL_L);
  GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
}

/*********************************************************************************************************
** 函数名称: I2C_Nack
** 功能描述: 无需应答
** 输　  入: 无
** 输　  出: 无
********************************************************************************************************/
void I2C_Of_PMBus_MAck(void)
{
  GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
  GPIO_IIC_OF_PMBUS_Init(); // 把 SDA SCL 引脚配置成输出模式
  GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
  delay_us(DL_L);
  GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
  delay_us(DL_L);
  GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_WriteByte
** 功能描述: 单字节写函数
** 输　  入: 待写数据 dat
** 输　  出: 无
********************************************************************************************************/
void I2C_Of_PMBus_WriteByte(u8 dat)
{
  u8 i = 8;
  GPIO_IIC_OF_PMBUS_Init(); // 把 SDA SCL 引脚配置成输出模式
                            //      GPIO_ResetBits(PMBUS_GPIO_SCL_Port,PMBUS_GPIO_SCL_Pin);//拉低时钟开始数据传输
  while (i--)
  {
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin); // 拉低时钟继续数据传输
    if (dat & 0x80)
      GPIO_SetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);
    else
      GPIO_ResetBits(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin);

    dat = dat << 1;
    delay_us(DL_S);
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_L); //
  }
  GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin); // 拉低时钟,等待从机Ack信号
}

/*********************************************************************************************************
** 函数名称: I2C_Of_PMBus_ReadByte
** 功能描述: 单字节读函数
** 输　  入: 无
** 输　  出: 数据
********************************************************************************************************/

u8 I2C_Of_PMBus_ReadByte(void)
{
  u8 i = 8;
  u8 dat = 0;
  PMBUS_SDA_IN_Cfg(); // 把 SDA 引脚配置成输入模式
  delay_us(DL_L);
  while (i--)
  {
    GPIO_ResetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    delay_us(DL_L);
    GPIO_SetBits(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin);
    dat = dat << 1;
    if (PMBUS_READ_SDA_SMB)
      dat++;
    delay_us(DL_S);
  }
  return dat;
}
/*********************************************************************************************************
** 函数名称: linear
** 功能描述: 线性数据格式，固定指数-9
** 输　  入: 无
** 输　  出: 数据
********************************************************************************************************/
float FixedIndexLinear(uint8_t L, uint8_t H)
{
  uint16_t HL;
  float X;
  HL = (H << 8) | L;
  X = HL * pow(2, -9);
  return X;
}

/*********************************************************************************************************
** 函数名称: linear
** 功能描述: 线性数据格式，可变指数
** 输　  入: 无
** 输　  出: 数据
********************************************************************************************************/
float linear(uint8_t lsb, uint8_t msb)
{
    uint16_t raw_data;  // 合并后的16位原始数据
    int8_t exp;         // 5位指数（符号扩展为8位）
    int16_t mantissa;   // 11位尾数（符号扩展为16位）
    float result;       // 最终解析结果

    // 合并高低字节
    raw_data = (uint16_t)(msb << 8) | lsb;  // 高字节左移8位 + 低字节

    // 取5位指数（高5位）并进行符号扩展
    exp = (int8_t)(raw_data >> 11);  // 取第11~15位（高5位）
    // 5位补码符号扩展：若最高位（第4位）为1，说明是负数，扩展高3位为1
    if (exp & 0x10)  // 0x10 = 0b10000（5位中的符号位）
    {
        exp |= 0xE0;  // 0xE0 = 0b11100000（填充高3位为1，扩展为8位补码）
    }
    // 取11位尾数（低11位）并进行符号扩展
    mantissa = (int16_t)(raw_data & 0x07FF);  // 0x07FF = 0b0000011111111111（取低11位）
    // 11位补码符号扩展：若最高位（第10位）为1，说明是负数，扩展高5位为1
    if (mantissa & 0x0400)  // 0x0400 = 0b0000010000000000（11位中的符号位）
    {
        mantissa |= 0xF800;  // 0xF800 = 0b1111100000000000（填充高5位为1，扩展为16位补码）
    }
    // 计算实际值：X = Y × 2^N（用移位优化代替pow，提高效率）
    if (exp >= 0)
    {
        // 指数为正：左移exp位（等价于×2^exp）
        result = (float)(mantissa << exp);
    }
    else
    {
        // 指数为负：右移(-exp)位（等价于×2^exp = ÷2^(-exp)）
        result = (float)(mantissa >> (-exp));
    }
    return result;
}

/*******************************************************************************
** 函数名称: pmbus_write
** 功能描述: PMBUS写一个字节或多个字节，低位在前
** 参数说明: PMBUS_COM  待写入的数据；length  写入数据的长度
** 返回说明: 返回写入结果；0 失败 ， 1 成功
** 创建人员: 胡兴明
** 创建日期: 2022-02-24
**------------------------------------------------------------------------------
** 修改人员:
** 修改日期:
** 修改描述:
**------------------------------------------------------------------------------
********************************************************************************/
uint8_t pmbus_write(uint8_t *PMBUS_COM, uint8_t length) // PMBUS写一个字节或多个字节，低位在前
{
  uint8_t check[10]; // 定义校验缓冲区
  uint8_t count = 1;
  check[0] = (PMBUS_Address << 1) | 0;
  I2C_Of_PMBus_Start();                             // 起始信号
  I2C_Of_PMBus_WriteByte((PMBUS_Address << 1) | 0); // 向模块发送写指令
  if (I2C_Of_PMBus_WaitAck() == 1)                  // 等待ACK
  {
    return 0; // 如果错误则返回
  }
  while (length--)
  {
    check[count++] = *PMBUS_COM;          // 将指令放入校验缓冲区
    I2C_Of_PMBus_WriteByte(*PMBUS_COM++); // 发送指令
    if (I2C_Of_PMBus_WaitAck() == 1)      // 等待ACK
    {
      return 0; // 如果错误则返回
    }
  }
  I2C_Of_PMBus_WriteByte(crc8(check, length + 1)); // 发送PEC
  if (I2C_Of_PMBus_WaitAck() == 1)                 // 等待ACK
  {
    return 0; // 如果错误则返回
  }
  I2C_Of_PMBus_Stop(); // 停止信号
  return 1;            // 表示成功
}
/*******************************************************************************
** 函数名称: pmbus_read_byte
** 功能描述: PMBUS读一个字节
** 参数说明: uint8_t com   需要读取的寄存器地址（命令）
** 返回说明: 返回计算完成的结果
** 创建人员: 胡兴明
** 创建日期: 2022-02-24
**------------------------------------------------------------------------------
** 修改人员:
** 修改日期:
** 修改描述:
**------------------------------------------------------------------------------
********************************************************************************/
uint8_t pmbus_read_byte(uint8_t com) // PMBUS读一个字节
{
  uint8_t check[5];                    // 待CRC校验值
  check[0] = PMBUS_Address << 1;       // 写地址
  check[1] = com;                      // 命令
  check[2] = (PMBUS_Address << 1) | 1; // 读地址

  ReadTheResults = 0; // 复位读取结果备用

  I2C_Of_PMBus_Start();                      // 起始信号
  I2C_Of_PMBus_WriteByte(PMBUS_Address | 0); // 向模块发送写指令
  if (I2C_Of_PMBus_WaitAck() == 1)           // 等待ACK
  {
    return 0; // 如果错误则返回
  }
  I2C_Of_PMBus_WriteByte(com);     // 发送指令
  if (I2C_Of_PMBus_WaitAck() == 1) // 等待ACK
  {
    return 0; // 如果错误则返回
  }
  I2C_Of_PMBus_Start(); // 再次发送起始信号

  I2C_Of_PMBus_WriteByte(PMBUS_Address | 1); // 向模块发送读指令
  if (I2C_Of_PMBus_WaitAck() == 1)           // 等待ACK
  {
    return 0; // 如果错误则返回
  }
  check[3] = I2C_Of_PMBus_ReadByte(); // 数据
  I2C_Of_PMBus_MAck();                // 发送ACK

  check[4] = I2C_Of_PMBus_ReadByte(); // PEC字节  CRC8
  I2C_Of_PMBus_MNack();               // 发送NACK

  I2C_Of_PMBus_Stop();            // 停止信号
  if (crc8(check, 4) == check[4]) // 计算校验,并和收到数据校验
  {
    // 校验成功
    ReadTheResults = 1; // 表示读取成功
    return check[3];    // 返回结果
  }
  else
  {
    return 0; // 校验失败
  }
}
/*******************************************************************************
** 函数名称: pmbus_read_word
** 功能描述: PMBUS读一个字
** 参数说明: uint8_t com   需要读取的寄存器地址（命令）
** 返回说明: 返回计算完成的结果
** 创建人员: 胡兴明
** 创建日期: 2022-02-24
**------------------------------------------------------------------------------
** 修改人员:
** 修改日期:
** 修改描述:
**------------------------------------------------------------------------------
********************************************************************************/
float pmbus_read_word(uint8_t com) // PMBUS读一个字
{
  uint8_t check[8];             // 待CRC校验值
  check[0] = PMBUS_Address;     // 写地址
  check[1] = com;               // 命令
	check[2] =crc8(check,2);
  check[3] = PMBUS_Address | 1; // 读地址

  ReadTheResults = 0;                    // 复位读取结果备用
  I2C_Of_PMBus_Start();                  // 起始信号
  I2C_Of_PMBus_WriteByte(PMBUS_Address); // 向模块发送写指令
  if (I2C_Of_PMBus_WaitAck() == 1)       // 等待ACK
  {
    I2C_Of_PMBus_Stop(); 		//停止信号
    return -1;                                                                        //如果错误则返回
  }
  delay_us(DL_L);
  I2C_Of_PMBus_WriteByte(com);     // 发送指令
  if (I2C_Of_PMBus_WaitAck() == 1) // 等待ACK
  {
    I2C_Of_PMBus_Stop();                                                            //停止信号
    return -1;                                                                        //如果错误则返回
  }
	I2C_Of_PMBus_WriteByte(check[2]);     // 发送PEC
  if (I2C_Of_PMBus_WaitAck() == 1) // 等待ACK
  {
    I2C_Of_PMBus_Stop();                                                            //停止信号
    return -1;                                                                        //如果错误则返回
  }

	delay_us(DL_L);
  I2C_Of_PMBus_Start(); // 再次发送起始信号

  I2C_Of_PMBus_WriteByte(PMBUS_Address | 1); // 向模块发送读指令
  if (I2C_Of_PMBus_WaitAck() == 1)           // 等待ACK
  {
    I2C_Of_PMBus_Stop();                                                            //停止信号
    return -1;                                                                        //如果错误则返回
  }
  check[4] = I2C_Of_PMBus_ReadByte(); // 低位
  I2C_Of_PMBus_MAck();                // 发送ACK

  check[5] = I2C_Of_PMBus_ReadByte(); // 高位
  I2C_Of_PMBus_MAck();                // 发送ACK

  check[6] = I2C_Of_PMBus_ReadByte(); // PEC字节  CRC8
  I2C_Of_PMBus_MNack();               // 发送NACK
	
  I2C_Of_PMBus_Stop();            // 停止信号
  if (calculate_pec(check, 6) == check[6]) // 计算校验,并和收到数据校验
  {
    // 校验成功
    if (com == PMBC_READ_VOUT) // 输出电压
    {
      return FixedIndexLinear(check[4], check[5]); // 采用固定指数计算
    }
    else
    {
      return linear(check[4], check[5]); // 计算结果
    }

  }
  else
  {
    return -1;           // 校验失败
  }
}

 uint8_t calculate_pec(uint8_t *data, uint8_t len) 
{
    uint8_t crc = 0x00; // 初始值
    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];  // 与当前字节异或
        for (uint8_t j = 0; j < 8; j++) { // 逐位处理8个bit
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x07; // 多项式0x07
            } else {
                crc <<= 1;
            }
            crc &= 0xFF; // 保持8位范围
        }
    }
    return crc;
}

/**
 * @brief 自适应加权滤波（新数据与历史值融合）
 * @param filter：滤波结构体
 * @param new_val：新采集的原始值（pmbus_read_word返回值）
 * @retval 滤波后的值
 */
float adaptive_filter(AdaptiveFilter *filter, float new_val) 
	{
    // 无效值（原始值<0，直接返回历史值）
    if (new_val < 0) {
        return filter->last_filtered;
    }

    // 初始化（首次有效采集，直接用新值作为历史值）
    if (!filter->is_initialized) {
        filter->last_filtered = new_val;
        filter->is_initialized = 1;
        return new_val;
    }

    // 计算新数据权重
    float w = calculate_weight(filter, new_val);

    // 加权融合：新滤波值 = 新数据×w + 历史值×(1-w)
    float filtered = new_val * w + filter->last_filtered * (1 - w);

    // 更新历史值
    filter->last_filtered = filtered;

    return filtered;
}

/**
 * @brief 计算新数据的权重（基于与历史值的偏差）
 * @param filter：滤波结构体
 * @param new_val：新采集值（已确认≥0，即CRC通过）
 * @retval 权重w（范围：min_weight ~ max_weight）
 */
float calculate_weight(AdaptiveFilter *filter, float new_val) 
	{
    // 若未初始化（无历史值），直接返回最大权重
    if (!filter->is_initialized) {
        return filter->max_weight;
    }

    // 计算新数据与历史值的偏差比例
    float deviation;
    if (filter->last_filtered == 0) {
        // 避免除以0（初始值为0时，直接用绝对偏差）
        deviation = fabs(new_val - filter->last_filtered);
    } else {
        deviation = fabs(new_val - filter->last_filtered) / filter->last_filtered;
    }

    // 偏差≤最大允许偏差：权重=最大权重（高可信度）
    if (deviation <= filter->max_deviation_ratio) {
        return filter->max_weight;
    }
    // 偏差>最大允许偏差：权重随偏差增大线性降低（最低到min_weight）
    else {
        // 计算衰减系数（偏差越大，系数越小）
        float ratio = 1.0f - (deviation - filter->max_deviation_ratio) / (5 * filter->max_deviation_ratio);
        // 限制权重在[min_weight, max_weight]
        float w = filter->max_weight * ratio;
        return (w < filter->min_weight) ? filter->min_weight : w;
    }
}


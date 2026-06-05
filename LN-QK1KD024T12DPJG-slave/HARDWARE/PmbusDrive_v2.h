#ifndef __PMBUSDRIVE_H
#define __PMBUSDRIVE_H
#include "sys.h"

/* ----------- PMBUS command codes ----------- */
#define PMBC_PAGE ((uint8_t)0x00)
#define PMBC_OPERATION ((uint8_t)0x01)
#define PMBC_ON_OFF_CONFIG ((uint8_t)0x02)
#define PMBC_CLEAR_FAULTS ((uint8_t)0x03)
#define PMBC_VOUT_MODE ((uint8_t)0x20)
#define PMBC_VOUNT_COMMAND ((uint8_t)0x21)
#define PMBC_STATUS_BYTE ((uint8_t)0x78)
#define PMBC_STATUS_WORD ((uint8_t)0x79)
#define PMBC_STATUS_VOUT ((uint8_t)0x7A)
#define PMBC_STATUS_IOUT ((uint8_t)0x7B)
#define PMBC_STATUS_INPUT ((uint8_t)0x7C)
#define PMBC_STATUS_TEMPERATURE ((uint8_t)0x7D)
#define PMBC_READ_VIN ((uint8_t)0x88)
#define PMBC_READ_IIN ((uint8_t)0x89)
#define PMBC_READ_VOUT ((uint8_t)0x8B)
#define PMBC_READ_IOUT ((uint8_t)0x8C)
#define PMBC_READ_TEMPERATURE_1 ((uint8_t)0x8D)
#define PMBC_READ_TEMPERATURE_2 ((uint8_t)0x8E)
#define PMBC_READ_POUT ((uint8_t)0x96)
#define PMBC_READ_PIN ((uint8_t)0x97)
#define PMBC_MFR_ID ((uint8_t)0x99)
#define PMBC_MFR_MODEL ((uint8_t)0x9A)

/* ----------- 硬件接口定义 ----------- */
#define PMBUS_GPIO_SDA_Pin   GPIO_Pin_9
#define PMBUS_GPIO_SDA_Port  GPIOB
#define PMBUS_GPIO_SCL_Pin   GPIO_Pin_8
#define PMBUS_GPIO_SCL_Port  GPIOB

#define PMBUS_READ_SDA_SMB   GPIO_ReadInputDataBit(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin)
#define PMBUS_READ_SCL_SMB   GPIO_ReadInputDataBit(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin)

/* ----------- 时序参数（微秒） ----------- 
 * 根据你的测试，DL_L=50, DL_S=20 效果较好
 * 如需进一步调整可修改这里
 */
#define DL_L  50   // SCL高/低电平保持时间
#define DL_S  20   // 数据建立/保持时间

/* ----------- 滤波器结构体 ----------- */
typedef struct {
    uint8_t param;
    float last_filtered;
    float max_deviation_ratio;
    float min_weight;
    float max_weight;
    uint8_t is_initialized;
} AdaptiveFilter;

/* ----------- 外部变量 ----------- */
extern uint8_t PMBUS_Address;
extern AdaptiveFilter vout_filter;
extern AdaptiveFilter vin_filter;
extern AdaptiveFilter iout_filter;

/* ----------- 函数声明 ----------- */
void GPIO_IIC_OF_PMBUS_Init(void);
void PMBUS_PMBUS_SDA_OUT_Cfg(void);
void PMBUS_SDA_IN_Cfg(void);
void PMBUS_SCL_OUT_Cfg(void);
void PMBUS_SCL_IN_Cfg(void);
void I2C_Of_PMBus_Start(void);
void I2C_Of_PMBus_Stop(void);
uint8_t I2C_Of_PMBus_WaitAck(void);
void I2C_Of_PMBus_MNack(void);
void I2C_Of_PMBus_MAck(void);
void I2C_Of_PMBus_WriteByte(uint8_t dat);
uint8_t I2C_Of_PMBus_ReadByte(void);
float linear(uint8_t L, uint8_t H);
float FixedIndexLinear(uint8_t L, uint8_t H);
uint8_t pmbus_write(uint8_t *, uint8_t);
uint8_t pmbus_read_byte(uint8_t);
float pmbus_read_word(uint8_t);
float adaptive_filter(AdaptiveFilter *filter, float new_val);
float calculate_weight(AdaptiveFilter *filter, float new_val);
uint8_t calculate_pec(uint8_t *data, uint8_t len);

#endif

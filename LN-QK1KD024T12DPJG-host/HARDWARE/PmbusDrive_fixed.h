#ifndef __PMBUSDRIVE_H
#define __PMBUSDRIVE_H
#include "sys.h"

/* ----------- PMBUS command codes definition -------- */
#define PMBC_PAGE ((uint8_t)0x00)
#define PMBC_OPERATION ((uint8_t)0x01)
#define PMBC_ON_OFF_CONFIG ((uint8_t)0x02)
#define PMBC_CLEAR_FAULTS ((uint8_t)0x03)
#define PMBC_PHASE ((uint8_t)0x04)
#define PMBC_PAGE_PLUS_WRITE ((uint8_t)0x05)
#define PMBC_PAGE_PLUS_READ ((uint8_t)0x06)
#define PMBC_ZONE_CONFIG ((uint8_t)0x07)
#define PMBC_ZONE_ACTIVE ((uint8_t)0x08)
#define PMBC_WRITE_PROTECT ((uint8_t)0x10)
#define PMBC_STORE_DEFAULT_ALL ((uint8_t)0x11)
#define PMBC_RESTORE_DEFAULT_ALL ((uint8_t)0x12)
#define PMBC_STORE_DEFAULT_CODE ((uint8_t)0x13)
#define PMBC_RESTORE_DEFAULT_CODE ((uint8_t)0x14)
#define PMBC_STORE_USER_ALL ((uint8_t)0x15)
#define PMBC_RESTORE_USER_ALL ((uint8_t)0x16)
#define PMBC_STORE_USER_CODE ((uint8_t)0x17)
#define PMBC_RESTORE_USER_CODE ((uint8_t)0x18)
#define PMBC_CAPABILITY ((uint8_t)0x19)
#define PMBC_QUERY ((uint8_t)0x1A)
#define PMBC_SMBALERT_MASK ((uint8_t)0x1B)
#define PMBC_VOUT_MODE ((uint8_t)0x20)
#define PMBC_VOUNT_COMMAND ((uint8_t)0x21)
#define PMBC_VOUT_TRIM ((uint8_t)0x22)
#define PMBC_VOUT_CAL_OFFSET ((uint8_t)0x23)
#define PMBC_VOUT_MAX ((uint8_t)0x24)
#define PMBC_VOUT_MARGIN_HIGH ((uint8_t)0x25)
#define PMBC_VOUT_MARGIN_LOW ((uint8_t)0x26)
#define PMBC_VOUT_TRANSITION_RATE ((uint8_t)0x27)
#define PMBC_VOUT_DROOP ((uint8_t)0x28)
#define PMBC_VOUT_SCALE_LOOP ((uint8_t)0x29)
#define PMBC_VOUT_SCALE_MONITOR ((uint8_t)0x2A)
#define PMBC_VOUT_MIN ((uint8_t)0x2B)
#define PMBC_COEFICIENTS ((uint8_t)0x30)
#define PMBC_POUT_MAX ((uint8_t)0x31)
#define PMBC_MAX_DUTY ((uint8_t)0x32)
#define PMBC_FREQUENCY_SWITCH ((uint8_t)0x33)
#define PMBC_POWER_MODE ((uint8_t)0x34)
#define PMBC_VIN_ON ((uint8_t)0x35)
#define PMBC_VIN_OFF ((uint8_t)0x36)
#define PMBC_INTERLEAVE ((uint8_t)0x37)
#define PMBC_IOUT_CAL_GAIN ((uint8_t)0x38)
#define PMBC_IOUT_CAL_OFFSET ((uint8_t)0x39)
#define PMBC_FAN_CONFIG_1_2 ((uint8_t)0x3A)
#define PMBC_FAN_COMMAND_1 ((uint8_t)0x3B)
#define PMBC_FAN_COMMAND_2 ((uint8_t)0x3C)
#define PMBC_FAN_CONFIG_3_4 ((uint8_t)0x3D)
#define PMBC_FAN_COMMAND_3 ((uint8_t)0x3E)
#define PMBC_FAN_COMMAND_4 ((uint8_t)0x3F)
#define PMBC_VOUT_OV_FAULT_LIMIT ((uint8_t)0x40)
#define PMBC_VOUT_OV_FAULT_RESPONSE ((uint8_t)0x41)
#define PMBC_VOUT_OV_WARN_LIMIT ((uint8_t)0x42)
#define PMBC_VOUT_UV_WARN_LIMIT ((uint8_t)0x43)
#define PMBC_VOUT_UV_FAULT_LIMIT ((uint8_t)0x44)
#define PMBC_VOUT_UV_FAULT_RESPONSE ((uint8_t)0x45)
#define PMBC_IOUT_OC_FAULT_LIMIT ((uint8_t)0x46)
#define PMBC_IOUT_OC_FAULT_RESPONSE ((uint8_t)0x47)
#define PMBC_IOUT_OC_LV_FAULT_LIMIT ((uint8_t)0x48)
#define PMBC_IOUT_OC_LV_FAULT_RESPONSE ((uint8_t)0x49)
#define PMBC_IOUT_OC_WARN_LIMIT ((uint8_t)0x4A)
#define PMBC_IOUT_UC_FAULT_LIMIT ((uint8_t)0x4B)
#define PMBC_IOUT_UC_FAULT_RESPONSE ((uint8_t)0x4C)
#define PMBC_OT_FAULT_LIMIT ((uint8_t)0x4F)
#define PMBC_OT_FAULT_RESPONSE ((uint8_t)0x50)
#define PMBC_OT_WARN_LIMIT ((uint8_t)0x51)
#define PMBC_UT_WARN_LIMIT ((uint8_t)0x52)
#define PMBC_UT_FAULT_LIMIT ((uint8_t)0x53)
#define PMBC_UT_FAULT_RESPONSE ((uint8_t)0x54)
#define PMBC_VIN_OV_FAULT_LIMIT ((uint8_t)0x55)
#define PMBC_VIN_OV_FAULT_RESPONSE ((uint8_t)0x56)
#define PMBC_VIN_OV_WARN_LIMIT ((uint8_t)0x57)
#define PMBC_VIN_UV_WARN_LIMIT ((uint8_t)0x58)
#define PMBC_VIN_UV_FAULT_LIMIT ((uint8_t)0x59)
#define PMBC_VIN_UV_FAULT_RESPONSE ((uint8_t)0x5A)
#define PMBC_IIN_OC_FAULT_LIMIT ((uint8_t)0x5B)
#define PMBC_IIN_OC_FAULT_RESPONSE ((uint8_t)0x5C)
#define PMBC_IIN_OC_WARN_LIMIT ((uint8_t)0x5D)
#define PMBC_POWER_GOOD_ON ((uint8_t)0x5E)
#define PMBC_POWER_GOOD_OFF ((uint8_t)0x5F)
#define PMBC_TON_DELAY ((uint8_t)0x60)
#define PMBC_TON_RISE ((uint8_t)0x61)
#define PMBC_TON_MAX_FAULT_LIMIT ((uint8_t)0x62)
#define PMBC_TON_MAX_FAULT_RESPONSE ((uint8_t)0x63)
#define PMBC_TOFF_DELAY ((uint8_t)0x64)
#define PMBC_TOFF_FALL ((uint8_t)0x65)
#define PMBC_TOFF_MAX_WARN_LIMIT ((uint8_t)0x66)
#define PMBC_TOFF_MAX_FAULT_RESPONSE ((uint8_t)0x67)
#define PMBC_POUT_OP_FAULT_LIMIT ((uint8_t)0x68)
#define PMBC_POUT_OP_FAULT_RESPONSE ((uint8_t)0x69)
#define PMBC_POUT_OP_WARN_LIMIT ((uint8_t)0x6A)
#define PMBC_PIN_OP_WARN_LIMIT ((uint8_t)0x6B)
#define PMBC_STATUS_BYTE ((uint8_t)0x78)
#define PMBC_STATUS_WORD ((uint8_t)0x79)
#define PMBC_STATUS_VOUT ((uint8_t)0x7A)
#define PMBC_STATUS_IOUT ((uint8_t)0x7B)
#define PMBC_STATUS_INPUT ((uint8_t)0x7C)
#define PMBC_STATUS_TEMPERATURE ((uint8_t)0x7D)
#define PMBC_STATUS_CML ((uint8_t)0x7E)
#define PMBC_STATUS_OTHER ((uint8_t)0x7F)
#define PMBC_STATUS_MFR_SPECIFIC ((uint8_t)0x80)
#define PMBC_STATUS_FANS_1_2 ((uint8_t)0x81)
#define PMBC_STATUS_FANS_3_4 ((uint8_t)0x82)
#define PMBC_READ_KWH_IN ((uint8_t)0x83)
#define PMBC_READ_KWH_OUT ((uint8_t)0x84)
#define PMBC_READ_KWH_CONFIG ((uint8_t)0x85)
#define PMBC_READ_EIN ((uint8_t)0x86)
#define PMBC_READ_EOUT ((uint8_t)0x87)
#define PMBC_READ_VIN ((uint8_t)0x88)
#define PMBC_READ_IIN ((uint8_t)0x89)
#define PMBC_READ_VCAP ((uint8_t)0x8A)
#define PMBC_READ_VOUT ((uint8_t)0x8B)
#define PMBC_READ_IOUT ((uint8_t)0x8C)
#define PMBC_READ_TEMPERATURE_1 ((uint8_t)0x8D)
#define PMBC_READ_TEMPERATURE_2 ((uint8_t)0x8E)
#define PMBC_READ_TEMPERATURE_3 ((uint8_t)0x8F)
#define PMBC_READ_FAN_SPEED_1 ((uint8_t)0x90)
#define PMBC_READ_FAN_SPEED_2 ((uint8_t)0x91)
#define PMBC_READ_FAN_SPEED_3 ((uint8_t)0x92)
#define PMBC_READ_FAN_SPEED_4 ((uint8_t)0x93)
#define PMBC_READ_DUTY_CYCLE ((uint8_t)0x94)
#define PMBC_READ_FREQUENCY ((uint8_t)0x95)
#define PMBC_READ_POUT ((uint8_t)0x96)
#define PMBC_READ_PIN ((uint8_t)0x97)
#define PMBC_PMBUS_REVISION ((uint8_t)0x98)
#define PMBC_MFR_ID ((uint8_t)0x99)
#define PMBC_MFR_MODEL ((uint8_t)0x9A)
#define PMBC_MFR_REVISION ((uint8_t)0x9B)
#define PMBC_MFR_LOCATION ((uint8_t)0x9C)
#define PMBC_MFR_DATE ((uint8_t)0x9D)
#define PMBC_MFR_SERIAL ((uint8_t)0x9E)
#define PMBC_APP_PROFILE_SUPPORT ((uint8_t)0x9F)
#define PMBC_MFR_VIN_MIN ((uint8_t)0xA0)
#define PMBC_MFR_VIN_MAX ((uint8_t)0xA1)
#define PMBC_MFR_IIN_MAX ((uint8_t)0xA2)
#define PMBC_MFR_PIN_MAX ((uint8_t)0xA3)
#define PMBC_MFR_VOUT_MIN ((uint8_t)0xA4)
#define PMBC_MFR_VOUT_MAX ((uint8_t)0xA5)
#define PMBC_MFR_IOUT_MAX ((uint8_t)0xA6)
#define PMBC_MFR_POUT_MAX ((uint8_t)0xA7)
#define PMBC_MFR_TAMBIENT_MAX ((uint8_t)0xA8)
#define PMBC_MFR_TAMBIENT_MIN ((uint8_t)0xA9)
#define PMBC_MFR_EFFICIENCY_LL ((uint8_t)0xAA)
#define PMBC_MFR_EFFICIENCY_HL ((uint8_t)0xAB)
#define PMBC_MFR_PIN_ACCURACY ((uint8_t)0xAC)
#define PMBC_IC_DEVICE_ID ((uint8_t)0xAD)
#define PMBC_IC_DEVICE_REV ((uint8_t)0xAE)
#define PMBC_USER_DATA_00 ((uint8_t)0xB0)
#define PMBC_USER_DATA_01 ((uint8_t)0xB1)
#define PMBC_USER_DATA_02 ((uint8_t)0xB2)
#define PMBC_USER_DATA_03 ((uint8_t)0xB3)
#define PMBC_USER_DATA_04 ((uint8_t)0xB4)
#define PMBC_USER_DATA_05 ((uint8_t)0xB5)
#define PMBC_USER_DATA_06 ((uint8_t)0xB6)
#define PMBC_USER_DATA_07 ((uint8_t)0xB7)
#define PMBC_USER_DATA_08 ((uint8_t)0xB8)
#define PMBC_USER_DATA_09 ((uint8_t)0xB9)
#define PMBC_USER_DATA_10 ((uint8_t)0xBA)
#define PMBC_USER_DATA_11 ((uint8_t)0xBB)
#define PMBC_USER_DATA_12 ((uint8_t)0xBC)
#define PMBC_USER_DATA_13 ((uint8_t)0xBD)
#define PMBC_USER_DATA_14 ((uint8_t)0xBE)
#define PMBC_USER_DATA_15 ((uint8_t)0xBF)
#define PMBC_MFR_MAX_TEMP_1 ((uint8_t)0xC0)
#define PMBC_MFR_MAX_TEMP_2 ((uint8_t)0xC1)
#define PMBC_MFR_MAX_TEMP_3 ((uint8_t)0xC2)
#define PMBC_MFR_SPECIFIC_COMMAND_EXT ((uint8_t)0xFE)
#define PMBC_PMBUS_COMMAND_EXT ((uint8_t)0xFF)

/*                   硬件接口定义                   */
#define PMBUS_GPIO_SDA_Pin GPIO_Pin_9
#define PMBUS_GPIO_SDA_Port GPIOB

#define PMBUS_GPIO_SCL_Pin GPIO_Pin_8
#define PMBUS_GPIO_SCL_Port GPIOB

/* 【修复】使用标准库函数读取SDA状态，更可靠 */
#define PMBUS_READ_SDA_SMB  GPIO_ReadInputDataBit(PMBUS_GPIO_SDA_Port, PMBUS_GPIO_SDA_Pin)
#define PMBUS_READ_SCL_SMB  GPIO_ReadInputDataBit(PMBUS_GPIO_SCL_Port, PMBUS_GPIO_SCL_Pin)

/*                     频率调节                     */
/* 【建议】可根据实际情况调整，当前约10kHz
 * 对于100kHz I2C: DL_L约5us, DL_S约2us
 * 对于PMBus慢速设备: 保持当前值或适当增加
 */
#define DL_L 50    // SCL高电平保持时间(us)
#define DL_S 20    // 数据建立/保持时间(us)

/*                      变量声明                    */
typedef struct {
    uint8_t param;               // 参数类型
    float last_filtered;         // 上一次滤波结果
    float max_deviation_ratio;   // 最大允许偏差比例
    float min_weight;            // 最小权重
    float max_weight;            // 最大权重
    uint8_t is_initialized;      // 是否初始化
} AdaptiveFilter;

extern uint8_t PMBUS_Address;
extern AdaptiveFilter vout_filter;
extern AdaptiveFilter vin_filter;
extern AdaptiveFilter iout_filter;

/*                     函数声明                     */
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

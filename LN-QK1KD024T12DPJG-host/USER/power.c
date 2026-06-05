#include "power.h"
#include "ADC.h"
#include "ntc_temp_table.h"


uint8_t tim2_up_flag = 0;
uint16_t ADC_results[M];





// 互斥量句柄
extern xSemaphoreHandle FillBuffMutex;
extern int16_t wendu;
extern uint8_t power_status_buff[28];
extern volatile uint8_t slave_status_wait_flag;
extern volatile uint8_t slave_status_update_flag;

uint16_t vo1_voltage = 0;
uint16_t vo1_current = 0;

// 从单片机上传的数据缓存
uint16_t slave_5_5V_TX1_I = 0;
uint16_t slave_5_5V_TX2_I = 0;
uint16_t slave_5_5V_TX3_I = 0;
uint16_t slave_5_5V_TX4_I = 0;
uint16_t slave_5_5V_RX_I = 0;
uint16_t slave_12V_FJ_I = 0;
uint16_t slave_3_4V1_I = 0;
uint16_t slave_3_4V2_I = 0;
uint16_t slave_N5V2_I = 0;
uint16_t slave_28VIN_I = 0;
uint8_t slave_fan_speed = 0;

// 从单片机上传的12路检测值，1表示检测到输出，0表示没有检测到输出
uint8_t slave_5_5V_TX1_JC = 0;
uint8_t slave_5_5V_TX2_JC = 0;
uint8_t slave_5_5V_TX3_JC = 0;
uint8_t slave_5_5V_TX4_JC = 0;
uint8_t slave_5_5V_RX_JC = 0;
uint8_t slave_12V_CJ_JC = 0;
uint8_t slave_12V_FJ_JC = 0;
uint8_t slave_3_4V2_JC = 0;
uint8_t slave_3_4V1_JC = 0;
uint8_t slave_N5V1_JC = 0;
uint8_t slave_N5V2_JC = 0;
uint8_t slave_28VIN_JC = 0;



/*-------------------- 上电故障判断延时区 BEGIN --------------------*/
#define POWER_FAULT_START_DELAY_MS 100 // 上电延时100ms再进行故障判断，防止上电稳定前误报故障
TickType_t Power_Fault_Start_Tick = 0;
uint8_t Power_Fault_Check_Enable = 0;
uint8_t slave_data_ready_flag = 0; // 从机数据接收完成标记，收到第一帧从机数据后才允许故障判断
uint8_t voltage_fault_status = 0; // 电压检测故障锁存状态，打嗝恢复成功后再清除
uint8_t voltage_hiccup_try_status = 0; // 打嗝式保护正在尝试恢复的标记
uint8_t txrx_ctrl_shutdown_status = 0; // TX/RX_CTRL输入导致的5V5五路关断标记，只恢复自己导致的关断

/*-------------------- 打嗝式保护预留区 BEGIN --------------------*/
#define POWER_HICCUP_RECOVER_MS 1000 // 故障关断后，间隔1s尝试恢复一次，后面可以按需要修改
TickType_t Power_Hiccup_5V5_Tick = 0;
TickType_t Power_Hiccup_12V_Tick = 0;
TickType_t Power_Hiccup_3V4_Tick = 0;
TickType_t Power_Hiccup_N5V_Tick = 0;
TickType_t Power_Hiccup_28V_Tick = 0;
/*-------------------- 打嗝式保护预留区 END --------------------*/

void Power_Fault_Delay_Reset(void)
{
    Power_Fault_Start_Tick = xTaskGetTickCount();
    Power_Fault_Check_Enable = 0;
}
/*-------------------- 上电故障判断延时区 END --------------------*/


/*-------------------- 过流保护预留区 BEGIN --------------------*/
#define OC_PROTECT_ENABLE 0        // 过流保护使能：0关闭，1打开
#define OC_CHECK_COUNT_MAX 20      // 连续过流次数
#define OC_RECOVER_COUNT_MAX 20    // 连续恢复次数

#define OC_5V5_BIT  0x01
#define OC_12V_BIT  0x02
#define OC_3V4_BIT  0x04
#define OC_N5V_BIT  0x08
#define OC_28V_BIT  0x10


#define OC_5_5V_TX1_I_MAX  0xFFFF       // 5V5过流阈值预留，单位100mA，后面自己校准填写
#define OC_5_5V_TX2_I_MAX  0xFFFF       // 5V5过流阈值预留，单位100mA，后面自己校准填写
#define OC_5_5V_TX3_I_MAX  0xFFFF       // 5V5过流阈值预留，单位100mA，后面自己校准填写
#define OC_5_5V_TX4_I_MAX  0xFFFF       // 5V5过流阈值预留，单位100mA，后面自己校准填写
#define OC_5_5V_RX_I_MAX  0xFFFF       // 5V5过流阈值预留，单位100mA，后面自己校准填写
#define OC_12V_I_MAX  0xFFFF       // 12V过流阈值预留，单位100mA，后面自己校准填写
#define OC_3V4_I_MAX  0xFFFF       // 3V4过流阈值预留，单位100mA，后面自己校准填写
#define OC_N5V_I_MAX  0xFFFF       // N5V过流阈值预留，单位100mA，后面自己校准填写
#define OC_28V_I_MAX  0xFFFF       // 28V过流阈值预留，单位100mA，后面自己校准填写

uint8_t over_current_status = 0;      // 12V/3V4/N5V/28V过流状态
uint8_t over_current_5V5_status = 0;  // 5V5五路独立过流状态

#define OC_5V5_TX1_BIT 0x01
#define OC_5V5_TX2_BIT 0x02
#define OC_5V5_TX3_BIT 0x04
#define OC_5V5_TX4_BIT 0x08
#define OC_5V5_RX_BIT  0x10

uint16_t OC_5V5_TX1_CNT = 0;
uint16_t OC_5V5_TX2_CNT = 0;
uint16_t OC_5V5_TX3_CNT = 0;
uint16_t OC_5V5_TX4_CNT = 0;
uint16_t OC_5V5_RX_CNT = 0;
uint16_t OC_12V_CNT = 0;
uint16_t OC_3V4_CNT = 0;
uint16_t OC_N5V_CNT = 0;
uint16_t OC_28V_CNT = 0;

uint16_t OC_5V5_TX1_RECOVER_CNT = 0;
uint16_t OC_5V5_TX2_RECOVER_CNT = 0;
uint16_t OC_5V5_TX3_RECOVER_CNT = 0;
uint16_t OC_5V5_TX4_RECOVER_CNT = 0;
uint16_t OC_5V5_RX_RECOVER_CNT = 0;
uint16_t OC_12V_RECOVER_CNT = 0;
uint16_t OC_3V4_RECOVER_CNT = 0;
uint16_t OC_N5V_RECOVER_CNT = 0;
uint16_t OC_28V_RECOVER_CNT = 0;
/*-------------------- 过流保护预留区 END --------------------*/


/*-------------------- 开关机控制区 BEGIN --------------------*/
void ON_OFF(uint8_t ger)
{
	if(ger == 0)
	{

		EN_5_5V_TX1_FJ_OFF;
		EN_5_5V_TX2_FJ_OFF;
		EN_5_5V_TX3_OFF;
		EN_5_5V_TX4_OFF;
		EN_5_5V_RX_OFF;
		EN_12V_CJ_OFF;
		EN_12V_FJ_EN_OFF;
		EN_3_4V_KZ_OFF;
		EN_N5V1_OFF;
		EN_N5V2_EN_OFF;
		EN_APP_EN_OFF;
	}
	if(ger == 1)
	{
		EN_5_5V_TX1_FJ_ON;
		EN_5_5V_TX2_FJ_ON;
		EN_5_5V_TX3_ON;
		EN_5_5V_TX4_ON;
		EN_5_5V_RX_ON;
		EN_12V_CJ_ON;
		EN_12V_FJ_EN_ON;
		EN_3_4V_KZ_ON;
		EN_N5V1_ON;
		EN_N5V2_EN_ON;
		EN_APP_EN_ON;
		// 重新打开输出后，重启100ms故障判断延时，防止输出稳定前误报
		Power_Fault_Delay_Reset();
	}
}
/*-------------------- 开关机控制区 END --------------------*/




/*-------------------- 过流保护预留区 BEGIN --------------------*/
void Power_Over_Current_Check(void)
{
#if OC_PROTECT_ENABLE
    // 5V5_TX1过流保护预留，TX1过流只关断TX1
    if (slave_5_5V_TX1_I > OC_5_5V_TX1_I_MAX)
    {
        OC_5V5_TX1_RECOVER_CNT = 0;
        if (OC_5V5_TX1_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_5V5_status |= OC_5V5_TX1_BIT;
            EN_5_5V_TX1_FJ_OFF; // 5V5_TX1过流，关断TX1

            OC_5V5_TX1_CNT = 0;
        }
        else
        {
            OC_5V5_TX1_CNT++;
        }
    }
    else
    {
        OC_5V5_TX1_CNT = 0;
        if ((over_current_5V5_status & OC_5V5_TX1_BIT) == OC_5V5_TX1_BIT)
        {
            if (OC_5V5_TX1_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_5V5_status &= ~OC_5V5_TX1_BIT;
                OC_5V5_TX1_RECOVER_CNT = 0;

                EN_5_5V_TX1_FJ_ON; // 5V5_TX1过流恢复，重新打开TX1
            }
            else
            {
                OC_5V5_TX1_RECOVER_CNT++;
            }
        }
    }

    // 5V5_TX2过流保护预留，TX2过流只关断TX2
    if (slave_5_5V_TX2_I > OC_5_5V_TX2_I_MAX)
    {
        OC_5V5_TX2_RECOVER_CNT = 0;
        if (OC_5V5_TX2_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_5V5_status |= OC_5V5_TX2_BIT;

            EN_5_5V_TX2_FJ_OFF; // 5V5_TX2过流，关断TX2

            OC_5V5_TX2_CNT = 0;
        }
        else
        {
            OC_5V5_TX2_CNT++;
        }
    }
    else
    {
        OC_5V5_TX2_CNT = 0;
        if ((over_current_5V5_status & OC_5V5_TX2_BIT) == OC_5V5_TX2_BIT)
        {
            if (OC_5V5_TX2_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_5V5_status &= ~OC_5V5_TX2_BIT;
                OC_5V5_TX2_RECOVER_CNT = 0;

                EN_5_5V_TX2_FJ_ON; // 5V5_TX2过流恢复，重新打开TX2
            }
            else
            {
                OC_5V5_TX2_RECOVER_CNT++;
            }
        }
    }

    // 5V5_TX3过流保护预留，TX3过流只关断TX3
    if (slave_5_5V_TX3_I > OC_5_5V_TX3_I_MAX)
    {
        OC_5V5_TX3_RECOVER_CNT = 0;
        if (OC_5V5_TX3_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_5V5_status |= OC_5V5_TX3_BIT;

            EN_5_5V_TX3_OFF; // 5V5_TX3过流，关断TX3

            OC_5V5_TX3_CNT = 0;
        }
        else
        {
            OC_5V5_TX3_CNT++;
        }
    }
    else
    {
        OC_5V5_TX3_CNT = 0;
        if ((over_current_5V5_status & OC_5V5_TX3_BIT) == OC_5V5_TX3_BIT)
        {
            if (OC_5V5_TX3_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_5V5_status &= ~OC_5V5_TX3_BIT;
                OC_5V5_TX3_RECOVER_CNT = 0;

                EN_5_5V_TX3_ON; // 5V5_TX3过流恢复，重新打开TX3
            }
            else
            {
                OC_5V5_TX3_RECOVER_CNT++;
            }
        }
    }

    // 5V5_TX4过流保护预留，TX4过流只关断TX4
    if (slave_5_5V_TX4_I > OC_5_5V_TX4_I_MAX)
    {
        OC_5V5_TX4_RECOVER_CNT = 0;
        if (OC_5V5_TX4_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_5V5_status |= OC_5V5_TX4_BIT;

            EN_5_5V_TX4_OFF; // 5V5_TX4过流，关断TX4

            OC_5V5_TX4_CNT = 0;
        }
        else
        {
            OC_5V5_TX4_CNT++;
        }
    }
    else
    {
        OC_5V5_TX4_CNT = 0;
        if ((over_current_5V5_status & OC_5V5_TX4_BIT) == OC_5V5_TX4_BIT)
        {
            if (OC_5V5_TX4_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_5V5_status &= ~OC_5V5_TX4_BIT;
                OC_5V5_TX4_RECOVER_CNT = 0;

                EN_5_5V_TX4_ON; // 5V5_TX4过流恢复，重新打开TX4
            }
            else
            {
                OC_5V5_TX4_RECOVER_CNT++;
            }
        }
    }

    // 5V5_RX过流保护预留，RX过流只关断RX
    if (slave_5_5V_RX_I > OC_5_5V_RX_I_MAX)
    {
        OC_5V5_RX_RECOVER_CNT = 0;
        if (OC_5V5_RX_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_5V5_status |= OC_5V5_RX_BIT;

            EN_5_5V_RX_OFF; // 5V5_RX过流，关断RX

            OC_5V5_RX_CNT = 0;
        }
        else
        {
            OC_5V5_RX_CNT++;
        }
    }
    else
    {
        OC_5V5_RX_CNT = 0;
        if ((over_current_5V5_status & OC_5V5_RX_BIT) == OC_5V5_RX_BIT)
        {
            if (OC_5V5_RX_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_5V5_status &= ~OC_5V5_RX_BIT;
                OC_5V5_RX_RECOVER_CNT = 0;

                EN_5_5V_RX_ON; // 5V5_RX过流恢复，重新打开RX
            }
            else
            {
                OC_5V5_RX_RECOVER_CNT++;
            }
        }
    }



    // 12V过流保护预留，只判断主机12V_CJ电流
    if (value_12v_CJ_I > OC_12V_I_MAX)
    {
        OC_12V_RECOVER_CNT = 0;
        if (OC_12V_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_status |= OC_12V_BIT;

            EN_12V_CJ_OFF; // 12V_CJ过流，关断12V_CJ

            OC_12V_CNT = 0;
        }
        else
        {
            OC_12V_CNT++;
        }
    }
    else
    {
        OC_12V_CNT = 0;
        if ((over_current_status & OC_12V_BIT) == OC_12V_BIT)
        {
            if (OC_12V_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_status &= ~OC_12V_BIT;
                OC_12V_RECOVER_CNT = 0;

                EN_12V_CJ_ON; // 12V_CJ过流恢复，重新打开12V_CJ
            }
            else
            {
                OC_12V_RECOVER_CNT++;
            }
        }
    }

    // 3V4过流保护预留，3V4电流按照从机3_4V1和3_4V2两路相加判断
    if ((slave_3_4V1_I + slave_3_4V2_I) > OC_3V4_I_MAX)
    {
        OC_3V4_RECOVER_CNT = 0;
        if (OC_3V4_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_status |= OC_3V4_BIT;

            EN_3_4V_KZ_OFF; // 3V4过流，关断3V4

            OC_3V4_CNT = 0;
        }
        else
        {
            OC_3V4_CNT++;
        }
    }
    else
    {
        OC_3V4_CNT = 0;
        if ((over_current_status & OC_3V4_BIT) == OC_3V4_BIT)
        {
            if (OC_3V4_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_status &= ~OC_3V4_BIT;
                OC_3V4_RECOVER_CNT = 0;

                EN_3_4V_KZ_ON; // 3V4过流恢复，重新打开3V4
            }
            else
            {
                OC_3V4_RECOVER_CNT++;
            }
        }
    }

    // N5V过流保护预留，N5V电流按照主机N5V1和从机N5V2两路相加判断
    if ((value_N5V1_I + slave_N5V2_I) > OC_N5V_I_MAX)
    {
        OC_N5V_RECOVER_CNT = 0;
        if (OC_N5V_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_status |= OC_N5V_BIT;

            EN_N5V1_OFF;    // N5V过流，关断N5V1
            EN_N5V2_EN_OFF; // N5V过流，关断N5V2

            OC_N5V_CNT = 0;
        }
        else
        {
            OC_N5V_CNT++;
        }
    }
    else
    {
        OC_N5V_CNT = 0;
        if ((over_current_status & OC_N5V_BIT) == OC_N5V_BIT)
        {
            if (OC_N5V_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_status &= ~OC_N5V_BIT;
                OC_N5V_RECOVER_CNT = 0;

                EN_N5V1_ON;    // N5V过流恢复，重新打开N5V1
                EN_N5V2_EN_ON; // N5V过流恢复，重新打开N5V2
            }
            else
            {
                OC_N5V_RECOVER_CNT++;
            }
        }
    }

    // 28V过流保护预留，后面如果有28V电流采样，再在这里打开
    if (slave_28VIN_I > OC_28V_I_MAX)
    {
        OC_28V_RECOVER_CNT = 0;
        if (OC_28V_CNT > OC_CHECK_COUNT_MAX)
        {
            over_current_status |= OC_28V_BIT;

            OC_28V_CNT = 0;
        }
        else
        {
            OC_28V_CNT++;
        }
    }
    else
    {
        OC_28V_CNT = 0;
        if ((over_current_status & OC_28V_BIT) == OC_28V_BIT)
        {
            if (OC_28V_RECOVER_CNT > OC_RECOVER_COUNT_MAX)
            {
                over_current_status &= ~OC_28V_BIT;
                OC_28V_RECOVER_CNT = 0;
            }
            else
            {
                OC_28V_RECOVER_CNT++;
            }
        }
    }

#else
    // 过流保护功能当前关闭，后面调试好阈值后把OC_PROTECT_ENABLE改成1
#endif
}
/*-------------------- 过流保护预留区 END --------------------*/

uint8_t Temp_To_Byte(int16_t temp)
{
    int16_t temp_byte = 0;

    // 协议要求：-55℃对应0，25℃对应80，所以回传值 = 温度 + 55
    temp_byte = temp + 55;

    if (temp_byte < 0)
    {
        temp_byte = 0;
    }
    else if (temp_byte > 180)
    {
        temp_byte = 180;
    }

    return (uint8_t)temp_byte;
}

void Power_Buff_U16_Update(uint8_t index, uint16_t data)
{
    power_status_buff[index] = (uint8_t)((data >> 8) & 0XFF);
    power_status_buff[index + 1] = (uint8_t)(data & 0XFF);
}

/*-------------------- 电压检测故障判断区 BEGIN --------------------*/
uint8_t Power_Check_Fault(uint8_t ctrl, uint8_t jc)
{
    // 控制打开但是检测不到输出，报故障
    if (ctrl != 0 && jc == 0)
    {
        return 1;
    }

    // 控制关闭但是检测到输出，报故障
    if (ctrl == 0 && jc != 0)
    {
        return 1;
    }

    return 0;
}

uint8_t Power_Fault_Delay_Check(void)
{
    if (slave_data_ready_flag == 0)
    {
        // 从机第一帧数据还没收到，不进行故障判断，防止默认值误报故障
        power_status_buff[4] = voltage_fault_status;
        return 0;
    }

    if (Power_Fault_Check_Enable == 1)
    {
        return 1;
    }

    if (Power_Fault_Start_Tick == 0)
    {
        Power_Fault_Start_Tick = xTaskGetTickCount();
    }

    if ((xTaskGetTickCount() - Power_Fault_Start_Tick) >= pdMS_TO_TICKS(POWER_FAULT_START_DELAY_MS))
    {
        Power_Fault_Check_Enable = 1;
        return 1;
    }

    power_status_buff[4] = voltage_fault_status;
    return 0;
}

void Power_Fault_Hiccup_Tick_Reset(uint8_t fault_status)
{
    TickType_t now_tick = xTaskGetTickCount();

    // 发生故障或者打嗝恢复失败后，重新开始等待下一次打嗝恢复
    if ((fault_status & 0x01) == 0x01)
    {
        Power_Hiccup_5V5_Tick = now_tick;
    }
    if ((fault_status & 0x02) == 0x02)
    {
        Power_Hiccup_12V_Tick = now_tick;
    }
    if ((fault_status & 0x04) == 0x04)
    {
        Power_Hiccup_3V4_Tick = now_tick;
    }
    if ((fault_status & 0x08) == 0x08)
    {
        Power_Hiccup_N5V_Tick = now_tick;
    }
    if ((fault_status & 0x10) == 0x10)
    {
        Power_Hiccup_28V_Tick = now_tick;
    }
}

void Power_Fault_Shutdown(uint8_t voltage_status)
{
    // bit4：28V输入异常，关断所有输出
    if ((voltage_status & 0x10) == 0x10)
    {
        ON_OFF(0); // 28V输入异常，关断所有输出
        return;
    }

    // bit0：5V5任意一路故障，关断5V5所有输出
    if ((voltage_status & 0x01) == 0x01)
    {
        EN_5_5V_TX1_FJ_OFF; // 5V5_TX1故障关断
        EN_5_5V_TX2_FJ_OFF; // 5V5_TX2故障关断
        EN_5_5V_TX3_OFF;    // 5V5_TX3故障关断
        EN_5_5V_TX4_OFF;    // 5V5_TX4故障关断
        EN_5_5V_RX_OFF;     // 5V5_RX故障关断
    }

    // bit1：12V_CJ故障，关断12V_CJ输出
    if ((voltage_status & 0x02) == 0x02)
    {
        EN_12V_CJ_OFF; // 12V_CJ故障关断
    }

    // bit2：3V4故障，关断3V4输出
    if ((voltage_status & 0x04) == 0x04)
    {
        EN_3_4V_KZ_OFF; // 3V4故障关断
    }

    // bit3：N5V故障，关断N5V1和N5V2输出
    if ((voltage_status & 0x08) == 0x08)
    {
        EN_N5V1_OFF;    // N5V1故障关断
        EN_N5V2_EN_OFF; // N5V2故障关断
    }
}

void Power_Fault_Recover(uint8_t old_status, uint8_t now_status)
{
    uint8_t recover_status = 0;

    // 打嗝式保护：到时间后只尝试打开一次，100ms后再次判断是否恢复成功
    recover_status = old_status & (~now_status);

    // bit4：28V输入异常打嗝恢复，重新打开所有输出
    if ((recover_status & 0x10) == 0x10)
    {
        ON_OFF(1); // 28V输入打嗝恢复，重新打开所有输出，打开位置已标注
    }

    // bit0：5V5故障打嗝恢复，重新打开5V5所有输出
    if ((recover_status & 0x01) == 0x01)
    {
        EN_5_5V_TX1_FJ_ON; // 5V5_TX1打嗝恢复，重新打开输出
        EN_5_5V_TX2_FJ_ON; // 5V5_TX2打嗝恢复，重新打开输出
        EN_5_5V_TX3_ON;    // 5V5_TX3打嗝恢复，重新打开输出
        EN_5_5V_TX4_ON;    // 5V5_TX4打嗝恢复，重新打开输出
        EN_5_5V_RX_ON;     // 5V5_RX打嗝恢复，重新打开输出
    }

    // bit1：12V_CJ故障打嗝恢复，重新打开12V_CJ输出
    if ((recover_status & 0x02) == 0x02)
    {
        EN_12V_CJ_ON; // 12V_CJ打嗝恢复，重新打开输出
    }

    // bit2：3V4故障打嗝恢复，重新打开3V4输出
    if ((recover_status & 0x04) == 0x04)
    {
        EN_3_4V_KZ_ON; // 3V4打嗝恢复，重新打开输出
    }

    // bit3：N5V故障打嗝恢复，重新打开N5V1和N5V2输出
    if ((recover_status & 0x08) == 0x08)
    {
        EN_N5V1_ON;    // N5V1打嗝恢复，重新打开输出
        EN_N5V2_EN_ON; // N5V2打嗝恢复，重新打开输出
    }

    if (recover_status != 0)
    {
        voltage_hiccup_try_status |= recover_status;
        Power_Fault_Delay_Reset(); // 打嗝恢复打开输出后，重新等待100ms再判断
    }
}

void Power_Fault_Hiccup_Check(void)
{
    uint8_t recover_status = 0;
    TickType_t now_tick = xTaskGetTickCount();

    // 故障处于锁存状态，并且没有正在尝试恢复，时间到了就打嗝打开一次
    if (((voltage_fault_status & 0x01) == 0x01) && ((voltage_hiccup_try_status & 0x01) == 0x00))
    {
        if ((now_tick - Power_Hiccup_5V5_Tick) >= pdMS_TO_TICKS(POWER_HICCUP_RECOVER_MS))
        {
            recover_status |= 0x01;
        }
    }
    if (((voltage_fault_status & 0x02) == 0x02) && ((voltage_hiccup_try_status & 0x02) == 0x00))
    {
        if ((now_tick - Power_Hiccup_12V_Tick) >= pdMS_TO_TICKS(POWER_HICCUP_RECOVER_MS))
        {
            recover_status |= 0x02;
        }
    }
    if (((voltage_fault_status & 0x04) == 0x04) && ((voltage_hiccup_try_status & 0x04) == 0x00))
    {
        if ((now_tick - Power_Hiccup_3V4_Tick) >= pdMS_TO_TICKS(POWER_HICCUP_RECOVER_MS))
        {
            recover_status |= 0x04;
        }
    }
    if (((voltage_fault_status & 0x08) == 0x08) && ((voltage_hiccup_try_status & 0x08) == 0x00))
    {
        if ((now_tick - Power_Hiccup_N5V_Tick) >= pdMS_TO_TICKS(POWER_HICCUP_RECOVER_MS))
        {
            recover_status |= 0x08;
        }
    }
    if (((voltage_fault_status & 0x10) == 0x10) && ((voltage_hiccup_try_status & 0x10) == 0x00))
    {
        if ((now_tick - Power_Hiccup_28V_Tick) >= pdMS_TO_TICKS(POWER_HICCUP_RECOVER_MS))
        {
            recover_status |= 0x10;
        }
    }

    if (recover_status != 0)
    {
        Power_Fault_Recover(recover_status, 0x00);
    }
}


/*-------------------- 5V5外部TX/RX_CTRL输入控制框图区 BEGIN --------------------*/
/*
    PB15--TX1_CTRL  ┐
    PB13--TX2_CTRL  │
    PB0 --TX3_CTRL  ├── 当前逻辑：任意一路高电平 -> 立即关断5V5五路输出
    PB1 --TX4_CTRL  │
    PB12--RX_CTRL   ┘

    TX/RX_CTRL输入关断不写入协议状态字节bit0，协议bit0只表示从机上传的5V5检测故障。
    五路全部为低电平，并且当前没有任何电压检测故障、没有任何过流保护关断时，
    只恢复由TX/RX_CTRL输入导致的5V5五路关断。
    如果5V5输出是由电压检测故障、过流保护或者其它逻辑关断，则这里不会重新打开。

    后续如果改成“高电平开启、低电平关断”，只需要把TXRX_CTRL_HIGH_SHUTDOWN_MODE改成0，
    下面的判断和开关动作不用到处改。
*/
#define TXRX_CTRL_HIGH_SHUTDOWN_MODE 1

uint8_t Power_TXRX_Ctrl_Fault_Check(void)
{
#if TXRX_CTRL_HIGH_SHUTDOWN_MODE
    // 当前硬件逻辑：任意一路高电平表示需要关断5V5五路输出
    if (TX1_CTRL != 0 || TX2_CTRL != 0 || TX3_CTRL != 0 || TX4_CTRL != 0 || RX_CTRL != 0)
    {
        return 1;
    }
#else
    // 预留反向逻辑：任意一路低电平表示需要关断5V5五路输出
    if (TX1_CTRL == 0 || TX2_CTRL == 0 || TX3_CTRL == 0 || TX4_CTRL == 0 || RX_CTRL == 0)
    {
        return 1;
    }
#endif

    return 0;
}

void Power_TXRX_Ctrl_Output_Update(uint8_t ctrl_fault, uint8_t fault_status)
{
    if (ctrl_fault != 0)
    {
        // TX/RX_CTRL任意一路触发关断，立即关断5V5五路输出，并记录本次关断由TX/RX_CTRL导致
        EN_5_5V_TX1_FJ_OFF;
        EN_5_5V_TX2_FJ_OFF;
        EN_5_5V_TX3_OFF;
        EN_5_5V_TX4_OFF;
        EN_5_5V_RX_OFF;
        txrx_ctrl_shutdown_status = 1;
    }
    else
    {
        // 只恢复由TX/RX_CTRL输入导致的关断；其它电压故障、过流保护或者其它逻辑关断，不允许在这里重新打开
        if (txrx_ctrl_shutdown_status != 0)
        {
            if ((fault_status == 0) && (over_current_status == 0) && (over_current_5V5_status == 0))
            {
                EN_5_5V_TX1_FJ_ON;
                EN_5_5V_TX2_FJ_ON;
                EN_5_5V_TX3_ON;
                EN_5_5V_TX4_ON;
                EN_5_5V_RX_ON;
                txrx_ctrl_shutdown_status = 0;
            }
        }
    }
}
/*-------------------- 5V5外部TX/RX_CTRL输入控制框图区 END --------------------*/

void Power_Voltage_Status_Update(void)
{
    uint8_t check_status = 0;
    uint8_t new_fault_status = 0;
    uint8_t try_fail_status = 0;
    uint8_t recover_ok_status = 0;
    uint8_t txrx_ctrl_fault = 0;

    // TX/RX_CTRL输入关断不受从机数据和上电延时影响，上电后立即响应
    txrx_ctrl_fault = Power_TXRX_Ctrl_Fault_Check();
    if (txrx_ctrl_fault != 0)
    {
        Power_TXRX_Ctrl_Output_Update(txrx_ctrl_fault, voltage_fault_status);
    }

    // 从机数据收到并且上电/恢复延时100ms后，才开始判断电压检测故障
    if (Power_Fault_Delay_Check() == 0)
    {
        return;
    }

    // bit0：5V5故障，只表示从机上传的5V5检测故障，TX/RX_CTRL输入不写入协议状态字节bit0
    if (slave_5_5V_TX1_JC != 0 || slave_5_5V_TX2_JC != 0 || slave_5_5V_TX3_JC != 0 || slave_5_5V_TX4_JC != 0 || slave_5_5V_RX_JC != 0)
    {
        check_status |= 0x01;
    }

    // bit1：12V_CJ故障，低电平正常，高电平故障
    if (slave_12V_CJ_JC != 0)
    {
        check_status |= 0x02;
    }

    // bit2：3V4故障，3_4V2_JC或3_4V1_JC任意一路高电平故障
    if (slave_3_4V2_JC != 0 || slave_3_4V1_JC != 0)
    {
        check_status |= 0x04;
    }

    // bit3：N5V故障，N5V1_JC或N5V2_JC任意一路高电平故障
    if (slave_N5V1_JC != 0 || slave_N5V2_JC != 0)
    {
        check_status |= 0x08;
    }

    // bit4：28V输入故障，V28VIN_JCD和slave_28VIN_JC高电平正常，低电平故障
    if (V28VIN_JCD == 0 || slave_28VIN_JC == 0)
    {
        check_status |= 0x10;
    }

    // 新故障：马上锁存并关断
    new_fault_status = check_status & (~voltage_fault_status);

    // 打嗝恢复失败：刚打开后又检测到故障，重新关断并等待下一次打嗝
    try_fail_status = check_status & voltage_hiccup_try_status;

    if ((new_fault_status | try_fail_status) != 0)
    {
        voltage_fault_status |= (new_fault_status | try_fail_status);
        voltage_hiccup_try_status &= ~(new_fault_status | try_fail_status);
        Power_Fault_Shutdown(new_fault_status | try_fail_status);
        Power_Fault_Hiccup_Tick_Reset(new_fault_status | try_fail_status);
    }

    // 打嗝恢复成功：尝试打开后检测正常，清除故障锁存，输出保持打开
    recover_ok_status = voltage_hiccup_try_status & (~check_status);
    if (recover_ok_status != 0)
    {
        voltage_fault_status &= ~recover_ok_status;
        voltage_hiccup_try_status &= ~recover_ok_status;
    }

    // 已经锁存的故障，不会因为输出关断后检测一致而马上清除，到时间才打嗝恢复
    Power_Fault_Hiccup_Check();

    // TX/RX_CTRL输入控制框图区：高电平关断；全部低电平并且没有任何其它故障时，只恢复自己导致的关断
    Power_TXRX_Ctrl_Output_Update(txrx_ctrl_fault, voltage_fault_status);

    // 状态字节：只上传锁存电压故障，TX/RX_CTRL输入不扩展协议bit0
    power_status_buff[4] = voltage_fault_status;
}
/*-------------------- 电压检测故障判断区 END --------------------*/

void Power_Buff_Check_Update(void)
{
    uint8_t i = 0;
    uint8_t check = 0;

    for (i = 2; i < 25; i++)
    {
        check += power_status_buff[i];
    }
    power_status_buff[25] = check;
}

/*-------------------- 从机数据解析区 BEGIN --------------------*/
void Slave_Data_Update(uint8_t *buff, uint16_t len)
{
    if (len < 40)
    {
        return;
    }

    if (buff[0] != 0x7E || buff[1] != 0x7E)
    {
        return;
    }

    if (buff[2] != 0x21 || buff[3] != 0x10)
    {
        return;
    }

    if (buff[38] != 0x0D || buff[39] != 0x0A)
    {
        return;
    }

//    if (slave_data_ready_flag == 0)
//    {
//        slave_data_ready_flag = 1;
//        Power_Fault_Delay_Reset(); // 收到从机第一帧后，重新开始100ms故障判断延时
//    }

    // 获取互斥量
    if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
    {
        // 从机上传顺序：TX2、N5V2、RX、TX1、12V风机、28V输入、TX3、TX4、3V4_2、3V4_1、风速档位
        // 从机上传的数据已经是协议电流值，1代表100mA，主机这里只保存，不再二次计算从机ADC
        slave_5_5V_TX2_I = (buff[4] << 8) | buff[5];
        slave_N5V2_I     = (buff[6] << 8) | buff[7];
        slave_5_5V_RX_I  = (buff[8] << 8) | buff[9];
        slave_5_5V_TX1_I = (buff[10] << 8) | buff[11];
        slave_12V_FJ_I   = (buff[12] << 8) | buff[13];
        slave_28VIN_I    = (buff[14] << 8) | buff[15];
        slave_5_5V_TX3_I = (buff[16] << 8) | buff[17];
        slave_5_5V_TX4_I = (buff[18] << 8) | buff[19];
        slave_3_4V2_I    = (buff[20] << 8) | buff[21];
        slave_3_4V1_I    = (buff[22] << 8) | buff[23];
        slave_fan_speed  = buff[24];

        // 从机上传的12路检测值
        slave_5_5V_TX1_JC = buff[25];
        slave_5_5V_TX2_JC = buff[26];
        slave_5_5V_TX3_JC = buff[27];
        slave_5_5V_TX4_JC = buff[28];
        slave_5_5V_RX_JC  = buff[29];
        slave_12V_CJ_JC   = buff[30];
        slave_12V_FJ_JC   = buff[31];
        slave_3_4V2_JC    = buff[32];
        slave_3_4V1_JC    = buff[33];
        slave_N5V1_JC     = buff[34];
        slave_N5V2_JC     = buff[35];
        slave_28VIN_JC    = buff[36];

        // 根据控制状态和检测值更新电压传感器状态字节
        Power_Voltage_Status_Update();

        // 如果上位机正在等待实时状态查询，则通知主机已经收到从机新一帧状态
        if (slave_status_wait_flag != 0)
        {
            slave_status_update_flag = 1;
        }
				slave_data_ready_flag = 1;
        // 释放互斥量
        xSemaphoreGive(FillBuffMutex);
    }
}
/*-------------------- 从机数据解析区 END --------------------*/



void DATA_Convert() // 数据转换
{
  uint32_t temp_current = 0;
    compute_Voltage();                                  // 计算平均值
    Weighted_Moving_Average(Average, Average_filter); // 加权滤波
    /*-------------------- 主机ADC计算区 BEGIN --------------------*/
    wendu = Temp_transition_int(ADC_TEMP);
//    value_N5V1_I = -2.070033776556028E-09 * ADC_N5V1_I*ADC_N5V1_I*ADC_N5V1_I + 5.079413384152814E-06 * ADC_N5V1_I*ADC_N5V1_I + 0.4611438213465698 * ADC_N5V1_I + -0.2808693628614574;
//    value_12v_CJ_I = 1.0658096332012106E-08 * ADC_12v_CJ_I*ADC_12v_CJ_I*ADC_12v_CJ_I + -3.812790968546042E-05 * ADC_12v_CJ_I*ADC_12v_CJ_I + 0.2933818202987853 * ADC_12v_CJ_I + -9.29654838130663;

    /*-------------------- 主机ADC计算区 END --------------------*/

    // 过流保护预留，默认关闭，后面调试好阈值后再打开
    Power_Over_Current_Check();


    // 获取互斥量
    if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
    {                       
                // 帧头
                power_status_buff[0] = 0x7E;
                power_status_buff[1] = 0x7E;
                //数据长度，下面有效数据是21个字节
                power_status_buff[2] = 0x15;
                //命令字
                power_status_buff[3] = 0x10;

								//有效数据
								Power_Voltage_Status_Update();
								//电压传感器状态字节由Power_Voltage_Status_Update更新
								Power_Buff_U16_Update(5, slave_5_5V_TX1_I);  //5V5_TX1电流大小，从机已校准，1代表100mA
								Power_Buff_U16_Update(7, slave_5_5V_TX2_I);  //5V5_TX2电流大小，从机已校准，1代表100mA
								Power_Buff_U16_Update(9, slave_5_5V_TX3_I);  //5V5_TX3电流大小，从机已校准，1代表100mA
								Power_Buff_U16_Update(11, slave_5_5V_TX4_I); //5V5_TX4电流大小，从机已校准，1代表100mA
								Power_Buff_U16_Update(13, slave_5_5V_RX_I);  //5V5_RX1电流大小，从机已校准，1代表100mA
								Power_Buff_U16_Update(15, (uint16_t)value_12v_CJ_I); //12V电流大小，主机12V_CJ ，1代表100mA

								temp_current = slave_3_4V2_I + slave_3_4V1_I;
//								if (temp_current > 0xFFFF)
//								{
//									temp_current = 0xFFFF;
//								}
								Power_Buff_U16_Update(17, (uint16_t)temp_current); //3V4电流大小，从机两路校准后相加，1代表100mA

								temp_current = value_N5V1_I + slave_N5V2_I;

								Power_Buff_U16_Update(19, (uint16_t)temp_current); //N5V电流大小，主机N5V1 + 从机N5V2，1代表100mA

								Power_Buff_U16_Update(21, slave_28VIN_I); //28V电流大小，从机已校准，1代表100mA
                // 温度传感器
                power_status_buff[23] = Temp_To_Byte(wendu);
                //风扇转速
                power_status_buff[24] = slave_fan_speed;

                //校验和（8位校验和）
                Power_Buff_Check_Update();
                //帧尾
                power_status_buff[26] = 0x0D;
                power_status_buff[27] = 0x0A;


        // 释放互斥量
    xSemaphoreGive(FillBuffMutex);
    }
}


void test()
{
	RCC_ClocksTypeDef RCC_CLK;
	uint32_t temp_current = 0;
	RCC_GetClocksFreq(&RCC_CLK); // Get chip frequencies
    // 获取互斥量
    if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
    { 
	printf("\n-----------------------------------------------\n");
	printf("主机ADC采集值和计算值\n\n");
	printf("value_TEMP %d [%d]\n", value_TEMP, ADC_TEMP);
	printf("value_N5V1_I %.2f [%d]\n", value_N5V1_I / 10.0, ADC_N5V1_I);
	printf("value_12v_CJ_I %.2f [%d]\n", value_12v_CJ_I / 10.0, ADC_12v_CJ_I);

	printf("\n从机上传电流值\n");
	printf("slave_5_5V_TX1_I %.2f \n", slave_5_5V_TX1_I / 10.0);
	printf("slave_5_5V_TX2_I %.2f \n", slave_5_5V_TX2_I / 10.0);
	printf("slave_5_5V_TX3_I %.2f \n", slave_5_5V_TX3_I / 10.0);
	printf("slave_5_5V_TX4_I %.2f \n", slave_5_5V_TX4_I / 10.0);
	printf("slave_5_5V_RX_I %.2f \n", slave_5_5V_RX_I / 10.0);
	printf("slave_12V_FJ_I %.2f \n", slave_12V_FJ_I / 10.0);
	printf("slave_3_4V2_I %.2f \n", slave_3_4V2_I / 10.0);
	printf("slave_3_4V1_I %.2f \n", slave_3_4V1_I / 10.0);
	printf("slave_N5V2_I %.2f \n", slave_N5V2_I / 10.0);
	printf("slave_28VIN_I %.2f \n", slave_28VIN_I / 10.0);

	printf("\n上位机回传合成电流值\n");
	temp_current = slave_3_4V2_I + slave_3_4V1_I;
	printf("3_4V_I %.2f \n", temp_current / 10.0);
	temp_current = value_N5V1_I + slave_N5V2_I;
	printf("N5V_I %.2f\n", temp_current / 10.0);
	printf("fan_speed_value =%d \n", slave_fan_speed);
	

	printf("\n---从机上传检测值----\n");
	printf("slave_5_5V_TX1_JC =%d \n", slave_5_5V_TX1_JC);
	printf("slave_5_5V_TX2_JC =%d \n", slave_5_5V_TX2_JC);
	printf("slave_5_5V_TX3_JC =%d \n", slave_5_5V_TX3_JC);
	printf("slave_5_5V_TX4_JC =%d \n", slave_5_5V_TX4_JC);
	printf("slave_5_5V_RX_JC =%d \n", slave_5_5V_RX_JC);
	printf("slave_12V_CJ_JC =%d \n", slave_12V_CJ_JC);
	printf("slave_12V_FJ_JC =%d \n", slave_12V_FJ_JC);
	printf("slave_3_4V2_JC =%d \n", slave_3_4V2_JC);
	printf("slave_3_4V1_JC =%d \n", slave_3_4V1_JC);
	printf("slave_N5V1_JC =%d \n", slave_N5V1_JC);
	printf("slave_N5V2_JC =%d \n", slave_N5V2_JC);
	printf("slave_28VIN_JCU =%d \n", slave_28VIN_JC);

	printf("\n主机控制输出和检测值\n");
	printf("V28VIN_JCD =%d \n", V28VIN_JCD);
	        // 释放互斥量
    xSemaphoreGive(FillBuffMutex);
    }

//	printf("-----------------------------------------------\n");
//	printf("当前系统主频: %dMHz\r\n", SystemCoreClock / 1000000);
//	printf("SYSCLK      : %dMHz\r\n", RCC_CLK.SYSCLK_Frequency / 1000000);
//	printf("HCLK        : %dMHz\r\n", RCC_CLK.HCLK_Frequency / 1000000);
//	printf("PCLK1       : %dMHz\r\n", RCC_CLK.PCLK1_Frequency / 1000000);
//	printf("PCLK2       : %dMHz\r\n", RCC_CLK.PCLK2_Frequency / 1000000);

}

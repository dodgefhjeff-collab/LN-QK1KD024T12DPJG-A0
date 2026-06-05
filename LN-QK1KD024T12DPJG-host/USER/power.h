#ifndef __POWER_H
#define	__POWER_H	   


#include "sys.h"
#include <math.h>
#include "delay.h"
#include "sys.h"
#include "usart.h"
#include "GPIO.h"
#include "nvic.h"
#include "adc.h"
#include "dma.h"
#include "tim.h"
#include "crc.h"

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "queue.h"
#include "semphr.h"



extern uint16_t ADC_results[M];
extern uint8_t power_status_buff[28];

extern uint16_t slave_5_5V_TX1_I;
extern uint16_t slave_5_5V_TX2_I;
extern uint16_t slave_5_5V_TX3_I;
extern uint16_t slave_5_5V_TX4_I;
extern uint16_t slave_5_5V_RX_I;
extern uint16_t slave_12V_FJ_I;
extern uint16_t slave_3_4V1_I;
extern uint16_t slave_3_4V2_I;
extern uint16_t slave_N5V2_I;
extern uint16_t slave_28VIN_I;
extern uint8_t slave_fan_speed;

extern uint8_t slave_5_5V_TX1_JC;
extern uint8_t slave_5_5V_TX2_JC;
extern uint8_t slave_5_5V_TX3_JC;
extern uint8_t slave_5_5V_TX4_JC;
extern uint8_t slave_5_5V_RX_JC;
extern uint8_t slave_12V_CJ_JC;
extern uint8_t slave_12V_FJ_JC;
extern uint8_t slave_3_4V2_JC;
extern uint8_t slave_3_4V1_JC;
extern uint8_t slave_N5V1_JC;
extern uint8_t slave_N5V2_JC;
extern uint8_t slave_28VIN_JC;



#define value_TEMP     ADC_results[0]  // 1 - PA5
#define value_N5V1_I   ADC_results[1]  // 2 - PA6
#define value_12v_CJ_I ADC_results[2]  // 3 - PA7


#define ADC_TEMP     Average_filter[0]  // 1 - PA5
#define ADC_N5V1_I   Average_filter[1]  // 2 - PA6
#define ADC_12v_CJ_I Average_filter[2]  // 3 - PA7


typedef struct
{
	uint8_t OV_FLAG;		
	uint8_t UV_FLAG;		

	uint16_t Restore_cycle;
	uint16_t Filtering_cycle;

} FAULT_Assemble;


extern uint8_t over_current_status;
extern uint8_t slave_data_ready_flag;
extern uint8_t voltage_hiccup_try_status;

void test(void);						
void DATA_Convert(void); 		
void ON_OFF(uint8_t ger);
void Power_Over_Current_Check(void);
void Slave_Data_Update(uint8_t *buff, uint16_t len);
void Power_Voltage_Status_Update(void);
uint8_t Power_Fault_Delay_Check(void);
void Power_Fault_Delay_Reset(void);
void Power_Fault_Shutdown(uint8_t voltage_status);
void Power_Fault_Recover(uint8_t old_status, uint8_t now_status);
void Power_Fault_Hiccup_Check(void);
void Power_Fault_Hiccup_Tick_Reset(uint8_t fault_status);

#endif


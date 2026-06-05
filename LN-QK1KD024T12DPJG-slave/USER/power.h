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



#define value_5_5V_TX2_I ADC_results[0] 
#define value_N5V2_I     ADC_results[1] 
#define value_5_5V_RX_I  ADC_results[2] 
#define value_5_5V_TX1_I ADC_results[3] 
#define value_12V_FJ_I   ADC_results[4] 
#define value_28VIN_I    ADC_results[5] 
#define value_5_5V_TX3_I ADC_results[6] 
#define value_5_5V_TX4_I ADC_results[7] 
#define value_3_4V2_I    ADC_results[8] 
#define value_3_4V1_I    ADC_results[9] 



#define ADC_5_5V_TX2_I Average_filter[0] 
#define ADC_N5V2_I     Average_filter[1] 
#define ADC_5_5V_RX_I  Average_filter[2] 
#define ADC_5_5V_TX1_I Average_filter[3] 
#define ADC_12V_FJ_I   Average_filter[4] 
#define ADC_28VIN_I    Average_filter[5] 
#define ADC_5_5V_TX3_I Average_filter[6] 
#define ADC_5_5V_TX4_I Average_filter[7] 
#define ADC_3_4V2_I    Average_filter[8] 
#define ADC_3_4V1_I    Average_filter[9] 





extern float vin_filtered;    
extern float iout_filtered;
extern float vout_filtered;

extern uint8_t vo1_shutdown_flag;
extern uint8_t vo2_shutdown_flag; 

extern uint8_t vo1_startup_flag;
extern uint8_t vo2_startup_flag;
extern uint8_t vo1_startup_counter;
extern uint8_t vo2_startup_counter;
extern uint8_t vo3_startup_flag;      
extern uint16_t vo3_startup_counter; 

typedef struct
{
	uint8_t OV_FLAG;		
	uint8_t UV_FLAG;		

	uint16_t Restore_cycle;
	uint16_t Filtering_cycle;

} FAULT_Assemble;


extern uint16_t fatal_error_flag;
extern uint8_t error_flag;
extern uint8_t fan_speed_value;

void test(void);						
void DATA_Convert(void); 		

#endif


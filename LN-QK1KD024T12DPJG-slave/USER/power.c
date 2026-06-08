#include "power.h"
#include "ADC.h"
#include "GPIO.H"




uint16_t fatal_error_flag = 0;
uint8_t error_flag = 0;
uint8_t tim2_up_flag = 0;
uint16_t ADC_results[M];
uint8_t fan_speed_value = 0;



// ¼
extern EventGroupHandle_t EventHandle;
// 
extern xSemaphoreHandle FillBuffMutex;
extern int16_t wendu;

uint16_t vo1_voltage = 0;
uint16_t vo1_current = 0; 

void Slave_Buff_U16_Update(uint8_t index, uint16_t data)
{
    USART3_TX_BUF[index] = (uint8_t)((data >> 8) & 0XFF);
    USART3_TX_BUF[index + 1] = (uint8_t)(data & 0XFF);
}

void DATA_Convert() 
{
    uint8_t i = 0;
    uint8_t check = 0;
		compute_Voltage();				
		Weighted_Moving_Average(Average, Average_filter); 

    /*-------------------- 从机ADC计算区 BEGIN --------------------*/

	

		ADC_5_5V_TX2_I = ADC_5_5V_TX2_I > 2040 ? ADC_5_5V_TX2_I - 2040 : 0;   
		ADC_5_5V_TX1_I = ADC_5_5V_TX1_I > 2044 ? ADC_5_5V_TX1_I - 2044 : 0;  
		ADC_5_5V_TX4_I = ADC_5_5V_TX4_I > 2042 ? ADC_5_5V_TX4_I - 2042 : 0;
		ADC_5_5V_TX3_I = ADC_5_5V_TX3_I > 2042 ? ADC_5_5V_TX3_I - 2042 : 0;
		ADC_5_5V_RX_I = ADC_5_5V_RX_I > 2024 ? ADC_5_5V_RX_I - 2024 : 0; 
	
	
	
		ADC_3_4V2_I = ADC_3_4V2_I > 407 ? ADC_3_4V2_I - 407 : 0;  
		ADC_3_4V1_I = ADC_3_4V1_I > 405 ? ADC_3_4V1_I - 405 : 0;  
		ADC_12V_FJ_I = ADC_12V_FJ_I > 2036 ? ADC_12V_FJ_I - 2036 : 0;    
		ADC_28VIN_I = ADC_28VIN_I > 2040 ? ADC_28VIN_I - 2021 : 0;   
		ADC_N5V2_I = ADC_N5V2_I > 2068 ? ADC_N5V2_I - 2068 : 0;  

	value_5_5V_TX2_I = -6.217563124E-10*ADC_5_5V_TX2_I*ADC_5_5V_TX2_I*ADC_5_5V_TX2_I + 3.249119645E-07*ADC_5_5V_TX2_I*ADC_5_5V_TX2_I + 0.18454259*ADC_5_5V_TX2_I + 0.1109548589;
	value_5_5V_TX1_I = -3.056242188E-09*ADC_5_5V_TX1_I*ADC_5_5V_TX1_I*ADC_5_5V_TX1_I + 5.66995205E-06*ADC_5_5V_TX1_I*ADC_5_5V_TX1_I + 0.1809164049*ADC_5_5V_TX1_I + 0.5407559861;
	value_5_5V_TX4_I = 3.231294456E-10*ADC_5_5V_TX4_I*ADC_5_5V_TX4_I*ADC_5_5V_TX4_I + -9.139416161E-07*ADC_5_5V_TX4_I*ADC_5_5V_TX4_I + 0.1839290367*ADC_5_5V_TX4_I + -0.1213024046;
	value_5_5V_TX3_I = -3.396122062E-10*ADC_5_5V_TX3_I*ADC_5_5V_TX3_I*ADC_5_5V_TX3_I + 6.561760061E-07*ADC_5_5V_TX3_I*ADC_5_5V_TX3_I + 0.1825179593*ADC_5_5V_TX3_I + 0.2313401128;
	value_5_5V_RX_I = -2.689260629E-11*ADC_5_5V_RX_I*ADC_5_5V_RX_I*ADC_5_5V_RX_I + -8.450603208E-08*ADC_5_5V_RX_I*ADC_5_5V_RX_I + 0.06167282798*ADC_5_5V_RX_I + -1.114233054;
	value_3_4V2_I = 2.667113851E-10*ADC_3_4V2_I*ADC_3_4V2_I*ADC_3_4V2_I + -2.395069504E-07*ADC_3_4V2_I*ADC_3_4V2_I + 0.06452989913*ADC_3_4V2_I + -0.02003623185;
	value_3_4V1_I = 4.8198793E-10*ADC_3_4V1_I*ADC_3_4V1_I*ADC_3_4V1_I + -9.665443741E-07*ADC_3_4V1_I*ADC_3_4V1_I + 0.07050232372*ADC_3_4V1_I + -0.04582712492;
	value_N5V2_I = 3.149420228E-10*ADC_N5V2_I*ADC_N5V2_I*ADC_N5V2_I + -3.1282751E-07*ADC_N5V2_I*ADC_N5V2_I + 0.04081873774*ADC_N5V2_I + -0.01229958957;
	value_12V_FJ_I = -2.508130346E-10*ADC_12V_FJ_I*ADC_12V_FJ_I*ADC_12V_FJ_I + 7.007611177E-07*ADC_12V_FJ_I*ADC_12V_FJ_I + 0.06080246012*ADC_12V_FJ_I + 0.1084773904;
	value_28VIN_I = -6.018718247E-06*ADC_28VIN_I*ADC_28VIN_I*ADC_28VIN_I + 0.002798011637*ADC_28VIN_I*ADC_28VIN_I + 4.624619319*ADC_28VIN_I + 3.577988344;
	



	if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
	{
					
		
				USART3_TX_BUF[0] = 0x7E;
				USART3_TX_BUF[1] = 0x7E;
				USART3_TX_BUF[2] = 0x21;
				USART3_TX_BUF[3] = 0x10;
	
				// 有效数据，高字节在前，低字节在后；电流值已经校准，1代表100mA
				Slave_Buff_U16_Update(4, value_5_5V_TX2_I);
				Slave_Buff_U16_Update(6, value_N5V2_I);
				Slave_Buff_U16_Update(8, value_5_5V_RX_I);
				Slave_Buff_U16_Update(10, value_5_5V_TX1_I);
				Slave_Buff_U16_Update(12, value_12V_FJ_I);
				Slave_Buff_U16_Update(14, value_28VIN_I);
				Slave_Buff_U16_Update(16, value_5_5V_TX3_I);
				Slave_Buff_U16_Update(18, value_5_5V_TX4_I);
				Slave_Buff_U16_Update(20, value_3_4V2_I);
				Slave_Buff_U16_Update(22, value_3_4V1_I);

				// 风机转速档位
				USART3_TX_BUF[24] = fan_speed_value;

				// 12路检测值，1表示检测到输出，0表示没有检测到输出
				USART3_TX_BUF[25] = V5_5V_TX1_JC;
				USART3_TX_BUF[26] = V5_5V_TX2_JC;
				USART3_TX_BUF[27] = V5_5V_TX3_JC;
				USART3_TX_BUF[28] = V5_5V_TX4_JC;
				USART3_TX_BUF[29] = V5_5V_RX_JC;
				USART3_TX_BUF[30] = V12V_CJ_JC;
				USART3_TX_BUF[31] = V12V_FJ_JC;
				USART3_TX_BUF[32] = V3_4V2_JC;
				USART3_TX_BUF[33] = V3_4V1_JC;
				USART3_TX_BUF[34] = VN5V1_JC;
				USART3_TX_BUF[35] = VN5V2_JC;
				USART3_TX_BUF[36] = V28VIN_JC;

					// 校验和（8位校验和）
        for (i = 2; i < 37; i++)
        {
            check += USART3_TX_BUF[i];
        }
					USART3_TX_BUF[37] = check;
					// 帧尾
					USART3_TX_BUF[38] = 0x0D;
					USART3_TX_BUF[39] = 0x0A;


		// ͷŻ
    xSemaphoreGive(FillBuffMutex);
	}
}


void test()
{
	RCC_ClocksTypeDef RCC_CLK;
	RCC_GetClocksFreq(&RCC_CLK); // Get chip frequencies

	printf("\n-----------------------------------------------\n");
	printf("从机ADC采集值和计算值\n");
	printf("value_5_5V_TX1_I %.2f [%d]\n", value_5_5V_TX1_I / 100.0, ADC_5_5V_TX1_I);
	printf("value_5_5V_TX2_I %.2f [%d]\n", value_5_5V_TX2_I / 100.0, ADC_5_5V_TX2_I);
	printf("value_5_5V_TX3_I %.2f [%d]\n", value_5_5V_TX3_I / 100.0, ADC_5_5V_TX3_I);
	printf("value_5_5V_TX4_I %.2f [%d]\n", value_5_5V_TX4_I / 100.0, ADC_5_5V_TX4_I);
	printf("value_5_5V_RX_I %.2f [%d]\n", value_5_5V_RX_I / 100.0, ADC_5_5V_RX_I);
	printf("value_12V_FJ_I %.2f [%d]\n", value_12V_FJ_I / 100.0, ADC_12V_FJ_I);
	printf("value_3_4V2_I %.2f [%d]\n", value_3_4V2_I / 100.0, ADC_3_4V2_I);
	printf("value_3_4V1_I %.2f [%d]\n", value_3_4V1_I / 100.0, ADC_3_4V1_I);
	printf("value_N5V2_I %.2f [%d]\n", value_N5V2_I / 100.0, ADC_N5V2_I);
	printf("value_28VIN_I %.2f [%d]\n", value_28VIN_I / 100.0, ADC_28VIN_I);
	printf("fan_speed_value =%d \n", fan_speed_value);

	printf("\n从机检测值\n");
	printf("V5_5V_TX1_JC =%d \n", V5_5V_TX1_JC);
	printf("V5_5V_TX2_JC =%d \n", V5_5V_TX2_JC);
	printf("V5_5V_TX3_JC =%d \n", V5_5V_TX3_JC);
	printf("V5_5V_TX4_JC =%d \n", V5_5V_TX4_JC);
	printf("V5_5V_RX_JC =%d \n", V5_5V_RX_JC);
	printf("V12V_CJ_JC =%d \n", V12V_CJ_JC);
	printf("V12V_FJ_JC =%d \n", V12V_FJ_JC);
	printf("V3_4V2_JC =%d \n", V3_4V2_JC);
	printf("V3_4V1_JC =%d \n", V3_4V1_JC);
	printf("VN5V1_JC =%d \n", VN5V1_JC);
	printf("VN5V2_JC =%d \n", VN5V2_JC);
	printf("V28VIN_JC =%d \n", V28VIN_JC);

//	printf("-----------------------------------------------\n");
//	printf("SystemCoreClock: %dMHz\r\n", SystemCoreClock / 1000000);
//	printf("SYSCLK      : %dMHz\r\n", RCC_CLK.SYSCLK_Frequency / 1000000);
//	printf("HCLK        : %dMHz\r\n", RCC_CLK.HCLK_Frequency / 1000000);
//	printf("PCLK1       : %dMHz\r\n", RCC_CLK.PCLK1_Frequency / 1000000);
//	printf("PCLK2       : %dMHz\r\n", RCC_CLK.PCLK2_Frequency / 1000000);

}

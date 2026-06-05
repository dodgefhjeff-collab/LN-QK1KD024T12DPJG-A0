/*
**----------------------------------ļϢ------------------------------------
** ļ: main.c
** Ա: 
** : 2021-9-22
** ĵ:
**
**----------------------------------汾Ϣ------------------------------------
** 汾: V0.1
** 汾˵: ʼ汾
**
**------------------------------------------------------------------------------
*/

#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"
#include "queue.h"
#include "semphr.h"

#include <math.h>
#include "delay.h"
#include "sys.h"
#include "usart.h"
#include "GPIO.h"
#include "nvic.h"
#include "adc.h"
#include "dma.h"
#include "tim.h"
#include "power.h"
#include "PWM.h"
#include "PmbusDrive.h"

/*--------------------    --------------------*/
#define Mversion 1 
#define Sversion 1 
#define uart_debug 0
#define Event_bit_ledlink (1 << 0)

#define Rp 10000  // 10k
#define T2 298.15 // T2,273.15+25.0
#define Bx 3435.0 // Bֵ
#define Ka 273.15

#define uart_board_RxBuff USART3_RX_BUF
#define uart_CAP_RxBuff USART3_RX_BUF
#define uart_board_TxBuff USART_TX_BUF
#define uart_CAP_TxBuff USART_TX_BUF

// ȼԽȼԽ
#define ADC_TASK_PRIO 4
#define START_TASK_PRIO 1
#define TEST_TASK_PRIO 2
#define USART_TASK_PRIO 6
#define DELAY_MONITOR_TASK_PRIO 4 // ӳټ
#define FAN_PWM_MAX 899 // PWM最大值，TIM1 PWM频率约10kHz
#define SLAVE_ADC_AUTO_UPLOAD_ENABLE 1 // 1:auto upload; 0:only reply 0x10 query

// ջС
#define ADC_STK_SIZE 150
#define TEST_STK_SIZE 350
#define START_STK_SIZE 256
#define BoardMsg_STK_SIZE 128
#define USART_STK_SIZE 128


// 
#if uart_debug
TaskHandle_t TESTTask_Handler;
#endif
TaskHandle_t ADCTask_Handler;
TaskHandle_t StartTask_Handler;
TaskHandle_t BoardMsgTask_Handler;
TaskHandle_t UARTTask_Handler;




// 
xSemaphoreHandle FillBuffMutex = NULL;

// ź
xSemaphoreHandle SemaphoerCapOVPHandle = NULL;

// ¼
EventGroupHandle_t EventHandle = NULL;

// о Ϣ

// QueueHandle_t Queuehandler_Uart3Buff = NULL;
QueueHandle_t Queuehandler_USART = NULL;
QueueHandle_t Queuehandler_ModOutNum = NULL;
// Ϣлôָķʽ

queue_data Queue_USART; // ôڽջ
// queue_data Queue_Uart3Buff; // ýջ

/*--------------------     --------------------*/

// Դ״̬
uint8_t power_status_buff[20] = {0x00};
uint8_t fan_ack_buff[8] = {0x7E, 0x7E, 0x01, 0x20, 0x00, 0x21, 0x0D, 0x0A}; // ٿӦ

/*-------------------- 串口流式缓存区 BEGIN --------------------*/
#define USART_STREAM_BUFF_LEN 150
uint8_t USART3_STREAM_BUFF[USART_STREAM_BUFF_LEN];
uint16_t USART3_STREAM_SIZE = 0;
/*-------------------- 串口流式缓存区 END --------------------*/

static const uint16_t DELAY_MS = 2000;                // ӳʱ䣨2000ms
/*--------------------     --------------------*/
#if uart_debug
void test_task(void *pvParameters);
#endif
int fputc(int ch, FILE *f); // ضc⺯printfڣضʹprintf
int fgetc(FILE *f);         // ضc⺯scanfڣдʹscanfgetcharȺ
void SYS_Init(void);        // ϵͳʼ
void start_task(void *pvParameters);
void ADC_task(void *pvParameters);
//void BoardMsg_task(void *pvParameters);
void LED_task(void *pvParameters);   // LED指示灯任务
void USART_task(void *pvParameters); // USART接收任务
uint8_t USART_Get_Check(uint8_t *buff, uint16_t len); // 计算校验和
uint8_t USART_Check_Frame(uint8_t *buff, uint16_t len); // 检查一帧数据是否正确
void USART_Frame_Process(uint8_t *buff, uint16_t len);  // 串口3单帧处理
void USART_Buff_Process(uint8_t *buff, uint16_t len);   // 串口3接收缓冲区循环拆帧

/*******************************************************************************
** 函数名称: main
** 功能描述: 主函数
** 参数说明: None
** 返回说明: None
** 创建人员: 胡兴明
** 创建日期: 2021-09-22
**------------------------------------------------------------------------------
** 修改人员:
** 修改日期:
** 修改描述:
**------------------------------------------------------------------------------
********************************************************************************/
int main(void)
{

    GPIO_init_all(); // 所有IO初始化
    SYS_Init();      // 初始化

//		EN_12V1_ON;
//		EN_12V2_ON;
    // 创建队列
    Queuehandler_USART = xQueueCreate(4, sizeof(Queue_USART)); // 创建uart3接收缓冲
		Queuehandler_ModOutNum = xQueueCreate(1, 1);
    // 创建互斥量
    FillBuffMutex = xSemaphoreCreateMutex();

    // 创建二值信号量
    if (SemaphoerCapOVPHandle == NULL)
    {
        SemaphoerCapOVPHandle = xSemaphoreCreateBinary();
    }
    // 创建事件组
    EventHandle = xEventGroupCreate();
    if (Queuehandler_USART == NULL)
    {
        Queuehandler_USART = xQueueCreate(4, sizeof(Queue_USART)); // 创建队列
    }
    if (Queuehandler_ModOutNum == NULL)
    {
        Queuehandler_ModOutNum = xQueueCreate(1, 1); // 创建队列
    }
    GPIO_IIC_OF_PMBUS_Init();
    while (1)
    {
        // 创建开始任务
        xTaskCreate((TaskFunction_t)start_task,
                    (const char *)"start_task",
                    (uint16_t)START_STK_SIZE,
                    (void *)NULL,
                    (UBaseType_t)START_TASK_PRIO,
                    (TaskHandle_t *)&StartTask_Handler);
        // 启动任务调度
        vTaskStartScheduler();
    }
}



void ADC_task(void *pvParameters)
{
    while (1)
    {

				compute_Voltage(); // filter calculation
				DATA_Convert();    // data convert

#if SLAVE_ADC_AUTO_UPLOAD_ENABLE
                // ADC status auto upload to master
                if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
                {
                    usart_Sen_dma(3, USART3_TX_BUF, 40);
                    vTaskDelay(4);
                    xSemaphoreGive(FillBuffMutex);
                }
#endif

        vTaskDelay(20);
    }
}

uint8_t USART_Get_Check(uint8_t *buff, uint16_t len)
{
    uint16_t i = 0;
    uint8_t check = 0;

    // 校验范围：数据长度 + 命令字 + 有效数据
    for (i = 2; i < len - 3; i++)
    {
        check += buff[i];
    }

    return check;
}

uint8_t USART_Check_Frame(uint8_t *buff, uint16_t len)
{
    uint16_t frame_len = 0;

    if (len < 7)
    {
        return 0;
    }

    // 帧头
    if (buff[0] != 0x7E || buff[1] != 0x7E)
    {
        return 0;
    }

    // 帧长度 = 帧头2 + 数据长度1 + 命令字1 + 有效数据N + 校验1 + 帧尾2
    frame_len = buff[2] + 7;
    if (len != frame_len)
    {
        return 0;
    }

    // 帧尾
    if (buff[len - 2] != 0x0D || buff[len - 1] != 0x0A)
    {
        return 0;
    }

    // 校验和
    if (buff[len - 3] != USART_Get_Check(buff, len))
    {
        return 0;
    }

    return 1;
}

void USART_Frame_Process(uint8_t *buff, uint16_t len)
{
    // check frame head, length, checksum and tail
    if (USART_Check_Frame(buff, len) == 0)
    {
        return;
    }

    // status query, length must be 0, refresh and reply one frame immediately
    if (buff[3] == 0x10 && buff[2] == 0x00)
    {
        DATA_Convert();

        // get mutex
        if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
        {
            usart_Sen_dma(3, USART3_TX_BUF, 40);
            vTaskDelay(4);

            // release mutex
            xSemaphoreGive(FillBuffMutex);
        }
    }
    // fan speed control, length must be 1, payload is 0~4
    else if (buff[3] == 0x20 && buff[2] == 0x01)
    {
        // reply current fan speed, 0x20 ack frame reserved
        fan_ack_buff[0] = 0x7E;
        fan_ack_buff[1] = 0x7E;
        fan_ack_buff[2] = 0x01;
        fan_ack_buff[3] = 0x20;

        if (buff[4] <= 4)
        {
            Fan_Speed_Set(buff[4]);
            fan_ack_buff[4] = fan_speed_value;
        }
        else
        {
            fan_ack_buff[4] = 0xFF;
        }
        fan_ack_buff[5] = fan_ack_buff[2] + fan_ack_buff[3] + fan_ack_buff[4];
        fan_ack_buff[6] = 0x0D;
        fan_ack_buff[7] = 0x0A;

        // get mutex
        if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
        {
            usart_Sen_dma(3, fan_ack_buff, 8);
            vTaskDelay(4);

            // release mutex
            xSemaphoreGive(FillBuffMutex);
        }
    }
}

void USART_Buff_Process(uint8_t *buff, uint16_t len)
{
    uint16_t i = 0;
    uint16_t j = 0;
    uint16_t frame_len = 0;
    uint16_t copy_len = 0;

    /*-------------------- 串口3流式拆帧区 BEGIN --------------------*/
    // 串口3接收主机数据，支持半帧拼接，也支持一次收到多帧
    for (copy_len = 0; copy_len < len; copy_len++)
    {
        if (USART3_STREAM_SIZE < USART_STREAM_BUFF_LEN)
        {
            USART3_STREAM_BUFF[USART3_STREAM_SIZE] = buff[copy_len];
            USART3_STREAM_SIZE++;
        }
        else
        {
            // 缓冲区满了，说明数据异常，直接清空重新接收
            USART3_STREAM_SIZE = 0;
            break;
        }
    }

    i = 0;
    while (i < USART3_STREAM_SIZE)
    {
        if (USART3_STREAM_BUFF[i] != 0x7E)
        {
            i++;
            continue;
        }
        if ((i + 1) >= USART3_STREAM_SIZE)
        {
            break;
        }
        if (USART3_STREAM_BUFF[i + 1] != 0x7E)
        {
            i++;
            continue;
        }
        if ((i + 2) >= USART3_STREAM_SIZE)
        {
            break;
        }

        frame_len = USART3_STREAM_BUFF[i + 2] + 7;
        if (frame_len > USART_STREAM_BUFF_LEN)
        {
            i++;
            continue;
        }
        if ((i + frame_len) > USART3_STREAM_SIZE)
        {
            break;
        }

        if (USART_Check_Frame(&USART3_STREAM_BUFF[i], frame_len) == 1)
        {
            USART_Frame_Process(&USART3_STREAM_BUFF[i], frame_len);
            i += frame_len;
        }
        else
        {
            i++;
        }
    }

    // 把没有处理完的半帧保留下来，下一次接收继续拼接
    if (i > 0)
    {
        for (j = 0; j < (USART3_STREAM_SIZE - i); j++)
        {
            USART3_STREAM_BUFF[j] = USART3_STREAM_BUFF[i + j];
        }
        USART3_STREAM_SIZE -= i;
    }
    /*-------------------- 串口3流式拆帧区 END --------------------*/
}

void USART_task(void *pvParameters)
{
    BaseType_t xResult = pdFALSE;
    static queue_data queue_usartrx;

    while (1)
    {
        // 串口3接收主机数据
        xResult = xQueueReceive(Queuehandler_USART, &queue_usartrx, portMAX_DELAY);
        if (xResult != pdPASS)
        {
            continue;
        }

        USART_Buff_Process(queue_usartrx.buff_addr, queue_usartrx.buff_size);
    }
}



#if uart_debug
void test_task(void *pvParameters)
{
    char strbuf1[700];
    while (1)
    {

        test();
//        printf("\r\n");
        //        vTaskGetRunTimeStats(strbuf1);
        //        printf("任务           时间             占用");
        //        printf("\n%s\n", strbuf1);
//        vTaskList(strbuf1);
//        printf("-----------------------------------------------\n");
//        printf("任务        当前状态 优先级 最小剩余 创建顺序");
//        printf("\n%s\n", strbuf1);
        vTaskDelay(600);
    }
}

#endif

void start_task(void *pvParameters)
{
    vTaskDelay(DELAY_MS);
//		data_acquisition_enabled = pdTRUE;

    // enter critical
    taskENTER_CRITICAL();

    // ADC task
    if (xTaskCreate((TaskFunction_t)ADC_task,
                    (const char *)"ADC_task",
                    (uint16_t)ADC_STK_SIZE,
                    (void *)NULL,
                    (UBaseType_t)ADC_TASK_PRIO,
                    (TaskHandle_t *)&ADCTask_Handler) != pdPASS)
    {
        printf("ADC_task fail");
    };
#if uart_debug
    if (xTaskCreate((TaskFunction_t)test_task,
                    (const char *)"TEST_task",
                    (uint16_t)TEST_STK_SIZE,
                    (void *)NULL,
                    (UBaseType_t)TEST_TASK_PRIO,
                    (TaskHandle_t *)&TESTTask_Handler) != pdPASS)
    {
        printf("TEST_task fail");
    };
#endif



    if (xTaskCreate((TaskFunction_t)USART_task,
                    (const char *)"USART_task",
                    (uint16_t)USART_STK_SIZE,
                    (void *)NULL,
                    (UBaseType_t)USART_TASK_PRIO,
                    (TaskHandle_t *)&UARTTask_Handler) != pdPASS)
    {
        printf("USART_task fail");
    };

    // exit critical
    taskEXIT_CRITICAL();

    // delete start task
    vTaskDelete(NULL);
}




int fputc(int ch, FILE *f)
{
    /* һֽݵ */
    USART_SendData(DEBUG_USARTx, (uint8_t)ch);

    /* ȴ */
    while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET)
        ;

    return (ch);
}

int fgetc(FILE *f)
{
    while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_RXNE) == RESET)
        ;
    return (int)USART_ReceiveData(DEBUG_USARTx);
}


void SYS_Init()
{
	
    NVIC_init_all(); //  жϳʼ
    MYDMA_Config();  //  DMAáʼ
    Adc_Init();      //  ADCʼ
    GPIO_init_all(); //  GPIOʼ
    //		TIM2_init_all(499,1199);
    Filter_Init(); //  ʼ˲
    delay_init();  //  ʱʼ
		uart3_init(115200); //  ڳʼΪ115200
		TIM1_PWM_Init(FAN_PWM_MAX, 7); //  风机PWM初始化，PA8--TIM1_CH1，约10kHz
		Fan_Speed_Set(0); // 默认风扇停止，高电平停止
		EN_LED1_ON;
	  
}

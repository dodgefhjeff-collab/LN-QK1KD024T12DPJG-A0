/*

**----------------------------------文件信息------------------------------------

** 文件名称: main.c

** 创建人员: 胡兴明

** 创建日期: 2021-9-22

** 文档描述:

**

**----------------------------------版本信息------------------------------------

** 版本代号: V0.1

** 版本说明: 初始版本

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
#include "PmbusDrive.h"
//#include "ntc_temp_table.h"

/*-------------------- 宏 定 义 --------------------*/
#define Mversion 1 // 大版本
#define Sversion 1 // 小版本
#define Event_bit_ledlink (1 << 0)
#define uart_debug 0  // close printf on protocol USART1

#define Rp 10000  // 10k
#define T2 298.15 // T2,273.15+25.0
#define Bx 3435.0 // B值
#define Ka 273.15

#define uart_board_RxBuff USART3_RX_BUF
#define uart_CAP_RxBuff USART3_RX_BUF
#define uart_board_TxBuff USART_TX_BUF
#define uart_CAP_TxBuff USART_TX_BUF

// 任务优先级；数字越大优先级越高
#define ADC_TASK_PRIO 4
#define START_TASK_PRIO 1
#define TEST_TASK_PRIO 2
#define USART_TASK_PRIO 6
//#define LED_TASK_PRIO 2
#define DELAY_MONITOR_TASK_PRIO 4 // 延迟监控任务
#define SLAVE_STATUS_WAIT_TIMEOUT 100 // 上位机查询状态时等待从机刷新超时时间

// 任务堆栈大小
#define ADC_STK_SIZE 150
#define TEST_STK_SIZE 350
#define START_STK_SIZE 256
#define BoardMsg_STK_SIZE 128
//#define LED_STK_SIZE 128
#define USART_STK_SIZE 128

// 任务句柄
#if uart_debug
TaskHandle_t TESTTask_Handler;
#endif
TaskHandle_t ADCTask_Handler;
TaskHandle_t StartTask_Handler;
TaskHandle_t BoardMsgTask_Handler;
TaskHandle_t USART1Task_Handler;
TaskHandle_t USART3Task_Handler;

int16_t wendu = 0;

// 互斥量句柄
xSemaphoreHandle FillBuffMutex = NULL;

// 信号量句柄
xSemaphoreHandle SemaphoerCapOVPHandle = NULL;

// 事件组句柄
EventGroupHandle_t EventHandle = NULL;

// 队列句柄 ，消息队列
QueueHandle_t Queuehandler_USART1 = NULL; // 串口1接收队列，上位机通讯
QueueHandle_t Queuehandler_USART3 = NULL; // 串口3接收队列，从单片机通讯
QueueHandle_t Queuehandler_ModOutNum = NULL;
// 消息队列缓冲区。采用传输指针的方式

queue_data Queue_USART1; // 设置串口1接收缓冲
queue_data Queue_USART3; // 设置串口3接收缓冲

/*-------------------- 变 量 申 明 --------------------*/

// 创建电源状态缓存区
uint8_t power_status_buff[28] = {0x7E, 0x7E, 0x15, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x25, 0x0D, 0x0A};

/*-------------------- 风扇控制风扇控制临时调试应答区 BEGIN --------------------*/
// 注意：下面两个数组是风扇控制临时调试应答，正式联调完成后删除
uint8_t fan_set_success_buff[7] = {0xAA, 0x55, 0x66, 0x77, 0x88, 0x99, 0xBB}; // 风速设置成功，串口1回传上位机，调试完成后删除
uint8_t fan_set_fail_buff[6] = {0xCC, 0x11, 0x22, 0x33, 0x44, 0xDD};          // 风速设置失败临时调试回传预留，当前非法档位不回传


/*-------------------- 风扇转速控制回传开关区 BEGIN --------------------*/
// 后续如果风扇转速控制不需要任何回传，把下面两个宏都改成0即可
#define FAN_SET_STANDARD_REPLY_ENABLE 1 // 标准协议回传：7E 7E 01 20 xx CHECK 0D 0A，关闭后不回标准应答
#define FAN_SET_DEBUG_REPLY_ENABLE    1 // 临时调试成功回传：AA 55 66 77 88 99 BB，关闭后不回调试应答；非法档位不回传
/*-------------------- 风扇转速控制回传开关区 END --------------------*/
/*-------------------- 风扇控制风扇控制临时调试应答区 END --------------------*/

/*-------------------- 串口流式缓存区 BEGIN --------------------*/
#define USART_STREAM_BUFF_LEN 150

uint8_t USART1_STREAM_BUFF[USART_STREAM_BUFF_LEN];
uint16_t USART1_STREAM_SIZE = 0;

uint8_t USART3_STREAM_BUFF[USART_STREAM_BUFF_LEN];
uint16_t USART3_STREAM_SIZE = 0;
/*-------------------- 串口流式缓存区 END --------------------*/

/*-------------------- 上位机实时查询从机状态区 BEGIN --------------------*/
volatile uint8_t slave_status_wait_flag = 0;
volatile uint8_t slave_status_update_flag = 0;
/*-------------------- 上位机实时查询从机状态区 END --------------------*/

static const uint16_t DELAY_MS = 2000;                // 延迟时间（2000ms）

/*-------------------- 函 数 申 明 --------------------*/
#if uart_debug
void test_task(void *pvParameters);
#endif
int fputc(int ch, FILE *f); // 重定向c库函数printf到串口，重定向后可使用printf函数
int fgetc(FILE *f);         // 重定向c库函数scanf到串口，重写向后可使用scanf、getchar等函数
void SYS_Init(void);        // 系统初始化函数
void start_task(void *pvParameters);
void ADC_task(void *pvParameters);
//void BoardMsg_task(void *pvParameters);
void LED_task(void *pvParameters);    // LED指示灯任务
void USART1_task(void *pvParameters); // 串口1接收任务，上位机通讯
void USART3_task(void *pvParameters); // 串口3接收任务，从单片机通讯
void PMBUS_task(void *pvParameters);
//void DelayMonitor_task(void *pvParameters);

uint8_t USART_Check_Frame(uint8_t *buff, uint16_t len); // 检查一帧数据是否正确
uint8_t USART_Get_Check(uint8_t *buff, uint16_t len);   // 计算8位校验和
void USART1_Send(uint8_t *buff, uint16_t len);          // 串口1发送数据给上位机
void USART3_Send(uint8_t *buff, uint16_t len);          // 串口3发送数据给从单片机
void USART1_Frame_Process(uint8_t *buff, uint16_t len); // 串口1单帧处理
void USART3_Frame_Process(uint8_t *buff, uint16_t len); // 串口3单帧处理
void USART1_Buff_Process(uint8_t *buff, uint16_t len);  // 串口1接收缓冲区循环拆帧
void USART3_Buff_Process(uint8_t *buff, uint16_t len);  // 串口3接收缓冲区循环拆帧
uint8_t USART_Wait_Slave_Status(uint16_t timeout_ms); // 等待从机刷新一帧状态

/*******************************************************************************
** 函数名称: main
** 功能描述: 主函数
** 参数说明: None
** 返回说明: None
** 创建人员: 胡兴明
** 创建日期: 2021-09-22
********************************************************************************/
int main(void)
{
    // 注意：删除了重复的 GPIO_init_all()，只保留 SYS_Init() 中的初始化
    SYS_Init();      // 初始化

    // 创建队列
    Queuehandler_USART1 = xQueueCreate(4, sizeof(Queue_USART1)); // 创建串口1接收队列，上位机通讯
    Queuehandler_USART3 = xQueueCreate(4, sizeof(Queue_USART3)); // 创建串口3接收队列，从单片机通讯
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
    if (Queuehandler_USART1 == NULL)
    {
        Queuehandler_USART1 = xQueueCreate(4, sizeof(Queue_USART1)); // ′′?¨?óáD
    }
    if (Queuehandler_USART3 == NULL)
    {
        Queuehandler_USART3 = xQueueCreate(4, sizeof(Queue_USART3)); // ′′?¨?óáD
    }
    if (Queuehandler_ModOutNum == NULL)
    {
        Queuehandler_ModOutNum = xQueueCreate(1, 1); // ′′?¨?óáD
    }
    GPIO_IIC_OF_PMBUS_Init();
#if uart_debug
    printf("\r\nSystem Start...\r\n");
#endif
    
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
        compute_Voltage(); // 滤波计算
        DATA_Convert();    // 数据转换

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

    // 根据数据长度算整帧长度：帧头2 + 长度1 + 命令1 + 数据N + 校验1 + 帧尾2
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

void USART1_Send(uint8_t *buff, uint16_t len)
{
    uint16_t i = 0;

    if (len > USART_TX_LEN)
    {
        return;
    }

    // 获取互斥量
    if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
    {
        for (i = 0; i < len; i++)
        {
            USART_TX_BUF[i] = buff[i];
        }

        usart_Sen_dma(1, USART_TX_BUF, len);
        vTaskDelay(4);

        // 释放互斥量
        xSemaphoreGive(FillBuffMutex);
    }
}

void USART3_Send(uint8_t *buff, uint16_t len)
{
    uint16_t i = 0;

    if (len > USART3_TX_LEN)
    {
        return;
    }

    // 获取互斥量
    if (xSemaphoreTake(FillBuffMutex, portMAX_DELAY) == pdTRUE)
    {
        for (i = 0; i < len; i++)
        {
            USART3_TX_BUF[i] = buff[i];
        }

        usart_Sen_dma(3, USART3_TX_BUF, len);
        vTaskDelay(4);

        // 释放互斥量
        xSemaphoreGive(FillBuffMutex);
    }
}

uint8_t USART_Wait_Slave_Status(uint16_t timeout_ms)
{
    uint16_t wait_time = 0;

    while (wait_time < timeout_ms)
    {
        if (slave_status_update_flag != 0)
        {
            return 1;
        }

        vTaskDelay(1);
        wait_time++;
    }

    return 0;
}

void USART1_Frame_Process(uint8_t *buff, uint16_t len)
{
    if (USART_Check_Frame(buff, len) == 0)
    {
        return;
    }

    if (buff[3] == 0x10)
    {
        // 0x10状态查询，协议要求数据长度必须是0
        if (buff[2] == 0x00)
        {
            // 上位机查询状态，先发给从单片机，等待从机新一帧数据刷新
            slave_status_wait_flag = 1;
            slave_status_update_flag = 0;

            USART3_Send(buff, len);
            USART_Wait_Slave_Status(SLAVE_STATUS_WAIT_TIMEOUT);

            slave_status_wait_flag = 0;

            DATA_Convert();
            USART1_Send(power_status_buff, 28);
        }
    }
    else if (buff[3] == 0x20)
    {
        // 0x20风速控制，风速档位只能是0~4
        if (buff[2] == 0x01 && buff[4] <= 4)
        {
            USART3_Send(buff, len);
        }
        else
        {
            // 收到协议以外的非法风速档位，不设置风机转速，不做任何回传
            return;
        }
    }
    else
    {
        // 上位机下发的其它指令，直接通过串口3发给从单片机
        USART3_Send(buff, len);
    }
}

void USART3_Frame_Process(uint8_t *buff, uint16_t len)
{
    if (USART_Check_Frame(buff, len) == 0)
    {
        return;
    }

    if (buff[3] == 0x10)
    {
        // 从机状态帧，命令0x10，数据长度0x21
        if (buff[2] == 0x21)
        {
            Slave_Data_Update(buff, len);
        }
    }
    else if (buff[3] == 0x20)
    {
        if (buff[2] == 0x01 && buff[4] <= 4)
        {
            /*-------------------- 风扇转速控制回传区 BEGIN --------------------*/
#if FAN_SET_STANDARD_REPLY_ENABLE
            // 标准协议回传：7E 7E 01 20 xx CHECK 0D 0A，关闭FAN_SET_STANDARD_REPLY_ENABLE后不回标准应答
            USART1_Send(buff, len);
#endif

#if FAN_SET_DEBUG_REPLY_ENABLE
            // 临时调试成功回传：AA 55 66 77 88 99 BB，关闭FAN_SET_DEBUG_REPLY_ENABLE后不回调试应答
            USART1_Send(fan_set_success_buff, 7);
#endif
            /*-------------------- 风扇转速控制回传区 END --------------------*/
        }
        else
        {
            // 从机返回非法风速档位，不回传给上位机
            return;
        }
    }
    else
    {
        // 从机其它应答直接回传给上位机
        USART1_Send(buff, len);
    }
}

void USART1_Buff_Process(uint8_t *buff, uint16_t len)
{
    uint16_t i = 0;
    uint16_t j = 0;
    uint16_t frame_len = 0;
    uint16_t copy_len = 0;

    /*-------------------- 串口1流式拆帧区 BEGIN --------------------*/
    // 串口1接收上位机数据，支持半帧拼接，也支持一次收到多帧
    for (copy_len = 0; copy_len < len; copy_len++)
    {
        if (USART1_STREAM_SIZE < USART_STREAM_BUFF_LEN)
        {
            USART1_STREAM_BUFF[USART1_STREAM_SIZE] = buff[copy_len];
            USART1_STREAM_SIZE++;
        }
        else
        {
            // 缓冲区满了，说明数据异常，直接清空重新接收
            USART1_STREAM_SIZE = 0;
            break;
        }
    }

    i = 0;
    while (i < USART1_STREAM_SIZE)
    {
        if (USART1_STREAM_BUFF[i] != 0x7E)
        {
            i++;
            continue;
        }
        if ((i + 1) >= USART1_STREAM_SIZE)
        {
            break;
        }
        if (USART1_STREAM_BUFF[i + 1] != 0x7E)
        {
            i++;
            continue;
        }
        if ((i + 2) >= USART1_STREAM_SIZE)
        {
            break;
        }

        frame_len = USART1_STREAM_BUFF[i + 2] + 7;
        if (frame_len > USART_STREAM_BUFF_LEN)
        {
            i++;
            continue;
        }
        if ((i + frame_len) > USART1_STREAM_SIZE)
        {
            break;
        }

        if (USART_Check_Frame(&USART1_STREAM_BUFF[i], frame_len) == 1)
        {
            USART1_Frame_Process(&USART1_STREAM_BUFF[i], frame_len);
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
        for (j = 0; j < (USART1_STREAM_SIZE - i); j++)
        {
            USART1_STREAM_BUFF[j] = USART1_STREAM_BUFF[i + j];
        }
        USART1_STREAM_SIZE -= i;
    }
    /*-------------------- 串口1流式拆帧区 END --------------------*/
}

void USART3_Buff_Process(uint8_t *buff, uint16_t len)
{
    uint16_t i = 0;
    uint16_t j = 0;
    uint16_t frame_len = 0;
    uint16_t copy_len = 0;

    /*-------------------- 串口3流式拆帧区 BEGIN --------------------*/
    // 串口3接收从机数据，支持半帧拼接，也支持一次收到多帧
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
            USART3_Frame_Process(&USART3_STREAM_BUFF[i], frame_len);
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

void USART1_task(void *pvParameters)
{
    BaseType_t xResult = pdFALSE;
    static queue_data queue_usartrx;

    while (1)
    {
        // 串口1接收上位机数据
        xResult = xQueueReceive(Queuehandler_USART1, &queue_usartrx, portMAX_DELAY);
        if (xResult != pdPASS)
        {
            continue;
        }

        USART1_Buff_Process(queue_usartrx.buff_addr, queue_usartrx.buff_size);
    }
}

void USART3_task(void *pvParameters)
{
    BaseType_t xResult = pdFALSE;
    static queue_data queue_usartrx;

    while (1)
    {
        // 串口3接收从单片机数据
        xResult = xQueueReceive(Queuehandler_USART3, &queue_usartrx, portMAX_DELAY);
        if (xResult != pdPASS)
        {
            continue;
        }

        USART3_Buff_Process(queue_usartrx.buff_addr, queue_usartrx.buff_size);
    }
}

#if uart_debug
void test_task(void *pvParameters)
{
    vTaskDelay(3000); // 等待系统稳定
    
    while (1)
    {
        test();
        printf("\r\n");
        vTaskDelay(600);
    }
}
#endif

void start_task(void *pvParameters)
{
    vTaskDelay(DELAY_MS);
//  data_acquisition_enabled = pdTRUE;

    // 进入临界区
    taskENTER_CRITICAL();

    // ADC采集任务
    if (xTaskCreate((TaskFunction_t)ADC_task,
                    (const char *)"ADC_task",
                    (uint16_t)ADC_STK_SIZE,
                    (void *)NULL,
                    (UBaseType_t)ADC_TASK_PRIO,
                    (TaskHandle_t *)&ADCTask_Handler) != pdPASS)
    {
        printf("ADC_task create fail\n");
    };

#if uart_debug
    if (xTaskCreate((TaskFunction_t)test_task,
                    (const char *)"TEST_task",
                    (uint16_t)TEST_STK_SIZE,
                    (void *)NULL,
                    (UBaseType_t)TEST_TASK_PRIO,
                    (TaskHandle_t *)&TESTTask_Handler) != pdPASS)
    {
        printf("TEST_task create fail\n");
    };
#endif

    if (xTaskCreate((TaskFunction_t)USART1_task,
                    (const char *)"USART1_task",
                    (uint16_t)USART_STK_SIZE,
                    (void *)NULL,
                    (UBaseType_t)USART_TASK_PRIO,
                    (TaskHandle_t *)&USART1Task_Handler) != pdPASS)
    {
        printf("USART1_task create fail\n");
    };

    if (xTaskCreate((TaskFunction_t)USART3_task,
                    (const char *)"USART3_task",
                    (uint16_t)USART_STK_SIZE,
                    (void *)NULL,
                    (UBaseType_t)USART_TASK_PRIO,
                    (TaskHandle_t *)&USART3Task_Handler) != pdPASS)
    {
        printf("USART3_task create fail\n");
    };

    // 退出临界区
    taskEXIT_CRITICAL();

    // 删除开始任务
    vTaskDelete(NULL);
}

/***********************************************************************************
** 函数名称: fputc
** 功能描述:重定向c库函数printf到串口，重定向后可使用printf函数
********************************************************************************/
int fputc(int ch, FILE *f)
{
    /* 发送一个字节数据到串口 */
    USART_SendData(DEBUG_USARTx, (uint8_t)ch);

    /* 等待发送完毕 */
    while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_TXE) == RESET)
        ;

    return (ch);
}

/*******************************************************************************
** 函数名称: fgetc
** 功能描述:重定向c库函数scanf到串口，重写向后可使用scanf、getchar等函数
********************************************************************************/
int fgetc(FILE *f)
{
    /* 等待串口输入数据 */
    while (USART_GetFlagStatus(DEBUG_USARTx, USART_FLAG_RXNE) == RESET)
        ;
    return (int)USART_ReceiveData(DEBUG_USARTx);
}

/*******************************************************************************
** 函数名称: SYS_Init
** 功能描述: 系统初始化函数
** 参数说明: None
** 返回说明: None
** 创建人员: 胡兴明
** 创建日期: 2021-09-22
********************************************************************************/
void SYS_Init()
{
    NVIC_init_all(); //  中断初始化
    MYDMA_Config();  //  DMA配置、初始化
    Adc_Init();      //  ADC初始化
    GPIO_init_all(); //  GPIO初始化
    Filter_Init();   //  初始化滤波器
    delay_init();    //  延时函数初始化
    uart3_init(115200); //  串口3初始化为115200，从单片机通讯       
    uart_init(115200);  //  串口1初始化为115200，上位机通讯
    
    EN_LED_2_ON;
}




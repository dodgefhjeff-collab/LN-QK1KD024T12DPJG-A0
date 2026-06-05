/**
  ******************************************************************************

  ******************************************************************************
  */ 

#include "I2CSlave.h"
#include "usart.h"		
#include "nvic.h"
/*---------IIC1---------------*/
uint8_t Buffer_Rx_IIC1[40];    //接收缓存
uint8_t Rx_Idx_IIC1=0;         //接收计数
uint8_t Flag_RcvOK_IIC1 = 0;   // 接收完成标志
uint8_t Tx_Idx_IIC1=0;         //发送计数
//u8 Response_Message[26]={0x01,0x02,0x03,0x04,0x05,0x06,0x07,0x08,0x09,0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x20,0x21,0x22,0x23,0x24,0x25,0x26};       //发送缓存
uint8_t Response_Message[26]="ABCDEFGHIJKLMNOPQRSTUVWXYZ";       //发送缓存

static __IO uint32_t  I2CTimeout = I2CT_LONG_TIMEOUT;   
//static uint32_t I2C_TIMEOUT_UserCallback(uint8_t errorCode);


/**
  * @brief  I2C I/O配置
  * @param  无
  * @retval 无
  */
static void I2C_GPIO_Config(void)
{
GPIO_InitTypeDef GPIO_InitStructure;
/* 使能与 I2C 有关的时钟 */
	I2C_APBxClock_FUN ( I2C_CLK, ENABLE );
	I2C_GPIO_APBxClock_FUN ( I2C_GPIO_CLK, ENABLE );
	//RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO,ENABLE);
	GPIO_PinRemapConfig(GPIO_Remap_I2C1,ENABLE);			//I/O口重映射开启
// SCL PB8
// SDA PB9
GPIO_InitStructure.GPIO_Pin = I2C_SCL_PIN;
GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;//必须设置为开漏输出，实现iic的线与逻辑
GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
GPIO_Init(I2C_SDA_PORT, &GPIO_InitStructure);

GPIO_InitStructure.GPIO_Pin = I2C_SCL_PIN | I2C_SDA_PIN;
GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;//必须设置为开漏输出，实现iic的线与逻辑
GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
GPIO_Init(I2C_SDA_PORT, &GPIO_InitStructure);
}

/*IIC中断工作参数配置*/
static void I2C_Mode_Configu(void)
{
I2C_InitTypeDef I2C_InitStructure;
NVIC_InitTypeDef NVIC_InitStructure;

I2C_DeInit(I2C1);
I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
I2C_InitStructure.I2C_OwnAddress1 = (I2Cx_OWN_ADDRESS7<<1) | 0x01;                     //从机地址，一定要设置正确  (I2Cx_OWN_ADDRESS7<<1) | 0x01
I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
I2C_InitStructure.I2C_AcknowledgedAddress=  I2C_AcknowledgedAddress_7bit;//
I2C_InitStructure.I2C_ClockSpeed = I2C_Speed;
I2C_Init(I2C1, &I2C_InitStructure);

NVIC_InitStructure.NVIC_IRQChannel = I2C1_EV_IRQn;                         //事件中断
NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
NVIC_Init(&NVIC_InitStructure);

NVIC_InitStructure.NVIC_IRQChannel = I2C1_ER_IRQn;                         //错误中断
NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
NVIC_Init(&NVIC_InitStructure);

I2C_ITConfig(I2C1, I2C_IT_BUF | I2C_IT_EVT |I2C_IT_ERR, ENABLE);
I2C_Cmd(I2C1, ENABLE);
}
/**
  * @brief  I2C 外设(EEPROM)初始化
  * @param  无
  * @retval 无
  */
void I2C_EE_Init(void)
{
	//GetI2cAddr();    //屏蔽地址检测
  I2C_GPIO_Config(); 
  I2C_Mode_Configu();
}


/******************************I2C中断入口**************************************
1：从机中断函数中接收的流程：EV1—>EV2—>EV4。
********************************************************************/
void I2C1_EV_IRQHandler(void)
{
__IO uint32_t SR1Register =0;
__IO uint32_t SR2Register =0;

SR1Register = I2C1->SR1;
SR2Register = I2C1->SR2;

/* I2C1是从机(MSL = 0) */
if((SR2Register &0x0001) != 0x0001)
{
  /* 主机已发送地址，地址为被置位·(ADDR = 1: EV1(包括发送和接收)) */
  if((SR1Register & 0x0002) == 0x0002)
  {
    /* 清除标志位 */
    SR1Register = 0;
    SR2Register = 0;
    Rx_Idx_IIC1=0;
    Tx_Idx_IIC1=0;
		//Usart_SendString(DEBUG_USARTx,"EV1");  //测试
  }
  /* 接收数据(RXNE = 1: EV2) */
  if((SR1Register & 0x0040) == 0x0040)
  {
    Buffer_Rx_IIC1[Rx_Idx_IIC1++] = I2C1->DR;
    SR1Register = 0;
    SR2Register = 0;
		//Usart_SendString(DEBUG_USARTx,"EV2");  //测试
  }
  /* 检测到停止条件(STOPF =1: EV4) */
  if(( SR1Register & 0x0010) == 0x0010)
  {
    I2C1->CR1 |= 0x0001;
    SR1Register = 0;
    SR2Register = 0;
    Flag_RcvOK_IIC1 = 1;
		
		//Usart_SendString(DEBUG_USARTx,"EV4");  //测试
  }
  /* 发送数据(TxE = 1: EV3、EV3-1) */
  if((SR1Register & 0x0080) == 0x0080)
  {
    I2C1->DR = Response_Message[Tx_Idx_IIC1++];//Response_Message[Tx_Idx_IIC1++];
    SR1Register = 0;
    SR2Register = 0;
		//Usart_SendString(DEBUG_USARTx,"EV3、EV3-1");  //测试
  }
  /* 检测到非应答(AF =1: EV3-2) */
  if(( SR1Register & 0x0400) == 0x0400)
  {
    I2C1->SR1 &= 0xFDFF;
    SR1Register = 0;
    SR2Register = 0;
		
		//Usart_SendString(DEBUG_USARTx,"EV3-2");  //测试
  }
}
else 
{
	//Usart_SendString(DEBUG_USARTx,"Warning");  //测试
	 I2C_GenerateSTOP(I2Cx, ENABLE);
}
}

/***********************************************************************************************************************
    上述中断程序中，当主机读取和写入数据时，都会引起地址位被置位，即发生EV1事件（即本中断处理程序中将发送和接收的EV1合并了）；
当主机写入数据时，中断的执行顺序是EV1—>EV2—>EV4，其中有多个数据EV2会多次执行；
当主机读取数据时，中断的执行顺序是EV1—>EV3—>EV3-2，本中断程序中将EV3和EV3-1合并了，若有多个数据，EV3将多次执行。
错误中断处理函数如下：
***********************************************************************************************************************/

void I2C1_ER_IRQHandler(void) 
{

  __IO uint32_t SR1Register =0;
  __IO uint32_t SR2Register =0;
  SR1Register = I2C1->SR1;
  SR2Register = I2C1->SR2;

  if(I2C_GetITStatus(I2C1, I2C_IT_SMBALERT)) 
	  {
			//Usart_SendString(DEBUG_USARTx,"Error---1");  //测试
    }
  else if(I2C_GetITStatus(I2C1, I2C_IT_TIMEOUT)) 
		{
			//Usart_SendString(DEBUG_USARTx,"Error---2");  //测试
    }
  else if(I2C_GetITStatus(I2C1, I2C_IT_PECERR))
		{
			//Usart_SendString(DEBUG_USARTx,"Error---3");  //测试
    }
  else if(I2C_GetITStatus(I2C1, I2C_IT_OVR)) 
		{
			//Usart_SendString(DEBUG_USARTx,"Error---4");  //测试
    }
  else if(I2C_GetITStatus(I2C1, I2C_IT_AF)) 
		{
     I2C_ClearITPendingBit(I2C1, I2C_IT_AF);
			//Usart_SendString(DEBUG_USARTx,"Error---5");  //测试
    }
  else if(I2C_GetITStatus(I2C1, I2C_IT_ARLO)) 
		{
			//Usart_SendString(DEBUG_USARTx,"Error---6");  //测试
    }
  else if(I2C_GetITStatus(I2C1, I2C_IT_BERR))
		{
		 I2C_ClearITPendingBit(I2Cx, I2C_IT_BERR);            //清除中断
     //Usart_SendString(DEBUG_USARTx,"Error-7--Bus error flag");  //测试
    }
  I2C1->CR1 |= 0x0001;
  SR1Register = 0;
  SR2Register = 0;
 // Usart_SendString(DEBUG_USARTx,"Error---");  //测试
	I2C_GenerateSTOP(I2Cx, ENABLE);
}
//发送各种错误进行错误中断不做对应的处理，最后只进行清除寄存器（SR1和SR2）操作



/*********************************************END OF FILE**********************/


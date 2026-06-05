/**
  ******************************************************************************

  ******************************************************************************
  */ 

#include "bsp_i2c_ee.h"
#include "usart.h"
#include "delay.h"
/*---------IIC1---------------*/
uint8_t Buffer_Rx_IIC1[40];      //接收缓存
uint8_t Rx_Idx_IIC1=0;           //接收计数
uint8_t Flag_RcvOK_IIC1 = 0;     //接收完成标志
uint8_t Tx_Idx_IIC1=0;           //发送计数


//总共70个字节
//                                                /**长度**/应答/地址/保留 /编号           
uint8_t Response_Message[70]={0x5a,0x5a,0x64,0x00,0x42,0x00,0x02,0x05,0x00,
	0x00,0x01,0x00,0x31,0x02,0x02,0x01,0x02,0x23,0x20,0x01,0x00,0x01,0x00,0x00,
  0x10,0x12,0x13,0x14,0x15,0x16,0x17,0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1e,0x1f,
  0x20,0x22,0x23,0x24,0x25,0x26,0x27,0x28,0x29,0x2a,0x2b,0x2c,0x2d,0x2e,0x2f,
  0x30,0x32,0x33,0x34,0x35,0x36,0x37,0x38,0x39,0x3a,0X3B,0X3C,0X3D,0X3E,0X3F,0x7B,};
	
uint8_t I2Cx_OWN_ADDRESS7=0x05;  //i2c地址

static __IO uint32_t  I2CTimeout = I2CT_LONG_TIMEOUT;   
static uint32_t I2C_TIMEOUT_UserCallback(uint8_t errorCode);


/**
  * @brief  I2C I/O配置
  * @param  无
  * @retval 无
  */
static void I2C_GPIO_Config(void)
{
GPIO_InitTypeDef GPIO_InitStructure;
/* 使能与 I2C 有关的时钟 */
	EEPROM_I2C_APBxClock_FUN ( EEPROM_I2C_CLK, ENABLE );
	EEPROM_I2C_GPIO_APBxClock_FUN ( EEPROM_I2C_GPIO_CLK, ENABLE );
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	
	GPIO_PinRemapConfig(GPIO_Remap_I2C1,ENABLE);			 //I/O口重映射开启
// SCL PB6
// SDA PB7
  GPIO_InitStructure.GPIO_Pin = EEPROM_I2C_SCL_PIN;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;      //必须设置为开漏输出，实现iic的线与逻辑
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(EEPROM_I2C_SCL_PORT, &GPIO_InitStructure);

  GPIO_InitStructure.GPIO_Pin =  EEPROM_I2C_SDA_PIN;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;     //必须设置为开漏输出，实现iic的线与逻辑
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
  GPIO_Init(EEPROM_I2C_SDA_PORT, &GPIO_InitStructure);
	

// /*GA1 15上拉输入*/		
// GPIO_InitStructure.GPIO_Pin =GPIO_Pin_15;    //
// GPIO_InitStructure.GPIO_Mode =GPIO_Mode_IPU;              //设置成上拉输入
// GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;		     //IO口速度为50MHz
// GPIO_Init(GPIOC, &GPIO_InitStructure);					           //
// /*GA0 PA0上拉输入*/			
// GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;	
// GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;     
// GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; 
// GPIO_Init(GPIOA, &GPIO_InitStructure);	
}

/*IIC中断工作参数配置*/
static void I2C_Mode_Configu(void)
{

I2C_InitTypeDef I2C_InitStructure;
NVIC_InitTypeDef NVIC_InitStructure;

I2C_DeInit(I2C1);
I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_16_9;
I2C_InitStructure.I2C_OwnAddress1 =(I2Cx_OWN_ADDRESS7<<1) | 0x01;        //从机地址，一定要设置正确		(5<<1|1)=B
I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
I2C_InitStructure.I2C_AcknowledgedAddress= I2C_AcknowledgedAddress_7bit;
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

//I2C_ITConfig(I2C1, I2C_IT_BUF | I2C_IT_EVT |I2C_IT_ERR, ENABLE);
I2C_ITConfig(I2C1, I2C_IT_BUF | I2C_IT_EVT , ENABLE);
I2C_Cmd(I2C1, ENABLE);
I2C1->CR1|=I2C_CR1_NOSTRETCH;
}
/*地址配置*/
void GetI2cAddr(void)
{
	uint8_t temp = 0;
	temp = (~GA1)&0x01;
	I2Cx_OWN_ADDRESS7 = (temp<<1) + ((~GA0)&0x01);

	switch(I2Cx_OWN_ADDRESS7) 
	{
		case 0x00:
		{
			I2Cx_OWN_ADDRESS7 = 0x22;
			break;
		}
		case 0x01:
		{
			I2Cx_OWN_ADDRESS7 = 0x24;
			break;
		}
		case 0x02:
		{
			I2Cx_OWN_ADDRESS7 = 0x26;
			break;
		}	
		case 0x03:
		{
			I2Cx_OWN_ADDRESS7 = 0x28;
			break;
		}	
		default: break;
	}
	printf("\r\n INH = %X\r\n",I2Cx_OWN_ADDRESS7);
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

/**
  *@brief 发送一个连接头
  * @param   
  *	@arg pBuffer:缓冲区指针
  *	@arg WriteAddr:写地址 
  * @retval  无
  */
uint32_t I2C_IPMB_Connector(u8 WriteAddr, u8 Writedata) 
{
   /*发送参数条件 */
	I2C_ITConfig(I2C1,I2C_IT_EVT, DISABLE);            //关中断
  I2C_GenerateSTART(EEPROM_I2Cx, ENABLE);
  I2CTimeout = I2CT_FLAG_TIMEOUT;  
  /*测试EV5并清除它 */
  while(!I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_MODE_SELECT))  
  {
    if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(0);
  }  
	
  I2CTimeout = I2CT_FLAG_TIMEOUT;
  /* 发送设备地址进行写入 */
  I2C_Send7bitAddress(EEPROM_I2Cx, WriteAddr, I2C_Direction_Transmitter);
  /* 测试EV6并清除它 */
  while(!I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
  {
    if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(1);
  } 
	
  /* NetFN */
  I2C_SendData(EEPROM_I2Cx, Writedata);
  I2CTimeout = I2CT_FLAG_TIMEOUT;  
  /* 测试EV8并清除它 */
  while(!I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
  {
    if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(2);
  } 
	
	/* Checksum1 */
  I2C_SendData(EEPROM_I2Cx,((0x100-(Writedata+0xF0) )& 0xFF ));
  I2CTimeout = I2CT_FLAG_TIMEOUT;  
  /* 测试EV8并清除它 */
  while(!I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
  {
    if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(3);
  } 
	
  /* Request Node I2C Addr */
  I2C_SendData(EEPROM_I2Cx,I2Cx_OWN_ADDRESS7);
  I2CTimeout = I2CT_FLAG_TIMEOUT;  
  /* 测试EV8并清除它 */
  while(!I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
  {
    if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(4);
  } 
	
  /* 发送停止条件*/
  I2C_GenerateSTOP(EEPROM_I2Cx, ENABLE);
	I2C_ITConfig(I2C1,I2C_IT_EVT, ENABLE);            //开中断
  return 1;
}
/*********************************************
 **函数名称：
 **描    述：
 **形    参：pBuffer--发送数据，start--指针起始位置,NumByteToWrite--发送的字节数，NetFn--交互功能码。
 **返 回 值：返回对应的故障代码
 **
 **********************************************/
uint32_t IPMB_Response(u8* pBuffer, u8 NumByteToWrite)
{
 
	
	I2C_ITConfig(I2C1,I2C_IT_EVT, DISABLE);                          //关中断
  I2CTimeout = I2CT_LONG_TIMEOUT;	
	
  /* 发送启动信号 */
  I2C_GenerateSTART(EEPROM_I2Cx, ENABLE);
  I2CTimeout = I2CT_FLAG_TIMEOUT;
	
  /* Test on EV5 and clear it */
  while(!I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_MODE_SELECT))  
  {
    if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(2);
  } 
  
  /* 发送接收设备地址--------0 */
  I2C_Send7bitAddress(EEPROM_I2Cx, Buffer_Rx_IIC1[2], I2C_Direction_Transmitter);
  I2CTimeout = I2CT_FLAG_TIMEOUT;
  /* Test on EV6 and clear it */
  while(!I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))  
  {
    if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(3);
  } 

	
  /* While there is data to be written */
  while(NumByteToWrite--)  
  {
    /* Send the current byte */
    I2C_SendData(EEPROM_I2Cx, *pBuffer); 
    /* Point to the next byte to be written */
		pBuffer++;
    I2CTimeout = I2CT_FLAG_TIMEOUT;
    /* Test on EV8 and clear it */
    while (!I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
    {
      if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(9);
    } 
  }

//	/* checksum2----------------n+1 */    
//  I2C_SendData(EEPROM_I2Cx, checksum2);  
//  I2CTimeout = I2CT_FLAG_TIMEOUT;
//  /* Test on EV8 and clear it */
//  while(! I2C_CheckEvent(EEPROM_I2Cx, I2C_EVENT_MASTER_BYTE_TRANSMITTED))
//  {
//    if((I2CTimeout--) == 0) return I2C_TIMEOUT_UserCallback(10);
//  }
	
  /* Send STOP condition */
  I2C_GenerateSTOP(EEPROM_I2Cx, ENABLE);            //结束
  I2C_ITConfig(I2C1,I2C_IT_EVT, ENABLE);            //开中断
	  /* Send STOP condition */
  I2C_GenerateSTOP(EEPROM_I2Cx, ENABLE);
}
/**
  * @brief  Basic management of the timeout situation.
  * @param  errorCode：错误代码，可以用来定位是哪个环节出错.
  * @retval 返回0，表示IIC读取失败.
  */
static  uint32_t I2C_TIMEOUT_UserCallback(uint8_t errorCode)
{
  /* Block communication and all processes */
 // EEPROM_ERROR("I2C 等待超时!errorCode = %d",errorCode);
  
  return 0;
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


	//I2C1->CR2&=~I2C_CR2_ITEVTEN;
	
	
	/* I2C1是从机(MSL = 0) */
	if((SR2Register &0x0001) != 0x0001)
	{
		/* 主机已发送地址，地址为被置位·(ADDR = 1: EV1(包括发送和接收)) */
		if((SR1Register & 0x0002) == 0x0002)
		{
			/* 清除标志位 */
			
			I2C1->DR=Response_Message[0];	
			SR1Register = 0;
			SR2Register = 0;
			Rx_Idx_IIC1=0;
			Tx_Idx_IIC1=0;
			
			//Usart_SendString(DEBUG_USARTx,"EV1");  //测试
		}
		/* 接收数据(RXNE = 1: EV2) */
		else if((SR1Register & 0x0040) == 0x0040)
		{
		
			Buffer_Rx_IIC1[Rx_Idx_IIC1++] = I2C1->DR;
			SR1Register = 0;
			SR2Register = 0;
			//Usart_SendString(DEBUG_USARTx,"EV2");  //测试
			
		}
		/* 检测到停止条件(STOPF =1: EV4) */
		else if(( SR1Register & 0x0010) == 0x0010)
		{
			I2C1->CR1 |= 0x0001;
			SR1Register = 0;
			SR2Register = 0;
			Flag_RcvOK_IIC1 =	1;
			Tx_Idx_IIC1=0;
			
			//Usart_SendString(DEBUG_USARTx,"EV4");  //测试
		}
		/* 发送数据(TxE = 1: EV3、EV3-1) */
		else if((SR1Register & 0x0080) == 0x0080)
		{
			I2C1->DR =	Response_Message[++Tx_Idx_IIC1];

			if(Tx_Idx_IIC1>70)
				Tx_Idx_IIC1=0;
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
			Tx_Idx_IIC1=0;
			//Usart_SendString(DEBUG_USARTx,"EV3-2");  //测试
		}
	}
	else 
	{
		//Usart_SendString(DEBUG_USARTx,"Warning");  //测试
		 I2C_GenerateSTOP(EEPROM_I2Cx, ENABLE);
	}
	
	//I2C1->CR2|=I2C_CR2_ITEVTEN;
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
		 I2C_ClearITPendingBit(EEPROM_I2Cx, I2C_IT_BERR);               //清除中断
      //Usart_SendString(DEBUG_USARTx,"Error-7--Bus error flag");   //测试
    }
  I2C1->CR1 |= 0x0001;
  SR1Register = 0;
  SR2Register = 0;
 // Usart_SendString(DEBUG_USARTx,"Error---");  //测试
	I2C_GenerateSTOP(EEPROM_I2Cx, ENABLE);
	
}
//发送各种错误进行错误中断不做对应的处理，最后只进行清除寄存器（SR1和SR2）操作



/*********************************************END OF FILE**********************/


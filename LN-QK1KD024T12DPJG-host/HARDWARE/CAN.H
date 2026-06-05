#ifndef __CAN_H
#define __CAN_H	
#include "sys.h"
void CAN_Config(void);
uint8_t Can_Send_Msg(uint32_t ID,uint8_t* msg,uint8_t len);
#endif 

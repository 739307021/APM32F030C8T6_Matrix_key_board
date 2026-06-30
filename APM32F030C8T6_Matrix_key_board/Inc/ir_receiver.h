 
#ifndef _INFRARED_RECEIVER_H_
#define _INFRARED_RECEIVER_H_

#include "main.h"

#define IR_RECEIVER_OK                0
#define IR_RECEIVER_ERROR             1

/*********************????************************/
extern uint32_t g_irReceiverData;
extern uint8_t IRReceiverProcess(void);


uint8_t IR_GetDataFlag(void);     	//  ?????	(??)
uint8_t IR_GetRepeatFlag(void);   	//	?????	(??)
uint8_t IR_GetAddress(void);		// 	???
uint8_t IR_GetUserCode(void);		//	???(????)
uint8_t IR_CommandSymbol(void);   	//	????????????????


#endif

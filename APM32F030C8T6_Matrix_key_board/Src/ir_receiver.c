
#include "ir_receiver.h"
#include "delay.h"
#include "matrix_board.h"


uint32_t g_irReceiverData = 0; 


uint8_t IR_RECEIVE[5];
int down16,up16;

uint8_t IR_State;		
uint8_t IR_DataFlag;    // 单发标志
uint8_t IR_RepeatFlag;  // 连发标志

extern void processKey(int key);

static uint16_t IR_GetHighLevelTime(void)
{
    uint16_t nGUA_Num = 0;

		while(HAL_GPIO_ReadPin(IR_MCU_GPIO_Port, IR_MCU_Pin) == GPIO_PIN_SET)
    {
        if(nGUA_Num >= 250) 
        {
            return nGUA_Num;
        }
        nGUA_Num++;	 	
        Delay_us(20);	
    }

    return nGUA_Num;
}


static uint16_t IR_GetLowLevelTime(void)
{
    uint16_t nGUA_Num = 0;

    while(HAL_GPIO_ReadPin(IR_MCU_GPIO_Port, IR_MCU_Pin) == GPIO_PIN_RESET)
    {
        if(nGUA_Num >= 500) 
        {
            return nGUA_Num;
        }

        nGUA_Num++;

        Delay_us(20);                 
    }

    return nGUA_Num;
}


uint16_t nGUA_Time_Num;
uint8_t nGUA_Data;
uint8_t nGUA_Byte_Num;
uint8_t nGUA_Bit_Num;
uint32_t ContinuousReceiver_Data;  // 保存上一次接收到的数据，连发时使用
//
uint8_t IRReceiverProcess(void)
{
	 nGUA_Time_Num = 0;
	 nGUA_Data = 0;
	 nGUA_Byte_Num = 0;
	 nGUA_Bit_Num = 0;

	//接收引导码9ms的低电平，过滤无用信号>10ms或<8ms
	nGUA_Time_Num = IR_GetLowLevelTime();
	if((nGUA_Time_Num > 500) || (nGUA_Time_Num < 400))
	{
     return IR_RECEIVER_ERROR;
  }
	
	// 接收引导码的4.5ms高电平，过滤无用信号, 大于5ms或者小于4ms
  nGUA_Time_Num = IR_GetHighLevelTime();
  if((nGUA_Time_Num > 250) || (nGUA_Time_Num < 150))                   //200<=  >=250
  {
     return IR_RECEIVER_ERROR;
  }   
	
	// 接收4字节数据，分别是用户反码，用户码，地址反码，地址码
  for(nGUA_Byte_Num = 0; nGUA_Byte_Num < 4; nGUA_Byte_Num++)
  {
			// 接收位数据，每字节8位
      for(nGUA_Bit_Num = 0; nGUA_Bit_Num < 8; nGUA_Bit_Num++)
      {
				// 接收每位的前0.56ms低电平，过滤无用信号，大于1.2ms或者小于0.4ms
				nGUA_Time_Num = IR_GetLowLevelTime();
				if((nGUA_Time_Num > 60) || (nGUA_Time_Num < 20))
				{
					return IR_RECEIVER_ERROR;
				}
				
				// 接收每bit的后高电平时长，高电平数据，1.68ms(1.2ms~2.0ms），低电平数据，0.56ms
				nGUA_Time_Num = IR_GetHighLevelTime();
				if((nGUA_Time_Num >=60) && (nGUA_Time_Num < 100))   //25  50
				{
						nGUA_Data = 1;
				}
				else if((nGUA_Time_Num >=10) && (nGUA_Time_Num < 50))   //50 90
				{
						nGUA_Data = 0;
				}
				else
				{
					if(nGUA_Time_Num == 250) 
					{
						IR_RepeatFlag = 1;   	// 连发标志置1
						IR_DataFlag = 0;			// 单次标志置0
						g_irReceiverData = ContinuousReceiver_Data;
						return IR_RECEIVER_OK;    
					}
					else
					{
						return IR_RECEIVER_ERROR;
					}
				}
				// save bit
				g_irReceiverData <<= 1;   
				g_irReceiverData |= nGUA_Data;                        
			}
  }
	
	IR_DataFlag = 1;     // 单次收发标志置1
	IR_RepeatFlag = 0;   // 连发标志置0
	ContinuousReceiver_Data = g_irReceiverData;
  return IR_RECEIVER_OK;    
}


uint8_t IR_GetDataFlag(void)
{
	if(IR_DataFlag)
	{
		IR_DataFlag=0;
		return 1;
	}
	return 0;
}

uint8_t IR_GetRepeatFlag(void)
{
	if(IR_RepeatFlag)
	{
		IR_RepeatFlag=0;
		return 1;
	}
	return 0;
}

uint8_t IR_GetAddress(void)
{
	return IR_RECEIVE[0];
}

uint8_t IR_GetUserCode(void)
{
	return IR_RECEIVE[2];
}

uint8_t UserCode2Key(uint8_t userCode)
{
	switch(userCode)
	{
		case 0x62: return KEY_0;
		case 0x22: return KEY_1;
		case 0x02: return KEY_2;
		case 0xc2: return KEY_3;
		case 0xe0: return KEY_4;
		case 0xa8: return KEY_5;
		case 0x90: return KEY_6;
		case 0x68: return KEY_7;
		case 0x98: return KEY_8;
		case 0xb0: return KEY_9;
		
		case 0x30: return KEY_P2P;
		case 0x18: return KEY_AV;
		case 0x7a: return KEY_AUDIO;
		case 0x10: return KEY_SAVE;
		case 0x38: return KEY_RECALL;
		case 0x5a: return KEY_ALL;
		default: return KEY_CANCEL;
	}
}

void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
	if(GPIO_Pin==IR_MCU_Pin)
	{
		if(IRReceiverProcess() == IR_RECEIVER_OK) //?????????
		{
			down16=g_irReceiverData;
			up16=g_irReceiverData>>16;
			
			IR_RECEIVE[3]=down16;				// 用户反码
			IR_RECEIVE[2]=(down16>>8);	// 用户码，区分按键的码
			IR_RECEIVE[1]=up16;					// 地址反码
			IR_RECEIVE[0]=(up16>>8);		// 地址码
			
			processKey(UserCode2Key(IR_RECEIVE[2]));
		}	
	}
}



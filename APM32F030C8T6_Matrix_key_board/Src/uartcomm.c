
#include "main.h"
#include <string.h>
#include <ctype.h>
#include "stdio.h"
#include "matrix_gui.h"

#define VERSION  "Ver.2024.04.30.a"

typedef enum
{
	CMD_SET = 0,
	CMD_GET,
	CMD_NONE,
	
}COM_CMD_TYPE;

#define BEGIN_CMD_PROC(cmd, func) if(strcmp(params[0], cmd) == 0) func(idx, &params[1], cnt);
#define CMD_PROC(cmd, func) else if(strcmp(params[0], cmd) == 0) func(idx, &params[1], cnt);

extern unsigned char g_6507DebugOn;
extern unsigned char edidData[9][256];

void uartCommProc(uint8_t idx);

COM_CMD_TYPE cmdType = CMD_NONE;
char responseBuf[128] __attribute__((aligned(4)));

uint8_t uart1RxBuffer[UART1_BUF_SIZE];
uint8_t uart2RxBuffer[UART2_BUF_SIZE];
volatile int uartRxCount[2] = {0, 0};
volatile uint8_t uart2Proced;


static uint8_t* puartRxBuf[2] = {uart1RxBuffer, uart2RxBuffer};
static int      uartRxBufSize[2] = {UART1_BUF_SIZE, UART2_BUF_SIZE};
static UART_HandleTypeDef* phuart[2] = {&huart1, &huart2};


// 串口中断程序
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart == &huart1)
	{
		uartRxCount[0]++;
	
		HAL_StatusTypeDef status;
		do
		{
			status = HAL_UART_Receive_IT(&huart1, &uart1RxBuffer[uartRxCount[0]],1);
		}
		while(HAL_OK != status);
	}
	else if(huart == &huart2)
	{
		uartRxCount[1]++;
		
		if(uart2RxBuffer[uartRxCount[1]-1] == '>')
		{
			uart2RxBuffer[uartRxCount[1]] = 0;
			//HAL_UART_Transmit(&huart2, (uint8_t*)uart2RxBuffer, strlen((char*)uart2RxBuffer), 1000);
			uartCommProc(1);
			uartRxCount[1] = 0;
			uart2Proced = 1;
		}
	
		HAL_StatusTypeDef status;
		do
		{
			status = HAL_UART_Receive_IT(&huart2, &uart2RxBuffer[uartRxCount[1]],1);
		}
		while(HAL_OK != status);
	}	
}

static uint8_t str2hex(char* str)
{
	uint8_t result = 0;
	if(str[0] >= '0' && str[0] <= '9') result = (str[0] - '0') << 4;
	else if(str[0] >= 'A' && str[0] <= 'F') result = (str[0] - 'A' + 10) << 4;
	else result = (str[0] - 'a' + 10) << 4;
	
	if(str[1] >= '0' && str[1] <= '9') result += (str[1] - '0');
	else if(str[1] >= 'A' && str[1] <= 'F') result += (str[1] - 'A' + 10);
	else result += (str[1] - 'a' + 10);
	
	return result;
}

// cmdLine是去掉SET和GET命令字之后的字符串
unsigned char procCmd(uint8_t idx, char* cmdLine)
{
	char *token;
	
  token = strtok(cmdLine, " ");
	
	if(strcmp(token, "IN") == 0)
	{
		int idx = 0;
		while(token != NULL)
		{
			token = strtok(NULL, " ");
			if(token != NULL)
			{
				if(*token == '1')
				{
					if((g_inputFlag & (1<<idx)) == 0 || g_isInitEnd == 0)
					{
						g_inputFlag |= (1<<idx);
						GUI_DrawOneInput(idx);
					}
				}
				else
				{
					if((g_inputFlag & (1<<idx)) != 0 || g_isInitEnd == 0)
					{
						g_inputFlag &= ~(1<<idx);
						GUI_DrawOneInput(idx);
					}
				}
				
				idx++;
			}
		}
	}
	else if(strcmp(token, "IP") == 0)
	{
		token = strtok(NULL, " ");
		if(token != 0)
		{
			strcpy((char*)g_hostIp, token);
		}
	}
	else if(strcmp(token, "TYPE") == 0)
	{
		token = strtok(NULL, " ");
		if(token != 0)
		{
			strcpy((char*)g_deviceVer, token);
		}
	}
	else if(strcmp(token, "MODAL") == 0)
	{
		int idx = 0;
		g_modalFlag[0] = 0;
		g_modalFlag[1] = 0;
		while(token != NULL)
		{
			token = strtok(NULL, " ");
			if(token != NULL)
			{
				if(*token == '1')
				{
					int byte = idx>>3;
					int bit = idx&7;
					g_modalFlag[byte] |= (1<<idx);
				}
				
				idx++;
			}
		}
	}
	else if(strcmp(token, "LANG") == 0)
	{
		token = strtok(NULL, " ");
		if(token != 0)
		{
			g_language = *token - '0';
		}
	}
	else if(strcmp(token, "OUT") == 0)
	{
		int idx = 0;
		while(token != NULL)
		{
			token = strtok(NULL, " ");
			if(token != NULL)
			{
				int port;
				sscanf(token, "%d", &port);
				g_outputSource[idx] = port;
				
				idx++;
			}
		}
	}
	else if(strcmp(token, "INITEND") == 0)
	{
		strcpy(responseBuf, "<INITEND OK>");
		HAL_UART_Transmit(&huart2, (uint8_t*)responseBuf, strlen(responseBuf), 1000);
	}
	else if(strcmp(token, "TYPE") == 0)
	{
		int input, output;
		token += (strlen(token) + 1); // 指向后面两个参数
		sscanf(token, "%d %d", &input, &output);
		g_inputCnt = input;
		g_outputCnt = output;
	}
	else if(strcmp(token, "AUDIO") == 0)
	{
		token = strtok(NULL, " ");
		g_curAudioPort = *token - '0';
	}

	return 1;
}

void uartCommProc(uint8_t idx)
{
	char* end = strstr((char*)puartRxBuf[idx], ">");
	if(end != NULL)
	{
		*end = 0;  // 丢掉>
		char* pbuf = (char*)puartRxBuf[idx];
		
		char* str = strstr(pbuf, "<");
		
		if(str != 0)
		{
			str++;
			
			// 提取到完整的命令行
			//sprintf(responseBuf, "\r\n[COM] %s\r\n", str);
			//HAL_UART_Transmit(phuart[idx], (uint8_t*)responseBuf, strlen(responseBuf), 1000);
			
			procCmd(idx, str); //
		}
	}
}



#include "matrix_board.h"
#include "main.h"
#include "delay.h"
#include "string.h"
#include "matrix_gui.h"
#include "menu_window.h"

extern uint8_t g_menuIdx;

#define ERROR_BEEP  beep(30, 1)
#define OK_BEEP			beep(30, 1)
#define DONE_BEEP   beep(30, 1)

typedef enum
{
	STATE_IDLE = 0,
	STATE_SEL_INPUT_PORT,
	STATE_SEL_SAVE,
	STATE_SEL_RECALL,
	STATE_AV,
	STATE_MENU,
	
}PROC_STATE;

int g_curState = STATE_IDLE;
int g_inputPort = 0;
int g_outputPort = 0;
uint8_t g_uartTxBuf[16];

static void endProcess(int input)
{
	g_inputPort = 0;
	g_outputPort = 0;
	g_curState = STATE_IDLE;
	
	#if 0
	if(input != -1)
	{
		GUI_DrawFuncPane(input, FP_NONE, 0);
	}
	#endif
	
	DONE_BEEP;
}

static void procIdleState(int key)
{
	int error = 0;
	if(key >= KEY_0 && key < KEY_9)
	{
		g_inputPort = key;
		g_curState = STATE_SEL_INPUT_PORT;
		GUI_DrawSwitchPage(key, FP_NONE);
	}
	else if(key == KEY_CONFIRM)
	{
		g_menuIdx = 0;  // 从欢迎页进入菜单时重置到第一行
		GUI_DrawMenuWindow();
		g_curState = STATE_MENU;
	}
	else if(key == KEY_PRESET)
	{
		// todo: PRESET 新功能
		OK_BEEP;
	}
	else if(key == KEY_P2P)
	{
		// 端口一一对应切换
		strcpy((char*)g_uartTxBuf, "<P2P>");
		HAL_UART_Transmit(&huart2, g_uartTxBuf, strlen((char*)g_uartTxBuf), 100);
		GUI_DrawSwitchPage(0, FP_P2P);
		
		for(int i = 0; i < 24; i++)
		{
			g_outputSource[i] = i&7;
		}
		
		GUI_DrawOutputPane(1);
	}
	else if(key == KEY_SAVE)
	{
		g_curState = STATE_SEL_SAVE;
		GUI_DrawModalPage(FP_SAVE);
	}
	else if(key == KEY_RECALL)
	{
		// RECALL 仅由红外遥控触发, 矩阵按键不再映射此功能
		g_curState = STATE_SEL_RECALL;
		GUI_DrawModalPage(FP_RECALL);
	}
	else
	{
		error = 1;
	}
	
	//if(error == 0) OK_BEEP;
}

static void procInputState(int key)
{
	int error = 0;
	
	if(key >= KEY_0 && key < KEY_9)
	{
		g_inputPort = key;
		GUI_DrawInputArea(key);
		GUI_DrawOutputPane(g_inputPort);
	}
	else if(key == KEY_AUDIO)
	{
		// todo: switch g_inputPort audio to system audio out
		GUI_DrawFuncArea(FP_AUDIO);
		sprintf((char*)g_uartTxBuf, "<%dA>", g_inputPort);
		HAL_UART_Transmit(&huart2, g_uartTxBuf, strlen((char*)g_uartTxBuf), 100);
		
		g_curAudioPort = g_inputPort;
		GUI_DrawAudioPort();
		
		endProcess(g_inputPort);
	}
	else if(key == KEY_AV)
	{
		g_curState = STATE_AV;
		GUI_DrawFuncArea(FP_AV);
	}
	else if(key == KEY_ALL)
	{
		// todo: switch g_inputPort to all output port
		GUI_DrawFuncArea(FP_ALL);
		sprintf((char*)g_uartTxBuf, "<%dALL>", g_inputPort);
		HAL_UART_Transmit(&huart2, g_uartTxBuf, strlen((char*)g_uartTxBuf), 100);
		
		for(int i = 0; i < 24; i++)
		{
			g_outputSource[i] = g_inputPort;
		}
		
		GUI_DrawOutputPane(g_inputPort);
		
		endProcess(g_inputPort);
	}
	else
	{
		error = 1;
	}
	
	//if(error == 0) OK_BEEP;
}

static void procAVstate(int key)
{
	int error = 0;
	if(key <= KEY_9)
	{
		if(g_outputPort == 0)
		{
			g_outputPort = key;
		}
		else
		{
			g_outputPort = g_outputPort*10 + key;
		}
		
		GUI_DrawOutputArea(g_outputPort);
	}
	
	if(key == KEY_CONFIRM || g_outputPort > 2)
	{
		// todo: save cur port state to g_outputPort modal
		sprintf((char*)g_uartTxBuf, "<%dV%d>", g_inputPort, g_outputPort);
		HAL_UART_Transmit(&huart2, g_uartTxBuf, strlen((char*)g_uartTxBuf), 100);
		
		g_outputSource[g_outputPort-1] = g_inputPort;
		
		GUI_DrawOneOutput(g_inputPort, g_outputPort);
		
		endProcess(g_inputPort);
	}
	else
	{
		error = 1;
	}
	
	//if(error == 0) OK_BEEP;
}

static void procSaveState(int key)
{
	int error = 1;
	if(key <= KEY_9)
	{
		if(g_outputPort == 0)
		{
			g_outputPort = key;
		}
		else
		{
			g_outputPort = g_outputPort*10+key;
		}
		
		GUI_DrawOutputArea(g_outputPort);
		
		error = 0;
	}
	
	if(key == KEY_CONFIRM || g_outputPort > 1)
	{
		// todo: save cur port state to g_outputPort modal
		sprintf((char*)g_uartTxBuf, "<SAVE%d>", g_outputPort);
		HAL_UART_Transmit(&huart2, g_uartTxBuf, strlen((char*)g_uartTxBuf), 100);
		
		int byte = (g_outputPort-1)>>3;
		int bit = (g_outputPort-1)&7;
		
		g_modalFlag[byte] |= (1<<bit);
		
		GUI_DrawOneModal(g_outputPort);
		
		endProcess(0);
		
		error = 0;
	}
	
	//if(error == 0) OK_BEEP;
}

static void procRecallstate(int key)
{
	int error = 1;
	if(key <= KEY_9)
	{
		if(g_outputPort == 0)
		{
			g_outputPort = key;
		}
		else
		{
			g_outputPort = g_outputPort*10+key;
		}
		
		GUI_DrawOutputArea(g_outputPort);
		error = 0;
	}
	
	if(key == KEY_CONFIRM || g_outputPort > 1)
	{
		// todo: recall g_outputPort modal
		sprintf((char*)g_uartTxBuf, "<CALL%d>", g_outputPort);
		HAL_UART_Transmit(&huart2, g_uartTxBuf, strlen((char*)g_uartTxBuf), 100);
		
		endProcess(0);
		error = 0;
	}
	
	//if(error == 0) OK_BEEP;
}

void processKey(int key)
{
	if(key == KEY_CANCEL)
	{
		if(g_curState == STATE_MENU)
		{
			if(ProcMenuWindowKey(key) == 0xFF)
			{
				GUI_DrawWelcomWindow();
				endProcess(-1);
			}
		}
		else
		{
			GUI_DrawWelcomPage();
			endProcess(-1);
		}
	}
	else if(g_curState == STATE_IDLE)
	{
		procIdleState(key);
	}
	else if(g_curState == STATE_SEL_INPUT_PORT)
	{
		procInputState(key);
	}
	else if(g_curState == STATE_SEL_SAVE)
	{
		procSaveState(key);
	}
	else if(g_curState == STATE_SEL_RECALL)
	{
		procRecallstate(key);
	}
	else if(g_curState == STATE_AV)
	{
		procAVstate(key);
	}
	else if(g_curState == STATE_MENU)
	{
		ProcMenuWindowKey(key);
	}
}
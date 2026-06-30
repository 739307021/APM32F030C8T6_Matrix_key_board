
#include "matrix_gui.h"
#include "string.h"
#include "matrix_board.h"
#include "delay.h"
#include "strings.h"

#define BUTTON_CNT  4
#define BUTTON_W   	130
#define BUTTON_H		30
#define BUTTON_SEP_W	(X_MAX_PIXEL - BUTTON_W)/2
#define BUTTON_SEP_H	(Y_MAX_PIXEL - BUTTON_H*BUTTON_CNT)/(BUTTON_CNT+1)

uint8_t g_menuIdx;  // menu菜单中选中的按钮idx
extern void GUI_DrawSetIpWindow();
extern uint8_t ProcSetIpWindowKey(int key);

extern void GUI_DrawLangWindow();
extern uint8_t ProcLangWindowKey(int key);

extern void GUI_DrawAutoLockWindow();
extern uint8_t ProcAutoLockWindowKey(int key);

void GUI_DrawMenuBtn(uint8_t idx, uint8_t selected, uint8_t pushed)
{
	int y = BUTTON_SEP_H*(idx+1) + BUTTON_H*idx;
	
	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_SET_IP+idx]);
	int numW = strlen((char*)s_txtBuf)*8;
	int xoff = BUTTON_SEP_W+(BUTTON_W - numW)/2;
	int yoff = y+(BUTTON_H-16)/2;
	
	if(selected == 1)
	{
		Gui_DrawFrame(BUTTON_SEP_W, y, BUTTON_SEP_W+BUTTON_W, y+BUTTON_H, YELLOW, 0xFF);
		Gui_DrawFont_GBK16(xoff, yoff, BLACK, BLACK, s_txtBuf);
	}
	else if(selected == 0)
	{
		Gui_DrawFrame(BUTTON_SEP_W, y, BUTTON_SEP_W+BUTTON_W, y+BUTTON_H, BLUE, 0xFF);
		Gui_DrawFont_GBK16(xoff, yoff, WHITE, WHITE, s_txtBuf);
	}
	
	if(pushed)
	{
		DisplayButtonDown(BUTTON_SEP_W, y, BUTTON_SEP_W+BUTTON_W, y+BUTTON_H);
	}
	else
	{
		DisplayButtonUp(BUTTON_SEP_W, y, BUTTON_SEP_W+BUTTON_W, y+BUTTON_H);
	}
}


void GUI_DrawMenuWindow()
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL+1, BLUE, 0xFF);
	GUI_DrawMenuBtn(0, 1, 0);
	GUI_DrawMenuBtn(1, 0, 0);
	GUI_DrawMenuBtn(2, 0, 0);
	GUI_DrawMenuBtn(3, 0, 0);
	s_curPageType = PT_MENU;
	g_menuIdx = 0;
}

static void onNextKey()
{
	uint8_t lastIdx = g_menuIdx;
	g_menuIdx++;
	if(g_menuIdx >= BUTTON_CNT) g_menuIdx=0;
	
	GUI_DrawMenuBtn(lastIdx, 0, 0);
	GUI_DrawMenuBtn(g_menuIdx, 1, 0);
}

static void onPrevKey()
{
	uint8_t lastIdx = g_menuIdx;
	if(g_menuIdx == 0) g_menuIdx = BUTTON_CNT - 1;
	else g_menuIdx--;
	
	GUI_DrawMenuBtn(lastIdx, 0, 0);
	GUI_DrawMenuBtn(g_menuIdx, 1, 0);
}

static void onOkKey()
{
	GUI_DrawMenuBtn(g_menuIdx, 2, 1);
	Delay_ms(100);
	GUI_DrawMenuBtn(g_menuIdx, 2, 0);
	
	if(g_menuIdx == 0)
	{
		GUI_DrawSetIpWindow();
		s_curPageType = PT_SET_IP;
	}
	else if(g_menuIdx == 1)
	{
		strcpy((char*)s_txtBuf, "<RESTORE>");
		HAL_UART_Transmit(&huart2, s_txtBuf, strlen((char*)s_txtBuf), 100);
	}
	else if(g_menuIdx == 2)
	{
		GUI_DrawLangWindow();
		s_curPageType = PT_SET_LANG;
	}
	else if(g_menuIdx == 3)
	{
		GUI_DrawAutoLockWindow();
		s_curPageType = PT_SET_AUTO_LOCK;
	}
}

uint8_t ProcMenuWindowKey(int key)
{
	if(s_curPageType == PT_SET_IP)
	{
		uint8_t ret = ProcSetIpWindowKey(key);
		if(ret == 0) // cancel
		{
			GUI_DrawMenuWindow();
			return 0;  // 回到菜单主页, 不再继续处理 KEY_CANCEL
		}
		else if(ret == 1) // ok
		{
			sprintf((char*)s_txtBuf, "<SETIP %s>", g_hostIp);
			HAL_UART_Transmit(&huart2, s_txtBuf, strlen((char*)s_txtBuf), 100);
			
			GUI_DrawMenuWindow();
			return 0;
		}
	}
	else if(s_curPageType == PT_SET_LANG)
	{
		uint8_t ret = ProcLangWindowKey(key);
		if(ret == 0xFF) // cancel
		{
			GUI_DrawMenuWindow();
			return 0;  // 回到菜单主页, 不再继续处理 KEY_CANCEL
		}
		else if(ret == 0xEE) // ignore
		{
			return 0;
		}
		else // language id
		{
			sprintf((char*)s_txtBuf, "<SETLANG %d>", ret);
			HAL_UART_Transmit(&huart2, s_txtBuf, strlen((char*)s_txtBuf), 100);
			
			g_language = ret;
			GUI_DrawMenuWindow();
			return 0;
		}
	}
	else if(s_curPageType == PT_SET_AUTO_LOCK)
	{
		uint8_t ret = ProcAutoLockWindowKey(key);
		if(ret == 0xFF) // cancel
		{
			GUI_DrawMenuWindow();
			return 0;
		}
		else if(ret == 0xEE) // ignore
		{
			return 0;
		}
		else // lock time index saved
		{
			GUI_DrawMenuWindow();
			return 0;
		}
	}
	else if(key == KEY_NEXT)
	{
		onNextKey();
	}
	else if(key == KEY_PREV)
	{
		onPrevKey();
	}
	else if(key == KEY_CONFIRM)
	{
		onOkKey();
	}
	else if(key == KEY_CANCEL)
	{
		return 0xFF;
	}
	
	return 0;
}


#include "matrix_gui.h"
#include "string.h"
#include "matrix_board.h"
#include "delay.h"

int8_t ipBuf[16];
uint8_t s_btnIdx;

#define TEXT_X   6
#define IPBOX_Y  20
void GUI_DrawIpBox(uint8_t selected)
{
	if(selected)
	{
		Gui_DrawFrame(4, IPBOX_Y, X_MAX_PIXEL-4, IPBOX_Y+30, YELLOW, 0xFF);
	}
	else
	{
		Gui_DrawFrame(4, IPBOX_Y, X_MAX_PIXEL-4, IPBOX_Y+30, BLUE, 0xFF);
	}
	
	Gui_DrawFont_GBK16(TEXT_X, IPBOX_Y+7, BLACK, BLACK, (uint8_t*)ipBuf);
	DisplayButtonDown(4, IPBOX_Y, X_MAX_PIXEL-4, IPBOX_Y+30);
}

#define BUTTON_W   70
#define BUTTON_H   30
static const char* btnText[] = {"Cancel", "Ok"};
void GUI_DrawButton(uint8_t idx, uint8_t selected, uint8_t pushed)
{
	uint8_t x = 10+BUTTON_W*idx;
	
	if(selected)
	{
		Gui_DrawFrame(x, 45, x+BUTTON_W, 45+BUTTON_H, YELLOW, 0xFF);
	}
	else
	{
		Gui_DrawFrame(x, 45, x+BUTTON_W, 45+BUTTON_H, BLUE, 0xFF);
	}
	
	Gui_DrawFont_GBK16(6, 17, BLACK, BLACK, (uint8_t*)btnText[idx]);
	DisplayButtonDown(x, 45, x+BUTTON_W, 45+BUTTON_H);
}
	
void GUI_DrawSetIpWindow()
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL, BLUE, 0xFF);
	
	GUI_DrawIpBox(1);
	//GUI_DrawButton(0, 0, 0);
	//GUI_DrawButton(1, 0, 0);

	strcpy((char*)s_txtBuf, "Next: .   Menu: <-");
	Gui_DrawFont_GBK16(6, Y_MAX_PIXEL - 20, WHITE, WHITE, s_txtBuf);
	
	s_btnIdx = 2; // ip
}

void GUI_DeleteChar()
{
	uint8_t cnt = strlen((char*)ipBuf);
	if(cnt > 0)
	{
		cnt--;
		ipBuf[cnt] = 0;
		strcpy((char*)s_txtBuf, " ");
		Gui_DrawFont_GBK16(TEXT_X+cnt*8, IPBOX_Y+7, BLACK, YELLOW, s_txtBuf);
	}
}

void GUI_AppendChar(uint8_t asc)
{
	uint8_t cnt = strlen((char*)ipBuf);
	ipBuf[cnt]=asc;
	ipBuf[cnt+1]=0;

	Gui_DrawFont_GBK16(TEXT_X+cnt*8, IPBOX_Y+7, BLACK, BLACK, (uint8_t*)ipBuf + cnt);
}

static void onNextKey()
{
	GUI_AppendChar('.');
}

static uint8_t onOkKey()
{
	strcpy((char*)g_hostIp, (char*)ipBuf);
	return 1;
}

uint8_t ProcSetIpWindowKey(int key)
{
	if(key == KEY_NEXT)
	{
		onNextKey();
	}
	else if(key == KEY_PREV)
	{
		GUI_DeleteChar();
	}
	else if(key >= KEY_0 && key <= KEY_9)
	{
		GUI_AppendChar(key+'0');
	}
	else if(key == KEY_MENU)
	{
		GUI_DeleteChar();
	}
	else if(key == KEY_CONFIRM)
	{
		return onOkKey();
	}
	else if(key == KEY_CANCEL)
	{
		return 0;
	}
	
	return 2;
}
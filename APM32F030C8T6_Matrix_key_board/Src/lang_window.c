
#include "matrix_gui.h"
#include "matrix_board.h"
#include "string.h"
#include "strings.h"
#include "delay.h"

#define BUTTON_CNT   2
#define BUTTON_W     130
#define BUTTON_H     30
#define BUTTON_SX    (X_MAX_PIXEL - BUTTON_W)/2
#define BUTTON_SY    (Y_MAX_PIXEL - BUTTON_H*BUTTON_CNT - 20)/(BUTTON_CNT+1)

#define CHECK_W    20
#define CHECK_SX   (BUTTON_SX+5)
#define CHECK_SY	 (BUTTON_SY+5)

static uint8_t s_selectedId;
static uint8_t s_checkedId;
static const char* s_langBtnText[] = {"English", "ÖÐÎÄ"};

void checkCheckBox(uint8_t idx, uint8_t checked)
{
	int y = BUTTON_SY*(idx+1) + BUTTON_H*idx;
	if(checked)
	{
		Gui_DrawFont_GBK16(CHECK_SX+2, y+5+2, BLACK, GRAY1, (uint8_t*)"V");
	}
	else
	{
		Gui_DrawFont_GBK16(CHECK_SX+2, y+5+2, GRAY1, GRAY1, (uint8_t*)"V");
	}
}

void drawLangCheckBox(uint8_t idx, uint8_t selected, uint8_t checked)
{
	int y = BUTTON_SY*(idx+1) + BUTTON_H*idx;
	
	if(selected)
	{
		Gui_DrawFrame(BUTTON_SX, y, BUTTON_SX+BUTTON_W, y+BUTTON_H, YELLOW, 0xFF);
	}
	else
	{
		Gui_DrawFrame(BUTTON_SX, y, BUTTON_SX+BUTTON_W, y+BUTTON_H, BLUE, 0xFF);
	}
	
	// draw checkbox
	Gui_DrawFrame(CHECK_SX, y+5, CHECK_SX+CHECK_W, y+5+CHECK_W, GRAY1, 0xFF);
	checkCheckBox(idx, checked);
	
	// draw text
	strcpy((char*)s_txtBuf, s_langBtnText[idx]);
	Gui_DrawFont_GBK16(CHECK_SX+CHECK_W+10, y+5+2, WHITE, GRAY1, s_txtBuf);
}

void GUI_DrawLangWindow()
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL, BLUE, 0xFF);
	
	for(int i = 0; i < BUTTON_CNT; i++)
	{
		drawLangCheckBox(i, i==0, i==g_language);
	}
	
	/* bottom hint */
	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_CHECK]);
	strcat((char*)s_txtBuf, ": ");
	strcat((char*)s_txtBuf, g_strings[g_language][STRING_CHECK]);
	Gui_DrawFont_GBK16(4, Y_MAX_PIXEL - 14, WHITE, WHITE, s_txtBuf);
	
	s_selectedId = 0;
	s_checkedId = g_language;
}

static void onNextKey()
{
	uint8_t lastId = s_selectedId;
	s_selectedId++;
	if(s_selectedId >= BUTTON_CNT) s_selectedId = 0;
	
	drawLangCheckBox(lastId, 0, s_checkedId == lastId);
	drawLangCheckBox(s_selectedId, 1, s_checkedId == s_selectedId);
}

static void onPrevKey()
{
	uint8_t lastId = s_selectedId;
	if(s_selectedId == 0) s_selectedId = BUTTON_CNT - 1;
	else s_selectedId--;
	
	drawLangCheckBox(lastId, 0, s_checkedId == lastId);
	drawLangCheckBox(s_selectedId, 1, s_checkedId == s_selectedId);
}

static void onOkKey()
{
	if(s_checkedId == s_selectedId) return;
	
	checkCheckBox(s_checkedId, 0);
	checkCheckBox(s_selectedId, 1);
	s_checkedId = s_selectedId;
}

uint8_t ProcLangWindowKey(int key)
{
	if(key == KEY_NEXT)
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
		return 0xEE;  // stay in window
	}
	else if(key == KEY_CANCEL)
	{
		if(s_checkedId != s_selectedId)
		{
			checkCheckBox(s_checkedId, 0);
			checkCheckBox(s_selectedId, 1);
		}
		return s_checkedId;
	}
	
	return 0xEE;
}

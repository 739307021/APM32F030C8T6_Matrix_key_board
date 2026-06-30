
#include "matrix_gui.h"
#include "string.h"
#include "matrix_board.h"
#include "delay.h"
#include "strings.h"

/* 自动锁定时间选项 (秒), -1 表示永不 */
#define LOCK_OPTION_CNT  7
const int16_t s_lockTimes[LOCK_OPTION_CNT] = {30, 60, 120, 180, 240, 300, -1};
static const char* s_lockTextEn[LOCK_OPTION_CNT] = {"30s", "1min", "2min", "3min", "4min", "5min", "Never"};
static const char* s_lockTextCn[LOCK_OPTION_CNT] = {"30s", "1min", "2min", "3min", "4min", "5min", "Never"};

#define BUTTON_W   140
#define BUTTON_H   16
#define BUTTON_SX  ((X_MAX_PIXEL-BUTTON_W)/2)
#define BUTTON_SY  4
#define BUTTON_GAP 2

#define CHECK_W    12
#define CHECK_SX   (BUTTON_SX+4)
#define TEXT_SX    (CHECK_SX+CHECK_W+6)

static uint8_t s_selectedId;
static uint8_t s_checkedId;

/* 当前选中的锁定时间索引, 全局可访问 */
uint8_t g_autoLockIdx = 6;  /* 默认: 永不 */

/* 自动锁定剩余时间(秒), 由 main 循环递减, <=0 表示不锁定 */
volatile int32_t g_autoLockCountdown = -1;

static void checkCheckBox(uint8_t idx, uint8_t checked)
{
	uint8_t y = BUTTON_SY+(BUTTON_H+BUTTON_GAP)*idx;
	if(checked)
		strcpy((char*)s_txtBuf, "X");
	else
		strcpy((char*)s_txtBuf, " ");
	
	Gui_DrawFont_GBK16(CHECK_SX+1, y+1, BLACK, GRAY1, s_txtBuf);
}

static void drawLockCheckBox(uint8_t idx, uint8_t selected, uint8_t checked)
{
	uint8_t y = BUTTON_SY+(BUTTON_H+BUTTON_GAP)*idx;
	
	if(selected)
		Gui_DrawFrame(BUTTON_SX, y, BUTTON_SX+BUTTON_W, y+BUTTON_H, YELLOW, 2);
	else
		Gui_DrawFrame(BUTTON_SX, y, BUTTON_SX+BUTTON_W, y+BUTTON_H, BLUE, 2);
	
	/* 文本 */
	const char** texts = (g_language == 0) ? s_lockTextEn : s_lockTextCn;
	Gui_DrawFont_GBK16(TEXT_SX, y+1, BLACK, BLACK, (uint8_t*)texts[idx]);
	
	/* 复选框 */
	Gui_DrawFrame(CHECK_SX, y+1, CHECK_SX+CHECK_W, y+1+CHECK_W, GRAY1, 0xFF);
	DisplayButtonDown(CHECK_SX, y+1, CHECK_SX+CHECK_W, y+1+CHECK_W);
	checkCheckBox(idx, checked);
}

void GUI_DrawAutoLockWindow()
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL+1, BLUE, 0xFF);
	
	for(int i = 0; i < LOCK_OPTION_CNT; i++)
	{
		drawLockCheckBox(i, i==0, i==g_autoLockIdx);
	}
	
	s_selectedId = 0;
	s_checkedId = g_autoLockIdx;
}

static void onNextKey()
{
	uint8_t lastId = s_selectedId;
	s_selectedId++;
	if(s_selectedId >= LOCK_OPTION_CNT) s_selectedId = 0;
	
	drawLockCheckBox(lastId, 0, s_checkedId == lastId);
	drawLockCheckBox(s_selectedId, 1, s_checkedId == s_selectedId);
}

static void onPrevKey()
{
	uint8_t lastId = s_selectedId;
	if(s_selectedId == 0) s_selectedId = LOCK_OPTION_CNT - 1;
	else s_selectedId--;
	
	drawLockCheckBox(lastId, 0, s_checkedId == lastId);
	drawLockCheckBox(s_selectedId, 1, s_checkedId == s_selectedId);
}

uint8_t ProcAutoLockWindowKey(int key)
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
		/* KEY_CONFIRM(R4C1): 选中当前项并保存返回 */
		if(s_checkedId != s_selectedId)
		{
			checkCheckBox(s_checkedId, 0);
			checkCheckBox(s_selectedId, 1);
			s_checkedId = s_selectedId;
		}
		g_autoLockIdx = s_checkedId;
		/* 更新倒计时: 若选永不, 设为 -1; 否则设为对应秒数 */
		int16_t sec = s_lockTimes[g_autoLockIdx];
		g_autoLockCountdown = (sec > 0) ? sec : -1;
		return g_autoLockIdx;
	}
	else if(key == KEY_CANCEL)
	{
		return 0xFF;
	}
	
	return 0xEE;
}

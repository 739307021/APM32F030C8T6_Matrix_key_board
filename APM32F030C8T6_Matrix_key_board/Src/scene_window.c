/**
 * scene_window.c - 场景设置窗口
 *
 * 参考: V系列 二合一控制服务器 用户手册-V1.3.0 第5.6节
 *
 * 场景是用于保存图层所有信息及图层相关联信息的参数集合。
 * 支持配置 256 个用户场景。
 *
 * 功能:
 *   场景列表、保存场景、加载场景、删除场景
 */

#include "matrix_gui.h"
#include "matrix_board.h"
#include "string.h"
#include "delay.h"
#include "strings.h"

/* ---- 场景常量 ---- */
#define MAX_SCENES       16   /* 设备端支持16个场景 */
#define SCENE_NAME_LEN   16
#define SCENE_PAGE_SIZE  5    /* 每页显示5个场景 */

/* ---- 窗口页面类型 ---- */
typedef enum {
	SCENE_PAGE_MAIN = 0,       /* 场景设置主页面 */
	SCENE_PAGE_LIST,           /* 场景列表 */
	SCENE_PAGE_OPERATION,      /* 场景操作 (保存/加载/删除) */
	SCENE_PAGE_CONFIRM,        /* 确认对话框 */
} SCENE_PAGE;

/* ---- 场景操作类型 ---- */
typedef enum {
	SCENE_OP_SAVE = 0,
	SCENE_OP_LOAD,
	SCENE_OP_DELETE,
} SCENE_OP;

/* ---- 场景状态 ---- */
typedef enum {
	SCENE_EMPTY = 0,    /* 空 */
	SCENE_SAVED,        /* 已保存 */
	SCENE_IN_USE,       /* 使用中 */
} SCENE_STATE;

/* ---- 场景数据 ---- */
typedef struct {
	char     name[SCENE_NAME_LEN];
	uint8_t  state;       /* SCENE_STATE */
} SceneInfo;

/* ---- 静态变量 ---- */
static SCENE_PAGE s_scenePage = SCENE_PAGE_MAIN;
static uint8_t    s_sceneMenuIdx = 0;
static uint8_t    s_sceneListIdx = 0;      /* 场景列表光标 */
static uint8_t    s_scenePageOffset = 0;   /* 场景列表翻页偏移 */
static SCENE_OP   s_curSceneOp = SCENE_OP_SAVE;
static uint8_t    s_curSceneIdx = 0;       /* 当前选中的场景索引 */
static SceneInfo  s_scenes[MAX_SCENES];

/* ---- 场景设置主菜单项 ---- */
#define SCENE_MAIN_CNT  4

static const STRING_ID s_sceneMainStrs[SCENE_MAIN_CNT] = {
	STRING_SCENE_LIST,     /* 场景列表 */
	STRING_SAVE_SCENE,     /* 保存场景 */
	STRING_LOAD_SCENE,     /* 加载场景 */
	STRING_DEL_SCENE,      /* 删除场景 */
};

/* ---- 前向声明 ---- */
static void DrawSceneMainPage(void);
static void DrawSceneList(void);
static void DrawSceneOperation(void);
static void DrawConfirmPage(void);

/* ---- 初始化场景数据 ---- */
static void InitSceneData(void)
{
	static uint8_t s_inited = 0;
	if (s_inited) return;
	s_inited = 1;

	for (int i = 0; i < MAX_SCENES; i++)
	{
		sprintf(s_scenes[i].name, "Scene %d", i + 1);
		s_scenes[i].state = SCENE_EMPTY;
	}

	/* 同步 g_modalFlag 中的场景状态 */
	for (int i = 0; i < 16; i++)
	{
		int byteIdx = i / 8;
		int bitIdx = i % 8;
		if (g_modalFlag[byteIdx] & (1 << bitIdx))
			s_scenes[i].state = SCENE_SAVED;
	}
}

/* ---- 按钮绘制 ---- */
#define BTN_W      130
#define BTN_H      14
#define BTN_SEP_X  ((X_MAX_PIXEL - BTN_W) / 2)
#define BTN_SEP_Y  1
#define TITLE_AREA_H 22

static void DrawListBtn2(uint8_t idx, uint8_t total, uint8_t selected, const char* label, const char* value)
{
	int y = TITLE_AREA_H + idx * (BTN_H + BTN_SEP_Y);
	int x = BTN_SEP_X;

	if (selected)
		Gui_DrawFrame(x, y, x + BTN_W, y + BTN_H, YELLOW, 0xFF);
	else
		Gui_DrawFrame(x, y, x + BTN_W, y + BTN_H, BLUE, 0xFF);

	uint16_t fg = selected ? BLACK : WHITE;
	uint16_t bg = selected ? YELLOW : BLUE;
	int labelW = strlen(label) * 8;
	Gui_DrawFont_GBK16(x + 4, y - 1, fg, bg, (uint8_t*)label);

	if (value && value[0])
	{
		int valW = strlen(value) * 8;
		Gui_DrawFont_GBK16(x + BTN_W - valW - 8, y - 1, fg, bg, (uint8_t*)value);
	}
}

static void DrawTitle2(const char* title)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, TITLE_AREA_H, BLUE, 0xFF);
	int w = strlen(title) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - w) / 2, (TITLE_AREA_H - 16) / 2, WHITE, BLUE, (uint8_t*)title);
	Gui_DrawLine(0, TITLE_AREA_H, X_MAX_PIXEL - 1, TITLE_AREA_H, WHITE);
}

/* ---- 场景设置主页面 ---- */
static void DrawSceneMainPage(void)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);

	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_SCENE_SET]);
	DrawTitle2((char*)s_txtBuf);

	for (int i = 0; i < SCENE_MAIN_CNT; i++)
	{
		strcpy((char*)s_txtBuf, g_strings[g_language][s_sceneMainStrs[i]]);
		DrawListBtn2(i, SCENE_MAIN_CNT, (i == s_sceneMenuIdx), (char*)s_txtBuf, "");
	}
}

/* ---- 场景列表 ---- */
static void DrawSceneList(void)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);

	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_SCENE_LIST]);
	DrawTitle2((char*)s_txtBuf);

	/* 显示当前页的场景 (最多5个) */
	for (int i = 0; i < SCENE_PAGE_SIZE; i++)
	{
		int sceneIdx = s_scenePageOffset + i;
		if (sceneIdx >= MAX_SCENES) break;

		char label[24];
		sprintf(label, "%-12s", s_scenes[sceneIdx].name);

		char val[16];
		switch (s_scenes[sceneIdx].state)
		{
		case SCENE_EMPTY:
			strcpy(val, g_strings[g_language][STRING_EMPTY]);
			break;
		case SCENE_SAVED:
			strcpy(val, g_strings[g_language][STRING_SAVED]);
			break;
		case SCENE_IN_USE:
			strcpy(val, g_strings[g_language][STRING_IN_USE]);
			break;
		}

		DrawListBtn2(i, SCENE_PAGE_SIZE, (i == s_sceneListIdx && sceneIdx < MAX_SCENES), label, val);
	}

	/* 底部翻页提示 */
	if (MAX_SCENES > SCENE_PAGE_SIZE)
	{
		char pageHint[32];
		sprintf(pageHint, "%d/%d", s_scenePageOffset / SCENE_PAGE_SIZE + 1,
				(MAX_SCENES + SCENE_PAGE_SIZE - 1) / SCENE_PAGE_SIZE);
		int hw = strlen(pageHint) * 8;
		Gui_DrawFont_GBK16((X_MAX_PIXEL - hw) / 2, Y_MAX_PIXEL - 18, GRAY2, GRAY2, (uint8_t*)pageHint);
	}
}

/* ---- 场景操作页面 ---- */
static void DrawSceneOperation(void)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);

	strcpy((char*)s_txtBuf, g_strings[g_language][s_sceneMainStrs[s_curSceneOp + 1]]);
	DrawTitle2((char*)s_txtBuf);

	/* 显示当前选中场景 */
	char info[32];
	sprintf(info, "Scene: %s", s_scenes[s_curSceneIdx].name);
	int iw = strlen(info) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - iw) / 2, TITLE_AREA_H + 16, WHITE, BLUE, (uint8_t*)info);

	/* 操作提示 */
	char* opMsg;
	switch (s_curSceneOp)
	{
	case SCENE_OP_SAVE:
		opMsg = "Save to this scene?";
		break;
	case SCENE_OP_LOAD:
		opMsg = "Load this scene?";
		break;
	case SCENE_OP_DELETE:
		opMsg = "Delete this scene?";
		break;
	default:
		opMsg = "";
		break;
	}

	int ow = strlen(opMsg) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - ow) / 2, TITLE_AREA_H + 40, GRAY2, BLUE, (uint8_t*)opMsg);

	/* CONFIRM 确认, CANCEL 取消 */
	strcpy((char*)s_txtBuf, "CONFIRM");
	int cw = strlen((char*)s_txtBuf) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - cw) / 2, TITLE_AREA_H + 64, YELLOW, BLUE, s_txtBuf);

	strcpy((char*)s_txtBuf, "Cancel");
	cw = strlen((char*)s_txtBuf) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - cw) / 2, TITLE_AREA_H + 84, WHITE, BLUE, s_txtBuf);
}

/* ---- 确认完成页面 ---- */
static void DrawConfirmPage(void)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);

	char* msg;
	switch (s_curSceneOp)
	{
	case SCENE_OP_SAVE:
		msg = "Scene Saved!";
		break;
	case SCENE_OP_LOAD:
		msg = "Scene Loaded!";
		break;
	case SCENE_OP_DELETE:
		msg = "Scene Deleted!";
		break;
	default:
		msg = "Done!";
		break;
	}

	int w = strlen(msg) * 8 + 20;
	int h = 50;
	int x = (X_MAX_PIXEL - w) / 2;
	int y = (Y_MAX_PIXEL - h) / 2;

	Gui_DrawFrame(x, y, x + w, y + h, BLUE, 0xFF);
	Gui_DrawFrame(x + 1, y + 1, x + w - 1, y + h - 1, WHITE, 0xFF);

	int mw = strlen(msg) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - mw) / 2, y + 18, BLACK, WHITE, (uint8_t*)msg);
}

/* ---- 公共入口 ---- */
void GUI_DrawSceneWindow(void)
{
	InitSceneData();

	switch (s_scenePage)
	{
	case SCENE_PAGE_MAIN:
		DrawSceneMainPage();
		break;
	case SCENE_PAGE_LIST:
		DrawSceneList();
		break;
	case SCENE_PAGE_OPERATION:
		DrawSceneOperation();
		break;
	case SCENE_PAGE_CONFIRM:
		DrawConfirmPage();
		break;
	}
}

/* ---- 执行场景操作 ---- */
static void ExecuteSceneOp(void)
{
	switch (s_curSceneOp)
	{
	case SCENE_OP_SAVE:
	{
		/* 更新场景状态为已保存 */
		s_scenes[s_curSceneIdx].state = SCENE_SAVED;
		/* 同步到 g_modalFlag */
		int byteIdx = s_curSceneIdx / 8;
		int bitIdx = s_curSceneIdx % 8;
		g_modalFlag[byteIdx] |= (1 << bitIdx);

		/* 发送串口命令 */
		sprintf((char*)s_txtBuf, "<SAVESCENE %d>", s_curSceneIdx + 1);
		HAL_UART_Transmit(&huart2, s_txtBuf, strlen((char*)s_txtBuf), 100);
		break;
	}
	case SCENE_OP_LOAD:
	{
		/* 先将所有"使用中"标记清除 */
		for (int i = 0; i < MAX_SCENES; i++)
		{
			if (s_scenes[i].state == SCENE_IN_USE)
				s_scenes[i].state = SCENE_SAVED;
		}
		s_scenes[s_curSceneIdx].state = SCENE_IN_USE;

		/* 发送串口命令 */
		sprintf((char*)s_txtBuf, "<LOADSCENE %d>", s_curSceneIdx + 1);
		HAL_UART_Transmit(&huart2, s_txtBuf, strlen((char*)s_txtBuf), 100);
		break;
	}
	case SCENE_OP_DELETE:
	{
		s_scenes[s_curSceneIdx].state = SCENE_EMPTY;
		/* 清除 g_modalFlag */
		int byteIdx = s_curSceneIdx / 8;
		int bitIdx = s_curSceneIdx % 8;
		g_modalFlag[byteIdx] &= ~(1 << bitIdx);

		/* 发送串口命令 */
		sprintf((char*)s_txtBuf, "<DELSCENE %d>", s_curSceneIdx + 1);
		HAL_UART_Transmit(&huart2, s_txtBuf, strlen((char*)s_txtBuf), 100);
		break;
	}
	}
}

/* ---- 局部刷新场景列表项 ---- */
static void RefreshSceneListItem(uint8_t idx, uint8_t selected)
{
	int sceneIdx = s_scenePageOffset + idx;
	if (sceneIdx >= MAX_SCENES) return;

	char label[24];
	sprintf(label, "%-12s", s_scenes[sceneIdx].name);

	char val[16];
	switch (s_scenes[sceneIdx].state)
	{
	case SCENE_EMPTY:  strcpy(val, g_strings[g_language][STRING_EMPTY]); break;
	case SCENE_SAVED:  strcpy(val, g_strings[g_language][STRING_SAVED]); break;
	case SCENE_IN_USE: strcpy(val, g_strings[g_language][STRING_IN_USE]); break;
	}

	DrawListBtn2(idx, SCENE_PAGE_SIZE, selected, label, val);
}

/* ---- 局部刷新主菜单项 ---- */
static void RefreshSceneMainItem(uint8_t idx, uint8_t selected)
{
	if (idx >= SCENE_MAIN_CNT) return;
	strcpy((char*)s_txtBuf, g_strings[g_language][s_sceneMainStrs[idx]]);
	DrawListBtn2(idx, SCENE_MAIN_CNT, selected, (char*)s_txtBuf, "");
}

/* ---- 按键处理 ---- */
uint8_t ProcSceneWindowKey(int key)
{
	/* ---- 确认页面 ---- */
	if (s_scenePage == SCENE_PAGE_CONFIRM)
	{
		/* 短暂显示确认信息后返回主页面 */
		Delay_ms(500);
		s_scenePage = SCENE_PAGE_MAIN;
		GUI_DrawSceneWindow();
		return 0;
	}

	/* ---- 场景操作确认页面 ---- */
	if (s_scenePage == SCENE_PAGE_OPERATION)
	{
		if (key == KEY_CONFIRM)
		{
			ExecuteSceneOp();
			s_scenePage = SCENE_PAGE_CONFIRM;
			GUI_DrawSceneWindow();
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_scenePage = SCENE_PAGE_MAIN;
			GUI_DrawSceneWindow();
			return 0;
		}
		return 0;
	}

	/* ---- 场景列表页面 ---- */
	if (s_scenePage == SCENE_PAGE_LIST)
	{
		if (key == KEY_NEXT)
		{
			uint8_t lastIdx = s_sceneListIdx;
			s_sceneListIdx++;
			if (s_sceneListIdx >= SCENE_PAGE_SIZE ||
				s_scenePageOffset + s_sceneListIdx >= MAX_SCENES)
			{
				/* 翻到下一页 - 需要全屏刷新 */
				s_scenePageOffset += SCENE_PAGE_SIZE;
				if (s_scenePageOffset >= MAX_SCENES)
					s_scenePageOffset = 0;
				s_sceneListIdx = 0;
				GUI_DrawSceneWindow();
			}
			else
			{
				/* 同页内移动 - 局部刷新 */
				RefreshSceneListItem(lastIdx, 0);
				RefreshSceneListItem(s_sceneListIdx, 1);
			}
			return 0;
		}
		else if (key == KEY_PREV)
		{
			uint8_t lastIdx = s_sceneListIdx;
			if (s_sceneListIdx == 0)
			{
				/* 翻到上一页 - 需要全屏刷新 */
				if (s_scenePageOffset == 0)
					s_scenePageOffset = ((MAX_SCENES - 1) / SCENE_PAGE_SIZE) * SCENE_PAGE_SIZE;
				else
					s_scenePageOffset -= SCENE_PAGE_SIZE;
				s_sceneListIdx = SCENE_PAGE_SIZE - 1;
				if (s_scenePageOffset + s_sceneListIdx >= MAX_SCENES)
					s_sceneListIdx = (MAX_SCENES % SCENE_PAGE_SIZE) - 1;
				GUI_DrawSceneWindow();
			}
			else
			{
				s_sceneListIdx--;
				/* 同页内移动 - 局部刷新 */
				RefreshSceneListItem(lastIdx, 0);
				RefreshSceneListItem(s_sceneListIdx, 1);
			}
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			s_curSceneIdx = s_scenePageOffset + s_sceneListIdx;
			if (s_curSceneIdx < MAX_SCENES)
			{
				/* 根据进入列表的目的执行操作 */
				/* 默认: 如果场景已保存则加载, 否则保存 */
				if (s_scenes[s_curSceneIdx].state == SCENE_EMPTY)
					s_curSceneOp = SCENE_OP_SAVE;
				else
					s_curSceneOp = SCENE_OP_LOAD;

				s_scenePage = SCENE_PAGE_OPERATION;
				GUI_DrawSceneWindow();
			}
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_scenePage = SCENE_PAGE_MAIN;
			GUI_DrawSceneWindow();
			return 0;
		}
		return 0;
	}

	/* ---- 场景设置主页面 ---- */
	if (key == KEY_NEXT)
	{
		uint8_t lastIdx = s_sceneMenuIdx;
		s_sceneMenuIdx = (s_sceneMenuIdx + 1) % SCENE_MAIN_CNT;
		RefreshSceneMainItem(lastIdx, 0);
		RefreshSceneMainItem(s_sceneMenuIdx, 1);
	}
	else if (key == KEY_PREV)
	{
		uint8_t lastIdx = s_sceneMenuIdx;
		s_sceneMenuIdx = (s_sceneMenuIdx == 0) ? SCENE_MAIN_CNT - 1 : s_sceneMenuIdx - 1;
		RefreshSceneMainItem(lastIdx, 0);
		RefreshSceneMainItem(s_sceneMenuIdx, 1);
	}
	else if (key == KEY_CONFIRM)
	{
		switch (s_sceneMenuIdx)
		{
		case 0: /* 场景列表 */
			s_scenePage = SCENE_PAGE_LIST;
			s_sceneListIdx = 0;
			s_scenePageOffset = 0;
			break;
		case 1: /* 保存场景 */
			s_curSceneOp = SCENE_OP_SAVE;
			s_scenePage = SCENE_PAGE_LIST;
			s_sceneListIdx = 0;
			s_scenePageOffset = 0;
			break;
		case 2: /* 加载场景 */
			s_curSceneOp = SCENE_OP_LOAD;
			s_scenePage = SCENE_PAGE_LIST;
			s_sceneListIdx = 0;
			s_scenePageOffset = 0;
			break;
		case 3: /* 删除场景 */
			s_curSceneOp = SCENE_OP_DELETE;
			s_scenePage = SCENE_PAGE_LIST;
			s_sceneListIdx = 0;
			s_scenePageOffset = 0;
			break;
		}
		GUI_DrawSceneWindow();
	}
	else if (key == KEY_CANCEL)
	{
		return 0xFF; /* 返回上级菜单 */
	}

	return 0;
}

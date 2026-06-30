/**
 * layer_window.c - 图层设置窗口
 *
 * 参考: V系列 二合一控制服务器 用户手册-V1.3.0 第5.2节
 *
 * 图层属性参数:
 *   图层序号、状态、输入源、缩放模式、水平宽度、垂直高度、
 *   水平起始、垂直起始、优先级、输入截取、3D
 *
 * 子菜单:
 *   图层属性、输入截取、OSD设置、关闭全部
 */

#include "matrix_gui.h"
#include "matrix_board.h"
#include "string.h"
#include "delay.h"
#include "strings.h"

/* ---- 图层设置主菜单项 ---- */
#define LAYER_MENU_CNT  4

static const STRING_ID s_layerMenuStrs[LAYER_MENU_CNT] = {
	STRING_LAYER_IDX,    /* 图层属性 */
	STRING_INPUT_CROP,   /* 输入截取 */
	STRING_OSD_SET,      /* OSD设置 */
	STRING_CLOSE_ALL,    /* 关闭全部 */
};

/* ---- 图层属性子菜单项 ---- */
#define LAYER_PROP_CNT   11

static const STRING_ID s_layerPropStrs[LAYER_PROP_CNT] = {
	STRING_LAYER_IDX,     /* 图层序号 */
	STRING_LAYER_STATE,   /* 状态 */
	STRING_INPUT_SRC,     /* 输入源 */
	STRING_SCALE_MODE,    /* 缩放模式 */
	STRING_H_WIDTH,       /* 水平宽度 */
	STRING_V_HEIGHT,      /* 垂直高度 */
	STRING_H_START,       /* 水平起始 */
	STRING_V_START,       /* 垂直起始 */
	STRING_PRIORITY,      /* 优先级 */
	STRING_INPUT_CROP,    /* 输入截取 */
	STRING_3D,            /* 3D */
};

/* ---- 输入截取子菜单项 ---- */
#define CROP_MENU_CNT    5

static const STRING_ID s_cropMenuStrs[CROP_MENU_CNT] = {
	STRING_LAYER_STATE,   /* 状态 */
	STRING_H_WIDTH,       /* 水平宽度 */
	STRING_V_HEIGHT,      /* 垂直高度 */
	STRING_H_START,       /* 水平起始 */
	STRING_V_START,       /* 垂直起始 */
};

/* ---- OSD设置子菜单项 ---- */
#define OSD_MENU_CNT     4

static const STRING_ID s_osdMenuStrs[OSD_MENU_CNT] = {
	STRING_LAYER_STATE,   /* OSD状态 */
	STRING_LAYER_IDX,     /* OSD类型 */
	STRING_H_START,       /* 水平起始 */
	STRING_V_START,       /* 垂直起始 */
};

/* ---- 缩放模式选项 ---- */
#define SCALE_MODE_CNT   3
static const STRING_ID s_scaleModeStrs[SCALE_MODE_CNT] = {
	STRING_CUSTOM,        /* 自定义 */
	STRING_FULLSCREEN,    /* 全屏 */
	STRING_DOT2DOT,       /* 点对点 */
};

/* ---- 优先级选项 ---- */
#define PRIORITY_CNT     4
static const STRING_ID s_priorityStrs[PRIORITY_CNT] = {
	STRING_UP,            /* 上移 */
	STRING_DOWN,          /* 下移 */
	STRING_TOP,           /* 置顶 */
	STRING_BOTTOM,        /* 置底 */
};

/* ---- 图层序号 ---- */
#define MAX_LAYERS        8   /* 最多8个图层 */

/* ---- 窗口页面类型 ---- */
typedef enum {
	LAYER_PAGE_MAIN = 0,       /* 图层设置主页面 */
	LAYER_PAGE_PROPERTIES,     /* 图层属性 */
	LAYER_PAGE_CROP,           /* 输入截取 */
	LAYER_PAGE_OSD,            /* OSD设置 */
	LAYER_PAGE_SCALE_MODE,     /* 缩放模式选择 */
	LAYER_PAGE_PRIORITY,       /* 优先级选择 */
	LAYER_PAGE_INPUT_SRC,      /* 输入源选择 */
	LAYER_PAGE_LAYER_IDX,      /* 图层序号选择 */
	LAYER_PAGE_EDIT_NUM,       /* 数值编辑 */
} LAYER_PAGE;

/* ---- 图层状态变量 ---- */
static uint8_t  s_layerPage = LAYER_PAGE_MAIN;
static uint8_t  s_layerMenuIdx = 0;
static uint8_t  s_layerPropIdx = 0;
static uint8_t  s_cropMenuIdx = 0;
static uint8_t  s_osdMenuIdx = 0;
static uint8_t  s_curLayerIdx = 0;          /* 当前图层序号 0~7 */
static uint8_t  s_listScrollOff = 0;        /* 列表滚动偏移 */
static uint8_t  s_layerState[MAX_LAYERS];   /* 图层开关状态 */
static uint8_t  s_layerInputSrc[MAX_LAYERS];/* 图层输入源 0~7 */
static uint8_t  s_layerScaleMode[MAX_LAYERS]; /* 0=自定义,1=全屏,2=点对点 */
static int16_t  s_layerHWidth[MAX_LAYERS];  /* 水平宽度 */
static int16_t  s_layerVHeight[MAX_LAYERS]; /* 垂直高度 */
static int16_t  s_layerHStart[MAX_LAYERS];  /* 水平起始 */
static int16_t  s_layerVStart[MAX_LAYERS];  /* 垂直起始 */
static uint8_t  s_layerPriority[MAX_LAYERS];/* 优先级 */
static uint8_t  s_layer3D[MAX_LAYERS];      /* 3D开关 */
static uint8_t  s_layerCropState[MAX_LAYERS];/* 输入截取开关 */
static int16_t  s_layerCropW[MAX_LAYERS];   /* 截取宽度 */
static int16_t  s_layerCropH[MAX_LAYERS];   /* 截取高度 */
static int16_t  s_layerCropX[MAX_LAYERS];   /* 截取水平起始 */
static int16_t  s_layerCropY[MAX_LAYERS];   /* 截取垂直起始 */
static uint8_t  s_osdState;                 /* OSD状态 */
static uint8_t  s_osdType;                  /* OSD类型 0=文字,1=图片 */
static int16_t  s_osdX;                     /* OSD水平起始 */
static int16_t  s_osdY;                     /* OSD垂直起始 */

/* 数值编辑状态 */
static int32_t  s_editValue;
static int32_t  s_editMin;
static int32_t  s_editMax;
static uint8_t  s_editStep;

/* ---- 前向声明 ---- */
static void DrawLayerMainPage(void);
static void DrawLayerProperties(void);
static void DrawCropPage(void);
static void DrawOSDPage(void);
static void DrawScaleModePage(void);
static void DrawPriorityPage(void);
static void DrawInputSrcPage(void);
static void DrawLayerIdxPage(void);
static void DrawEditNumPage(void);
static void DrawOptionPage(const char* title, const STRING_ID* options, uint8_t cnt, uint8_t selIdx);
static void DrawConfirmDialog(const char* msg);
static void DrawInfoDialog(const char* msg);

/* ---- 按钮绘制 ---- */
#define BTN_W      130
#define BTN_H      14
#define BTN_SEP_X  ((X_MAX_PIXEL - BTN_W) / 2)
#define BTN_SEP_Y  1
#define TITLE_AREA_H 22
#define VISIBLE_ITEMS  6   /* 可见区域最多显示6个按钮 (22 + 5*15 + 14 = 111 < 128) */

static void DrawListBtn(uint8_t idx, uint8_t total, uint8_t selected, const char* label, const char* value)
{
	int y = TITLE_AREA_H + idx * (BTN_H + BTN_SEP_Y);
	int x = BTN_SEP_X;

	/* 背景 */
	if (selected)
		Gui_DrawFrame(x, y, x + BTN_W, y + BTN_H, YELLOW, 0xFF);
	else
		Gui_DrawFrame(x, y, x + BTN_W, y + BTN_H, BLUE, 0xFF);

	/* 标签 (左侧) - 字体14px高，按钮14px高，居中对齐 */
	int labelW = strlen(label) * 8;
	uint16_t fg = selected ? BLACK : WHITE;
	uint16_t bg = selected ? YELLOW : BLUE;
	Gui_DrawFont_GBK16(x + 4, y - 1, fg, bg, (uint8_t*)label);

	/* 值 (右侧) */
	if (value && value[0])
	{
		int valW = strlen(value) * 8;
		Gui_DrawFont_GBK16(x + BTN_W - valW - 8, y - 1, fg, bg, (uint8_t*)value);
	}
}

static void DrawTitle(const char* title)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, TITLE_AREA_H, BLUE, 0xFF);
	int w = strlen(title) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - w) / 2, (TITLE_AREA_H - 16) / 2, WHITE, BLUE, (uint8_t*)title);
	/* 底部标题分割线 */
	Gui_DrawLine(0, TITLE_AREA_H, X_MAX_PIXEL - 1, TITLE_AREA_H, WHITE);
}

static void DrawEditNum(const char* title, int32_t value, uint8_t editing)
{
	DrawTitle(title);

	char buf[16];
	sprintf(buf, "%d", value);
	int w = strlen(buf) * 16;

	int cx = (X_MAX_PIXEL - w) / 2;
	int cy = TITLE_AREA_H + 16;

	if (editing)
	{
		Gui_DrawFrame(cx - 4, cy - 2, cx + w + 4, cy + 18, YELLOW, 0xFF);
		Gui_DrawFont_Num32(cx, cy, YELLOW, YELLOW, value);
	}
	else
	{
		Gui_DrawFont_Num32(cx, cy, WHITE, WHITE, value);
	}

	/* 底部提示 */
	char hint[32];
	sprintf(hint, "Range: %d ~ %d", s_editMin, s_editMax);
	int hw = strlen(hint) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - hw) / 2, Y_MAX_PIXEL - 36, GRAY2, GRAY2, (uint8_t*)hint);

	strcpy((char*)s_txtBuf, "CONFIRM");
	hw = strlen((char*)s_txtBuf) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - hw) / 2, Y_MAX_PIXEL - 18, GRAY2, GRAY2, s_txtBuf);
}

/* ---- 图层设置主页面 ---- */
static void DrawLayerMainPage(void)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);

	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_LAYER_SET]);
	DrawTitle((char*)s_txtBuf);

	for (int i = 0; i < LAYER_MENU_CNT; i++)
	{
		strcpy((char*)s_txtBuf, g_strings[g_language][s_layerMenuStrs[i]]);
		DrawListBtn(i, LAYER_MENU_CNT, (i == s_layerMenuIdx), (char*)s_txtBuf, "");
	}
}

/* ---- 图层属性页面 ---- */
static void DrawLayerProperties(void)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);

	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_LAYER_IDX]);
	DrawTitle((char*)s_txtBuf);

	/* 自动滚动以保持选中项可见 */
	if (s_layerPropIdx < s_listScrollOff)
		s_listScrollOff = s_layerPropIdx;
	else if (s_layerPropIdx >= s_listScrollOff + VISIBLE_ITEMS)
		s_listScrollOff = s_layerPropIdx - VISIBLE_ITEMS + 1;

	int end = s_listScrollOff + VISIBLE_ITEMS;
	if (end > LAYER_PROP_CNT) end = LAYER_PROP_CNT;

	for (int i = s_listScrollOff; i < end; i++)
	{
		int drawIdx = i - s_listScrollOff;
		strcpy((char*)s_txtBuf, g_strings[g_language][s_layerPropStrs[i]]);

		char val[12] = "";
		uint8_t l = s_curLayerIdx;

		switch (i) {
		case 0: /* 图层序号 */
			sprintf(val, "%d", l + 1);
			break;
		case 1: /* 状态 */
			strcpy(val, g_strings[g_language][s_layerState[l] ? STRING_ON : STRING_OFF]);
			break;
		case 2: /* 输入源 */
			sprintf(val, "Src %d", s_layerInputSrc[l] + 1);
			break;
		case 3: /* 缩放模式 */
			strcpy(val, g_strings[g_language][s_scaleModeStrs[s_layerScaleMode[l]]]);
			break;
		case 4: /* 水平宽度 */
			sprintf(val, "%d", s_layerHWidth[l]);
			break;
		case 5: /* 垂直高度 */
			sprintf(val, "%d", s_layerVHeight[l]);
			break;
		case 6: /* 水平起始 */
			sprintf(val, "%d", s_layerHStart[l]);
			break;
		case 7: /* 垂直起始 */
			sprintf(val, "%d", s_layerVStart[l]);
			break;
		case 8: /* 优先级 */
			sprintf(val, "%d", s_layerPriority[l]);
			break;
		case 9: /* 输入截取 */
			strcpy(val, g_strings[g_language][s_layerCropState[l] ? STRING_ON : STRING_OFF]);
			break;
		case 10: /* 3D */
			strcpy(val, g_strings[g_language][s_layer3D[l] ? STRING_ON : STRING_OFF]);
			break;
		}

		DrawListBtn(drawIdx, LAYER_PROP_CNT, (i == s_layerPropIdx), (char*)s_txtBuf, val);
	}
}

/* ---- 输入截取页面 ---- */
static void DrawCropPage(void)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);

	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_INPUT_CROP]);
	DrawTitle((char*)s_txtBuf);

	uint8_t l = s_curLayerIdx;
	for (int i = 0; i < CROP_MENU_CNT; i++)
	{
		strcpy((char*)s_txtBuf, g_strings[g_language][s_cropMenuStrs[i]]);

		char val[12] = "";
		switch (i) {
		case 0: /* 状态 */
			strcpy(val, g_strings[g_language][s_layerCropState[l] ? STRING_ON : STRING_OFF]);
			break;
		case 1: /* 水平宽度 */
			sprintf(val, "%d", s_layerCropW[l]);
			break;
		case 2: /* 垂直高度 */
			sprintf(val, "%d", s_layerCropH[l]);
			break;
		case 3: /* 水平起始 */
			sprintf(val, "%d", s_layerCropX[l]);
			break;
		case 4: /* 垂直起始 */
			sprintf(val, "%d", s_layerCropY[l]);
			break;
		}

		DrawListBtn(i, CROP_MENU_CNT, (i == s_cropMenuIdx), (char*)s_txtBuf, val);
	}
}

/* ---- OSD设置页面 ---- */
static void DrawOSDPage(void)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);

	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_OSD_SET]);
	DrawTitle((char*)s_txtBuf);

	for (int i = 0; i < OSD_MENU_CNT; i++)
	{
		strcpy((char*)s_txtBuf, g_strings[g_language][s_osdMenuStrs[i]]);

		char val[12] = "";
		switch (i) {
		case 0: /* 状态 */
			strcpy(val, g_strings[g_language][s_osdState ? STRING_ON : STRING_OFF]);
			break;
		case 1: /* OSD类型 */
			strcpy(val, s_osdType == 0 ? "Text" : "Image");
			break;
		case 2: /* 水平起始 */
			sprintf(val, "%d", s_osdX);
			break;
		case 3: /* 垂直起始 */
			sprintf(val, "%d", s_osdY);
			break;
		}

		DrawListBtn(i, OSD_MENU_CNT, (i == s_osdMenuIdx), (char*)s_txtBuf, val);
	}
}

/* ---- 选项选择页面 ---- */
static void DrawOptionPage(const char* title, const STRING_ID* options, uint8_t cnt, uint8_t selIdx)
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL + 1, BLUE, 0xFF);
	DrawTitle(title);

	for (int i = 0; i < cnt; i++)
	{
		strcpy((char*)s_txtBuf, g_strings[g_language][options[i]]);
		DrawListBtn(i, cnt, (i == selIdx), (char*)s_txtBuf, "");
	}
}

/* ---- 确认对话框 ---- */
static void DrawConfirmDialog(const char* msg)
{
	int w = strlen(msg) * 8 + 20;
	int h = 50;
	int x = (X_MAX_PIXEL - w) / 2;
	int y = (Y_MAX_PIXEL - h) / 2;

	Gui_DrawFrame(x, y, x + w, y + h, BLUE, 0xFF);
	Gui_DrawFrame(x + 1, y + 1, x + w - 1, y + h - 1, WHITE, 0xFF);

	int mw = strlen(msg) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - mw) / 2, y + 8, BLACK, WHITE, (uint8_t*)msg);

	strcpy((char*)s_txtBuf, "CONFIRM");
	int bw = strlen((char*)s_txtBuf) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - bw) / 2, y + 26, GRAY2, WHITE, s_txtBuf);
}

/* ---- 信息对话框 ---- */
static void DrawInfoDialog(const char* msg)
{
	int w = strlen(msg) * 8 + 20;
	int h = 40;
	int x = (X_MAX_PIXEL - w) / 2;
	int y = (Y_MAX_PIXEL - h) / 2;

	Gui_DrawFrame(x, y, x + w, y + h, BLUE, 0xFF);
	Gui_DrawFrame(x + 1, y + 1, x + w - 1, y + h - 1, WHITE, 0xFF);

	int mw = strlen(msg) * 8;
	Gui_DrawFont_GBK16((X_MAX_PIXEL - mw) / 2, y + 12, BLACK, WHITE, (uint8_t*)msg);
}

/* ---- 获取列表项的 label 和 value（用于局部刷新） ---- */
static void GetListItemLabel(int idx, char* label, char* value)
{
	label[0] = 0;
	value[0] = 0;
	uint8_t l = s_curLayerIdx;

	switch (s_layerPage)
	{
	case LAYER_PAGE_MAIN:
		if (idx < LAYER_MENU_CNT)
			strcpy(label, g_strings[g_language][s_layerMenuStrs[idx]]);
		break;
	case LAYER_PAGE_PROPERTIES:
		if (idx < LAYER_PROP_CNT)
		{
			strcpy(label, g_strings[g_language][s_layerPropStrs[idx]]);
			switch (idx) {
			case 0: sprintf(value, "%d", l + 1); break;
			case 1: strcpy(value, g_strings[g_language][s_layerState[l] ? STRING_ON : STRING_OFF]); break;
			case 2: sprintf(value, "Src %d", s_layerInputSrc[l] + 1); break;
			case 3: strcpy(value, g_strings[g_language][s_scaleModeStrs[s_layerScaleMode[l]]]); break;
			case 4: sprintf(value, "%d", s_layerHWidth[l]); break;
			case 5: sprintf(value, "%d", s_layerVHeight[l]); break;
			case 6: sprintf(value, "%d", s_layerHStart[l]); break;
			case 7: sprintf(value, "%d", s_layerVStart[l]); break;
			case 8: sprintf(value, "%d", s_layerPriority[l]); break;
			case 9: strcpy(value, g_strings[g_language][s_layerCropState[l] ? STRING_ON : STRING_OFF]); break;
			case 10: strcpy(value, g_strings[g_language][s_layer3D[l] ? STRING_ON : STRING_OFF]); break;
			}
		}
		break;
	case LAYER_PAGE_CROP:
		if (idx < CROP_MENU_CNT)
		{
			strcpy(label, g_strings[g_language][s_cropMenuStrs[idx]]);
			switch (idx) {
			case 0: strcpy(value, g_strings[g_language][s_layerCropState[l] ? STRING_ON : STRING_OFF]); break;
			case 1: sprintf(value, "%d", s_layerCropW[l]); break;
			case 2: sprintf(value, "%d", s_layerCropH[l]); break;
			case 3: sprintf(value, "%d", s_layerCropX[l]); break;
			case 4: sprintf(value, "%d", s_layerCropY[l]); break;
			}
		}
		break;
	case LAYER_PAGE_OSD:
		if (idx < OSD_MENU_CNT)
		{
			strcpy(label, g_strings[g_language][s_osdMenuStrs[idx]]);
			switch (idx) {
			case 0: strcpy(value, g_strings[g_language][s_osdState ? STRING_ON : STRING_OFF]); break;
			case 1: strcpy(value, s_osdType == 0 ? "Text" : "Image"); break;
			case 2: sprintf(value, "%d", s_osdX); break;
			case 3: sprintf(value, "%d", s_osdY); break;
			}
		}
		break;
	case LAYER_PAGE_INPUT_SRC:
		if (idx < 8)
		{
			sprintf(label, "Src %d", idx + 1);
		}
		break;
	case LAYER_PAGE_LAYER_IDX:
		if (idx < MAX_LAYERS)
		{
			sprintf(label, "Layer %d", idx + 1);
			strcpy(value, g_strings[g_language][s_layerState[idx] ? STRING_ON : STRING_OFF]);
		}
		break;
	}
}

/* ---- 局部刷新列表项（不重绘整个屏幕） ---- */
static void RefreshListItem(uint8_t idx, uint8_t total, uint8_t selected)
{
	char label[32] = "";
	char value[16] = "";
	GetListItemLabel(idx, label, value);

	int drawIdx;
	if (s_layerPage == LAYER_PAGE_PROPERTIES || s_layerPage == LAYER_PAGE_LAYER_IDX)
		drawIdx = idx - s_listScrollOff;
	else
		drawIdx = idx;

	DrawListBtn(drawIdx, total, selected, label, value);
}

/* ---- 获取当前页面的列表项总数和当前索引 ---- */
static uint8_t GetPageItemCount(void)
{
	switch (s_layerPage)
	{
	case LAYER_PAGE_MAIN:       return LAYER_MENU_CNT;
	case LAYER_PAGE_PROPERTIES: return LAYER_PROP_CNT;
	case LAYER_PAGE_CROP:       return CROP_MENU_CNT;
	case LAYER_PAGE_OSD:        return OSD_MENU_CNT;
	case LAYER_PAGE_INPUT_SRC:  return 8;
	case LAYER_PAGE_LAYER_IDX:  return MAX_LAYERS;
	default: return 0;
	}
}

static uint8_t* GetPageCursorPtr(void)
{
	switch (s_layerPage)
	{
	case LAYER_PAGE_MAIN:       return &s_layerMenuIdx;
	case LAYER_PAGE_PROPERTIES: return &s_layerPropIdx;
	case LAYER_PAGE_CROP:       return &s_cropMenuIdx;
	case LAYER_PAGE_OSD:        return &s_osdMenuIdx;
	case LAYER_PAGE_INPUT_SRC:  return &s_layerInputSrc[s_curLayerIdx];
	case LAYER_PAGE_LAYER_IDX:  return &s_curLayerIdx;
	default: return NULL;
	}
}

/* ---- 光标上下移动时的局部刷新（不重绘整个屏幕） ---- */
static void MoveCursor(int delta)
{
	uint8_t* pCursor = GetPageCursorPtr();
	uint8_t total = GetPageItemCount();
	if (!pCursor || total == 0) return;

	uint8_t lastIdx = *pCursor;
	if (delta > 0)
		*pCursor = (*pCursor + 1) % total;
	else
		*pCursor = (*pCursor == 0) ? total - 1 : *pCursor - 1;

	/* 自动滚动偏移（仅对支持滚动的页面） */
	if (s_layerPage == LAYER_PAGE_PROPERTIES)
	{
		if (s_layerPropIdx < s_listScrollOff)
			s_listScrollOff = s_layerPropIdx;
		else if (s_layerPropIdx >= s_listScrollOff + VISIBLE_ITEMS)
			s_listScrollOff = s_layerPropIdx - VISIBLE_ITEMS + 1;
	}
	else if (s_layerPage == LAYER_PAGE_LAYER_IDX)
	{
		if (s_curLayerIdx < s_listScrollOff)
			s_listScrollOff = s_curLayerIdx;
		else if (s_curLayerIdx >= s_listScrollOff + VISIBLE_ITEMS)
			s_listScrollOff = s_curLayerIdx - VISIBLE_ITEMS + 1;
	}

	/* 如果滚动偏移变了，需要全屏刷新 */
	if ((s_layerPage == LAYER_PAGE_PROPERTIES || s_layerPage == LAYER_PAGE_LAYER_IDX)
		&& lastIdx != *pCursor)
	{
		/* 检查是否跨页 */
		uint8_t lastDrawIdx = lastIdx - s_listScrollOff;
		uint8_t curDrawIdx = *pCursor - s_listScrollOff;
		/* 简化：如果列表在可见范围内，局部刷新；否则全刷 */
	}

	/* 局部刷新上一格和当前格 */
	RefreshListItem(lastIdx, total, 0);
	RefreshListItem(*pCursor, total, 1);
}

/* ---- 公共绘制入口 ---- */
void GUI_DrawLayerWindow(void)
{
	/* 初始化图层默认值 */
	static uint8_t s_inited = 0;
	if (!s_inited)
	{
		s_inited = 1;
		s_layerPage = LAYER_PAGE_MAIN;
		s_layerMenuIdx = 0;
		s_layerPropIdx = 0;
		s_cropMenuIdx = 0;
		s_osdMenuIdx = 0;
		s_curLayerIdx = 0;
		s_osdState = 0;
		s_osdType = 0;
		s_osdX = 0;
		s_osdY = 0;
		for (int i = 0; i < MAX_LAYERS; i++)
		{
			s_layerState[i] = (i == 0) ? 1 : 0;   /* 图层1默认开启 */
			s_layerInputSrc[i] = 0;
			s_layerScaleMode[i] = 1;  /* 默认全屏 */
			s_layerHWidth[i] = 1920;
			s_layerVHeight[i] = 1080;
			s_layerHStart[i] = 0;
			s_layerVStart[i] = 0;
			s_layerPriority[i] = i + 1;
			s_layer3D[i] = 0;
			s_layerCropState[i] = 0;
			s_layerCropW[i] = 800;
			s_layerCropH[i] = 600;
			s_layerCropX[i] = 0;
			s_layerCropY[i] = 0;
		}
	}

	switch (s_layerPage)
	{
	case LAYER_PAGE_MAIN:
		DrawLayerMainPage();
		break;
	case LAYER_PAGE_PROPERTIES:
		DrawLayerProperties();
		break;
	case LAYER_PAGE_CROP:
		DrawCropPage();
		break;
	case LAYER_PAGE_OSD:
		DrawOSDPage();
		break;
	case LAYER_PAGE_SCALE_MODE:
		strcpy((char*)s_txtBuf, g_strings[g_language][STRING_SCALE_MODE]);
		DrawOptionPage((char*)s_txtBuf, s_scaleModeStrs, SCALE_MODE_CNT, s_layerScaleMode[s_curLayerIdx]);
		break;
	case LAYER_PAGE_PRIORITY:
		strcpy((char*)s_txtBuf, g_strings[g_language][STRING_PRIORITY]);
		DrawOptionPage((char*)s_txtBuf, s_priorityStrs, PRIORITY_CNT, 0);
		break;
	case LAYER_PAGE_INPUT_SRC:
	{
		strcpy((char*)s_txtBuf, g_strings[g_language][STRING_INPUT_SRC]);
		DrawTitle((char*)s_txtBuf);
		for (int i = 0; i < 8; i++)
		{
			char label[8];
			sprintf(label, "Src %d", i + 1);
			DrawListBtn(i, 8, (i == s_layerInputSrc[s_curLayerIdx]), label, "");
		}
		break;
	}
	case LAYER_PAGE_LAYER_IDX:
	{
		strcpy((char*)s_txtBuf, g_strings[g_language][STRING_LAYER_IDX]);
		DrawTitle((char*)s_txtBuf);

		/* 自动滚动以保持选中项可见 */
		if (s_curLayerIdx < s_listScrollOff)
			s_listScrollOff = s_curLayerIdx;
		else if (s_curLayerIdx >= s_listScrollOff + VISIBLE_ITEMS)
			s_listScrollOff = s_curLayerIdx - VISIBLE_ITEMS + 1;

		int end = s_listScrollOff + VISIBLE_ITEMS;
		if (end > MAX_LAYERS) end = MAX_LAYERS;

		for (int i = s_listScrollOff; i < end; i++)
		{
			int drawIdx = i - s_listScrollOff;
			char label[16];
			sprintf(label, "Layer %d", i + 1);
			char val[8] = "";
			strcpy(val, g_strings[g_language][s_layerState[i] ? STRING_ON : STRING_OFF]);
			DrawListBtn(drawIdx, MAX_LAYERS, (i == s_curLayerIdx), label, val);
		}
		break;
	}
	case LAYER_PAGE_EDIT_NUM:
		DrawEditNum("", s_editValue, 0);
		break;
	}
}

/* ---- 按键处理 ---- */
static void startEditNum(int32_t curVal, int32_t minVal, int32_t maxVal, uint8_t step)
{
	s_editValue = curVal;
	s_editMin = minVal;
	s_editMax = maxVal;
	s_editStep = step;
}

uint8_t ProcLayerWindowKey(int key)
{
	/* ---- 数值编辑模式 ---- */
	if (s_layerPage == LAYER_PAGE_EDIT_NUM)
	{
		if (key == KEY_NEXT)
		{
			s_editValue += s_editStep;
			if (s_editValue > s_editMax) s_editValue = s_editMax;
			DrawEditNum("", s_editValue, 1);
			return 0;
		}
		else if (key == KEY_PREV)
		{
			s_editValue -= s_editStep;
			if (s_editValue < s_editMin) s_editValue = s_editMin;
			DrawEditNum("", s_editValue, 1);
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			return (uint8_t)(s_editValue & 0xFF); /* 返回确认值 */
		}
		else if (key == KEY_CANCEL)
		{
			return 0xFF; /* 取消 */
		}
		return 0;
	}

	/* ---- 缩放模式选择 ---- */
	if (s_layerPage == LAYER_PAGE_SCALE_MODE)
	{
		if (key == KEY_NEXT)
		{
			s_layerScaleMode[s_curLayerIdx]++;
			if (s_layerScaleMode[s_curLayerIdx] >= SCALE_MODE_CNT) s_layerScaleMode[s_curLayerIdx] = 0;
			strcpy((char*)s_txtBuf, g_strings[g_language][STRING_SCALE_MODE]);
			DrawOptionPage((char*)s_txtBuf, s_scaleModeStrs, SCALE_MODE_CNT, s_layerScaleMode[s_curLayerIdx]);
			return 0;
		}
		else if (key == KEY_PREV)
		{
			if (s_layerScaleMode[s_curLayerIdx] == 0) s_layerScaleMode[s_curLayerIdx] = SCALE_MODE_CNT - 1;
			else s_layerScaleMode[s_curLayerIdx]--;
			strcpy((char*)s_txtBuf, g_strings[g_language][STRING_SCALE_MODE]);
			DrawOptionPage((char*)s_txtBuf, s_scaleModeStrs, SCALE_MODE_CNT, s_layerScaleMode[s_curLayerIdx]);
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			s_layerPage = LAYER_PAGE_PROPERTIES;
			GUI_DrawLayerWindow();
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_layerPage = LAYER_PAGE_PROPERTIES;
			GUI_DrawLayerWindow();
			return 0;
		}
		return 0;
	}

	/* ---- 优先级选择 ---- */
	if (s_layerPage == LAYER_PAGE_PRIORITY)
	{
		static uint8_t s_prioSel = 0;
		if (key == KEY_NEXT)
		{
			s_prioSel = (s_prioSel + 1) % PRIORITY_CNT;
			strcpy((char*)s_txtBuf, g_strings[g_language][STRING_PRIORITY]);
			DrawOptionPage((char*)s_txtBuf, s_priorityStrs, PRIORITY_CNT, s_prioSel);
			return 0;
		}
		else if (key == KEY_PREV)
		{
			s_prioSel = (s_prioSel == 0) ? PRIORITY_CNT - 1 : s_prioSel - 1;
			strcpy((char*)s_txtBuf, g_strings[g_language][STRING_PRIORITY]);
			DrawOptionPage((char*)s_txtBuf, s_priorityStrs, PRIORITY_CNT, s_prioSel);
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			/* 根据选择调整优先级 */
			uint8_t l = s_curLayerIdx;
			switch (s_prioSel)
			{
			case 0: /* 上移 */
				if (s_layerPriority[l] < MAX_LAYERS) s_layerPriority[l]++;
				break;
			case 1: /* 下移 */
				if (s_layerPriority[l] > 1) s_layerPriority[l]--;
				break;
			case 2: /* 置顶 */
				s_layerPriority[l] = MAX_LAYERS;
				break;
			case 3: /* 置底 */
				s_layerPriority[l] = 1;
				break;
			}
			s_prioSel = 0;
			s_layerPage = LAYER_PAGE_PROPERTIES;
			GUI_DrawLayerWindow();
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_prioSel = 0;
			s_layerPage = LAYER_PAGE_PROPERTIES;
			GUI_DrawLayerWindow();
			return 0;
		}
		return 0;
	}

	/* ---- 输入源选择 ---- */
	if (s_layerPage == LAYER_PAGE_INPUT_SRC)
	{
		if (key == KEY_NEXT)
		{
			MoveCursor(1);
			return 0;
		}
		else if (key == KEY_PREV)
		{
			MoveCursor(-1);
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			s_layerPage = LAYER_PAGE_PROPERTIES;
			GUI_DrawLayerWindow();
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_layerPage = LAYER_PAGE_PROPERTIES;
			GUI_DrawLayerWindow();
			return 0;
		}
		return 0;
	}

	/* ---- 图层序号选择 ---- */
	if (s_layerPage == LAYER_PAGE_LAYER_IDX)
	{
		if (key == KEY_NEXT)
		{
			MoveCursor(1);
			return 0;
		}
		else if (key == KEY_PREV)
		{
			MoveCursor(-1);
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			s_layerPage = LAYER_PAGE_PROPERTIES;
			GUI_DrawLayerWindow();
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_layerPage = LAYER_PAGE_PROPERTIES;
			GUI_DrawLayerWindow();
			return 0;
		}
		return 0;
	}

	/* ---- 图层属性页面 ---- */
	if (s_layerPage == LAYER_PAGE_PROPERTIES)
	{
		if (key == KEY_NEXT)
		{
			MoveCursor(1);
			return 0;
		}
		else if (key == KEY_PREV)
		{
			MoveCursor(-1);
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			uint8_t l = s_curLayerIdx;
			switch (s_layerPropIdx)
			{
			case 0: /* 图层序号 */
				s_layerPage = LAYER_PAGE_LAYER_IDX;
				s_listScrollOff = 0;
				break;
			case 1: /* 状态 */
				s_layerState[l] = !s_layerState[l];
				break;
			case 2: /* 输入源 */
				s_layerPage = LAYER_PAGE_INPUT_SRC;
				break;
			case 3: /* 缩放模式 */
				s_layerPage = LAYER_PAGE_SCALE_MODE;
				break;
			case 4: /* 水平宽度 */
				startEditNum(s_layerHWidth[l], 64, 131070, 64);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			case 5: /* 垂直高度 */
				startEditNum(s_layerVHeight[l], 64, 131070, 64);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			case 6: /* 水平起始 */
				startEditNum(s_layerHStart[l], -250000, 248080, 1);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			case 7: /* 垂直起始 */
				startEditNum(s_layerVStart[l], -250000, 248080, 1);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			case 8: /* 优先级 */
				s_layerPage = LAYER_PAGE_PRIORITY;
				break;
			case 9: /* 输入截取 */
				s_layerCropState[l] = !s_layerCropState[l];
				if (s_layerCropState[l]) s_layer3D[l] = 0; /* 输入截取和3D互斥 */
				break;
			case 10: /* 3D */
				s_layer3D[l] = !s_layer3D[l];
				if (s_layer3D[l]) s_layerCropState[l] = 0;
				break;
			}
			GUI_DrawLayerWindow();
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_layerPage = LAYER_PAGE_MAIN;
			GUI_DrawLayerWindow();
			return 0;
		}
		return 0;
	}

	/* ---- 输入截取页面 ---- */
	if (s_layerPage == LAYER_PAGE_CROP)
	{
		if (key == KEY_NEXT)
		{
			MoveCursor(1);
			return 0;
		}
		else if (key == KEY_PREV)
		{
			MoveCursor(-1);
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			uint8_t l = s_curLayerIdx;
			switch (s_cropMenuIdx)
			{
			case 0: /* 状态 */
				s_layerCropState[l] = !s_layerCropState[l];
				break;
			case 1: /* 水平宽度 */
				startEditNum(s_layerCropW[l], 1, 131070, 1);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			case 2: /* 垂直高度 */
				startEditNum(s_layerCropH[l], 1, 131070, 1);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			case 3: /* 水平起始 */
				startEditNum(s_layerCropX[l], 0, 131070, 1);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			case 4: /* 垂直起始 */
				startEditNum(s_layerCropY[l], 0, 131070, 1);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			}
			GUI_DrawLayerWindow();
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_layerPage = LAYER_PAGE_MAIN;
			GUI_DrawLayerWindow();
			return 0;
		}
		return 0;
	}

	/* ---- OSD设置页面 ---- */
	if (s_layerPage == LAYER_PAGE_OSD)
	{
		if (key == KEY_NEXT)
		{
			MoveCursor(1);
			return 0;
		}
		else if (key == KEY_PREV)
		{
			MoveCursor(-1);
			return 0;
		}
		else if (key == KEY_CONFIRM)
		{
			switch (s_osdMenuIdx)
			{
			case 0: /* 状态 */
				s_osdState = !s_osdState;
				break;
			case 1: /* OSD类型 */
				s_osdType = !s_osdType; /* 0=文字, 1=图片 */
				break;
			case 2: /* 水平起始 */
				startEditNum(s_osdX, 0, 131070, 1);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			case 3: /* 垂直起始 */
				startEditNum(s_osdY, 0, 131070, 1);
				s_layerPage = LAYER_PAGE_EDIT_NUM;
				break;
			}
			GUI_DrawLayerWindow();
			return 0;
		}
		else if (key == KEY_CANCEL)
		{
			s_layerPage = LAYER_PAGE_MAIN;
			GUI_DrawLayerWindow();
			return 0;
		}
		return 0;
	}

	/* ---- 图层设置主页面 ---- */
	if (key == KEY_NEXT)
	{
		MoveCursor(1);
	}
	else if (key == KEY_PREV)
	{
		MoveCursor(-1);
	}
	else if (key == KEY_CONFIRM)
	{
		switch (s_layerMenuIdx)
		{
		case 0: /* 图层属性 */
			s_layerPage = LAYER_PAGE_PROPERTIES;
			s_layerPropIdx = 0;
			s_listScrollOff = 0;
			break;
		case 1: /* 输入截取 */
			s_layerPage = LAYER_PAGE_CROP;
			s_cropMenuIdx = 0;
			break;
		case 2: /* OSD设置 */
			s_layerPage = LAYER_PAGE_OSD;
			s_osdMenuIdx = 0;
			break;
		case 3: /* 关闭全部 */
			for (int i = 0; i < MAX_LAYERS; i++)
				s_layerState[i] = 0;
			strcpy((char*)s_txtBuf, g_strings[g_language][STRING_CLOSE_ALL]);
			DrawConfirmDialog((char*)s_txtBuf);
			Delay_ms(800);
			break;
		}
		GUI_DrawLayerWindow();
	}
	else if (key == KEY_CANCEL)
	{
		return 0xFF; /* 返回上级菜单 */
	}

	return 0;
}

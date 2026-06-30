
#include "stm32f0xx_hal.h"
#include "string.h"
#include "matrix_gui.h"
#include "image16.h"
#include "menu_window.h"
#include "strings.h"


volatile uint8_t g_hostIp[16];
volatile uint8_t g_curAudioPort = 0;   // 系统音频输出的音频源（对应input端口号
volatile uint8_t g_outputSource[24]   // 每个output正在显示的input序号
		= {1, 2, 1,3,5,1,1,3,4,5,7,8,6,4,1,3,6, 5, 4};
volatile uint8_t g_modalFlag[2];  			// 16个场景是否使用的标志，每个bit对应一个场景
volatile uint8_t g_inputFlag;					// 8个输入端口是否有信号，每个bit对应一个端口
volatile uint8_t g_language;
volatile uint8_t g_isInitEnd = 0;
volatile uint8_t g_deviceVer[16];
volatile uint8_t g_isBackLightOn;
volatile uint8_t g_isKeyLocked = 0;
volatile uint8_t g_inputCnt = 8;
volatile uint8_t g_outputCnt = 24;

uint8_t s_txtBuf[128];
uint8_t s_curPageType;

void GUI_Init()
{
	Lcd_Init();
	LCD_LED_SET;//通过IO控制背光亮
	g_isBackLightOn = 1;
	
	strcpy((char*)g_hostIp, "192.168.1.220");
	strcpy((char*)g_deviceVer, "MAT08-24");
	g_modalFlag[0] = 0x36;
	g_modalFlag[1] = 0x47;
	g_inputFlag = 0x37;
	g_language = 1;
	
	// GUI_DrawWaitWindow();  // 去除"正在启动...请稍候"显示
}

void GUI_DrawLogo() 
{
	//GUI_DrawImage((uint8_t*)logo, 2, 3, 24, 16, BLUE);
}

void GUI_DrawSpeaker()
{
	GUI_DrawImage((uint8_t*)speaker, X_MAX_PIXEL - 32, STATUS_Y+2, 10, 16, BLUE);
}

void GUI_DrawAudioPort()
{
	if(g_curAudioPort != 0)
	{
		sprintf((char*)s_txtBuf, "%d", g_curAudioPort);
		Gui_DrawFont_GBK16(X_MAX_PIXEL - 14,STATUS_Y+2, WHITE, BLUE2, s_txtBuf);
	}
	else
	{
		strcpy((char*) s_txtBuf, "X");
		Gui_DrawFont_GBK16(X_MAX_PIXEL - 14,STATUS_Y+2, RED, BLUE2, s_txtBuf);
	}
}

void GUI_DrawStatusBar()
{
	Gui_DrawFrame(0, STATUS_Y, X_MAX_PIXEL, Y_MAX_PIXEL, BLUE2, 0xFF);
	Gui_DrawFont_GBK16(2,STATUS_Y+2, WHITE, WHITE, (uint8_t*)g_hostIp);
	
	GUI_DrawSpeaker();
	GUI_DrawAudioPort();
	
	/* 前面板锁定/解锁图标 - 始终显示 */
	if(g_isKeyLocked)
	{
		GUI_DrawImage((uint8_t*)lock_icon, 2, 4, 20, 20, BLUE2);
	}
	else
	{
		GUI_DrawImage((uint8_t*)unlock_icon, 2, 4, 20, 20, BLUE2);
	}
}

void GUI_DrawOneInput(int idx)
{
	if((g_inputFlag & (1<<idx)) > 0)
	{
		GUI_DrawImage((uint8_t*)redball, X_MAX_PIXEL - 12*(8-idx), (TITLE_H-10)/2, 10, 10, BLUE);
	}
	else
	{
		GUI_DrawImage((uint8_t*)grayball, X_MAX_PIXEL - 12*(8-idx), (TITLE_H-10)/2, 10, 10, BLUE);
	}
}

void GUI_DrawInputFlag()
{
	for(int i = 0; i < g_inputCnt; i++)
	{
		GUI_DrawOneInput(i);
	}
}

void GUI_DrawTitleBar()
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL, BLUE2, 0xFF);
	// todo: draw logo
	GUI_DrawLogo();
	// todo: draw input status
	GUI_DrawInputFlag();

	/* 前面板锁定/解锁图标 - 标题栏左上角(始终显示) */
	if(g_isKeyLocked)
	{
		GUI_DrawImage((uint8_t*)lock_icon, 2, 4, 20, 20, BLUE2);
	}
	else
	{
		GUI_DrawImage((uint8_t*)unlock_icon, 2, 4, 20, 20, BLUE2);
	}
}

// 输入参数是从1开始的数字
void GUI_DrawOneOutput(int inNo, int outNo)
{
	inNo--;
	outNo--;
	
	int byte = outNo>>3;
	int bit = outNo&0x7;
	int x = bit * PORT_W;
	int y = byte * PORT_H + PORT_PANE_Y;
	int numW = (outNo >= 10)?10:5;
	int xoff = (PORT_W - numW)/2;
	int yoff = (PORT_H-10)/2;
	
	sprintf((char*)s_txtBuf, "%d", outNo+1);
	if(inNo >= 0 && g_outputSource[outNo] == (inNo+1))
	{
		Gui_DrawFrame(x+2, y+2, x+PORT_W-2, y+PORT_H-2, GREEN, 2);
		Gui_DrawNum5x10(x+xoff, y+yoff, BLACK, BLACK, s_txtBuf);
	}
	else
	{
		Gui_DrawFrame(x+2, y+2, x+PORT_W-2, y+PORT_H-2, GRAY2, 2);
		Gui_DrawNum5x10(x+xoff, y+yoff, WHITE, WHITE, s_txtBuf);
	}
}

void GUI_DrawOutputPane(int inputNo)
{
	// todo: 这里需要根据型号，画不同数量的输出端口
	for(int i = 0; i < g_outputCnt; i++)
	{
		GUI_DrawOneOutput(inputNo, i+1);
	}
}

// modNo 是从1开始的数字
void GUI_DrawOneModal(int modNo)
{
	modNo--;
	
	int byte = modNo>>3;
	int bit = modNo&7;
	
	int x = bit * MODAL_W;
	int y = byte * MODAL_H + MODAL_PANE_Y;
	
	int numW = (modNo >= 10)?10:5;
	int xoff = (MODAL_W - numW)/2;
	int yoff = (MODAL_H-10)/2;
	sprintf((char*)s_txtBuf, "%d", modNo+1);
	
	if(g_modalFlag[byte] & (1<<bit))
	{
		Gui_DrawFrame(x+2, y+2, x+MODAL_W-2, y+MODAL_H-2, GREEN, 2);
		Gui_DrawNum5x10(x+xoff, y+yoff, BLACK, BLACK, s_txtBuf);
	}
	else
	{
		Gui_DrawFrame(x+2, y+2, x+MODAL_W-2, y+MODAL_H-2, GRAY2, 2);
		Gui_DrawNum5x10(x+xoff, y+yoff, WHITE, WHITE, s_txtBuf);
	}
}

void GUI_DrawModalPane()
{
	for(int i = 0; i < 16; i++)
	{
		GUI_DrawOneModal(i+1);
	}
}

void GUI_DrawInputArea(int input)
{
	if(input == -1)
	{
		Gui_DrawFrame(0, TITLE_H, INPUT_W, TITLE_H+FUNC_PANE_H, GRAY1, 2);
		return;
	}
	
	Gui_DrawFrame(0, TITLE_H, INPUT_W, TITLE_H+FUNC_PANE_H, BLUE, 2);
	
	int numW = (input >= 10)?25:12;
	int xoff = (INPUT_W - numW)/2;
	int yoff = (FUNC_PANE_H-24)/2;
	
	sprintf((char*)s_txtBuf, "%d", input);
	Gui_DrawAsiic12x24(xoff,TITLE_H+yoff+2, WHITE, WHITE, s_txtBuf);
}

void GUI_DrawFuncArea(int func)
{
	if(func == FP_NONE)
	{
		Gui_DrawFrame(INPUT_W, TITLE_H, INPUT_W+FUNC_W, TITLE_H+FUNC_PANE_H, GRAY1, 2);
		return;
	}
	
	Gui_DrawFrame(INPUT_W, TITLE_H, INPUT_W+FUNC_W, TITLE_H+FUNC_PANE_H, YELLOW, 2);
	
	int strW = strlen(g_strings[g_language][STRING_AV+func-1])*8;
	int xoff = (FUNC_W - strW)/2;
	int yoff = (FUNC_PANE_H-16)/2;

	Gui_DrawFont_GBK16(INPUT_W+xoff,TITLE_H+yoff, BLACK, BLACK, (uint8_t*)g_strings[g_language][STRING_AV+func-1]);
}

void GUI_DrawOutputArea(int output)
{
	if(output == 0)
	{
		Gui_DrawFrame(INPUT_W+FUNC_W, TITLE_H, X_MAX_PIXEL, TITLE_H+FUNC_PANE_H, GRAY1, 2);
		return;
	}
	
	Gui_DrawFrame(INPUT_W+FUNC_W, TITLE_H, X_MAX_PIXEL, TITLE_H+FUNC_PANE_H, BLUE, 2);
	
	int numW = (output >= 10)?25:12;
	int xoff = (INPUT_W - numW)/2;
	int yoff = (FUNC_PANE_H-24)/2;
	
	sprintf((char*)s_txtBuf, "%d", output);
	Gui_DrawAsiic12x24(INPUT_W+FUNC_W+xoff,TITLE_H+yoff+2, WHITE, WHITE, s_txtBuf);
}

void GUI_DrawFuncPane(int input, int func, int output)
{
	GUI_DrawInputArea(input);
	GUI_DrawFuncArea(func);
	GUI_DrawOutputArea(output);
}



void GUI_DrawWelcomPage()
{
	Gui_DrawFrame(0, TITLE_H, X_MAX_PIXEL, Y_MAX_PIXEL-STATUS_H, BLUE, 3);
	
	strcpy((char*)s_txtBuf, g_strings[g_language][STRING_WELCOM]);
	strcat((char*)s_txtBuf, (char*)g_deviceVer);
	Gui_DrawFont_GBK16(5,TITLE_H+16, YELLOW, YELLOW, s_txtBuf);
	s_curPageType = PT_WELCOME;
}

void GUI_DrawWaitWindow()
{
	Gui_DrawFrame(0, 0, X_MAX_PIXEL, Y_MAX_PIXEL+1, BLUE, 0xFF);

	Gui_DrawFont_GBK16(25,40, YELLOW, YELLOW, (uint8_t*)g_strings[g_language][STRING_WAIT]);
}

void GUI_DrawWelcomWindow()
{
	GUI_DrawTitleBar();
	GUI_DrawStatusBar();
	GUI_DrawWelcomPage();

}

void GUI_DrawSwitchPage(int input, int fp)
{
	if(s_curPageType != PT_SWITCH)
	{
		Gui_DrawFrame(0, TITLE_H, X_MAX_PIXEL, Y_MAX_PIXEL-STATUS_H, BLUE, 3);
	}
	
	GUI_DrawFuncPane(input, fp, 0);
	GUI_DrawOutputPane(input);
	s_curPageType = PT_SWITCH;
}

void GUI_DrawModalPage(int fp)
{
	if(s_curPageType != PT_MODAL)
	{
		Gui_DrawFrame(0, TITLE_H, X_MAX_PIXEL, Y_MAX_PIXEL-STATUS_H, BLUE, 3);
	}
	
	GUI_DrawFuncPane(0, fp, 0);
	GUI_DrawModalPane();
	s_curPageType = PT_MODAL;
}

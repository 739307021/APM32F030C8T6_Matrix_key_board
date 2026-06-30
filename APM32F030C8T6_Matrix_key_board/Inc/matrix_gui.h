#include "stm32f0xx_hal.h"
#include "LCD_Config.h"
#include "Lcd_Driver.h"
#include "GUI.h"

#if !defined __MATRIX_GUI_H__
#define __MATRIX_GUI_H__


// �������߶�
#define TITLE_H		24

// ������λ�ü��߶ȶ���
#define FUNC_PANE_H		(Y_MAX_PIXEL - TITLE_H - STATUS_H - (PORT_H*3))
#define FUNC_PANE_Y  	TITLE_H
// ��������������Ŀ��ȶ���
#define INPUT_W				45
#define OUTPU_W				45
#define FUNC_W				(X_MAX_PIXEL-INPUT_W-OUTPU_W)

// ����˿�����λ�úͿ��߶��壬�����ʾ3�У�ÿ��8������˿�
#define PORT_W 				(X_MAX_PIXEL/8)
#define PORT_H 				16
#define PORT_PANE_Y		(TITLE_H+FUNC_PANE_H)

// ��������λ�úͿ��߶��壬����Ŀ������˿����غϣ������ʾ���У�ÿ��8������
#define MODAL_H				24
#define MODAL_W 			(X_MAX_PIXEL/8)
#define MODAL_PANE_Y	PORT_PANE_Y

// ״̬��λ�ú͸߶�
#define STATUS_H			20
#define STATUS_Y 			(Y_MAX_PIXEL-STATUS_H)

typedef enum
{
	PT_WELCOME = 0,
	PT_SWITCH,
	PT_MODAL,
	PT_MENU,
	PT_SET_IP,
	PT_SET_LANG,
	PT_SET_AUTO_LOCK,
	PT_LAYER_SET,
	PT_SCENE_SET,
	
}PAGE_TYPE;


typedef enum
{
	FP_NONE = 0,
	FP_AV,
	FP_AUDIO,
	FP_SAVE,
	FP_RECALL,
	FP_ALL,
	FP_P2P,
	
}FUNC_TYPE;

extern volatile uint8_t g_inputFlag;
extern volatile uint8_t g_curAudioPort;
extern volatile uint8_t g_modalFlag[2];
extern volatile uint8_t g_outputSource[24];
extern volatile uint8_t g_hostIp[];
extern volatile uint8_t g_isInitEnd;
extern volatile uint8_t g_language;
extern volatile uint8_t g_deviceVer[16];
extern volatile uint8_t g_isBackLightOn;
extern volatile uint8_t g_isKeyLocked;
extern volatile uint8_t g_inputCnt;
extern volatile uint8_t g_outputCnt;

extern uint8_t s_txtBuf[128];
extern uint8_t s_curPageType;

void GUI_Init();
void GUI_DrawInputFlag();
void GUI_DrawOneInput(int idx);
void GUI_DrawAudioPort();
void GUI_DrawStatusBar();
void GUI_DrawTitleBar();
void GUI_DrawOneOutput(int inNo, int outNo);
void GUI_DrawOutputPane(int inputNo);
void GUI_DrawOneModal(int modNo);
void GUI_DrawModalPane();
void GUI_DrawInputArea(int input);
void GUI_DrawFuncArea(int func);
void GUI_DrawOutputArea(int output);
void GUI_DrawFuncPane(int input, int func, int output);
void GUI_DrawSwitchPage(int input, int fp);
void GUI_DrawWelcomPage();
void GUI_DrawModalPage(int fp);
void GUI_DrawWaitWindow();
void GUI_DrawWelcomWindow();
void GUI_DrawLogo();


#endif

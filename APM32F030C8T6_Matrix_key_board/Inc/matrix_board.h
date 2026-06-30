/**
 * matrix_board.h - 矩阵键盘板级抽象层
 *
 * 18个按键, 矩阵布局 (5行 x 4列, R4仅C0/C1有效):
 *
 *   R0: {1,     2,     3,     4}
 *   R1: {5,     6,     7,     8}
 *   R2: {9,     L2,    L3,    MENU}
 *   R3: {0,     L5,    FULL,  SHORTCUT}
 *   R4: {CANCEL, CONFIRM, --, --}
 *
 * R4 C0 = 菜单返回键 (CANCEL)
 * R4 C1 = 菜单确认键 (CONFIRM)
 */

#ifndef __MATRIX_BOARD_H
#define __MATRIX_BOARD_H

typedef enum
{
    KEY_0 = 0,
    KEY_1,
    KEY_2,
    KEY_3,
    KEY_4,
    KEY_5,
    KEY_6,
    KEY_7,
    KEY_8,
    KEY_9,

    KEY_AV,
    KEY_AUDIO,
    KEY_P2P,
    KEY_ALL,
    KEY_RECALL,
    KEY_SAVE,

    KEY_PRESET,
    KEY_NEXT,
    KEY_PREV,
    KEY_CANCEL,
    KEY_CONFIRM,

	/* 新增功能键 */
	KEY_Layer2,
	KEY_Layer3,
	KEY_Layer5,
	KEY_Fullscreen,
	KEY_Shortcut,

	KEY_COUNT,

} KEY_NAME;

/* 按键矩阵索引 (0~17) -> KEY_NAME 映射表 */
static const int keyIndexToKeyName[18] = {
	KEY_1,          // Index 0  (R0,C0)
	KEY_2,          // Index 1  (R0,C1)
	KEY_3,          // Index 2  (R0,C2)
	KEY_4,          // Index 3  (R0,C3)
	KEY_5,          // Index 4  (R1,C0)
	KEY_6,          // Index 5  (R1,C1)
	KEY_7,          // Index 6  (R1,C2)
	KEY_8,          // Index 7  (R1,C3)
	KEY_9,          // Index 8  (R2,C0)
	KEY_Layer2,     // Index 9  (R2,C1)
	KEY_Layer3,     // Index 10 (R2,C2)
	KEY_PRESET,     // Index 11 (R2,C3)
	KEY_0,          // Index 12 (R3,C0)
	KEY_Layer5,     // Index 13 (R3,C1)
	KEY_Fullscreen, // Index 14 (R3,C2)
	KEY_Shortcut,   // Index 15 (R3,C3)
	KEY_CANCEL,     // Index 16 (R4,C0) - 菜单返回键
	KEY_CONFIRM,    // Index 17 (R4,C1) - 菜单确认键
};

extern int getKeyInput(void);
extern void beep(int timeInMs, int loopCnt);
extern const int keyIndexToKeyName[];

#endif /* __MATRIX_BOARD_H */

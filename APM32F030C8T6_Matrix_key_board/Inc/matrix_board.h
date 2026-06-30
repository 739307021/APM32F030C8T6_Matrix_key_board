/**
 * matrix_board.h - 矩阵键盘板级抽象层
 *
 * 18个按键, 矩阵布局 (5行 x 4列, R4仅C0/C1有效):
 *
 *   R0: {SAVE,  1,  2,  3}
 *   R1: {4,     5,  6,  7}
 *   R2: {8,     9,  0, MENU}
 *   R3: {AV, AUDIO, P2P, ALL}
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

	KEY_MENU,
	KEY_NEXT,
	KEY_PREV,
	KEY_CANCEL,
	KEY_CONFIRM,

	KEY_COUNT,

} KEY_NAME;

/* 按键矩阵索引 (0~17) -> KEY_NAME 映射表 */
static const int keyIndexToKeyName[18] = {
	KEY_SAVE,      // Index 0  (R0,C0)
	KEY_1,         // Index 1  (R0,C1)
	KEY_2,         // Index 2  (R0,C2)
	KEY_3,         // Index 3  (R0,C3)
	KEY_4,         // Index 4  (R1,C0)
	KEY_5,         // Index 5  (R1,C1)
	KEY_6,         // Index 6  (R1,C2)
	KEY_7,         // Index 7  (R1,C3)
	KEY_8,         // Index 8  (R2,C0)
	KEY_9,         // Index 9  (R2,C1)
	KEY_0,         // Index 10 (R2,C2)
	KEY_MENU,      // Index 11 (R2,C3)
	KEY_AV,        // Index 12 (R3,C0)
	KEY_AUDIO,     // Index 13 (R3,C1)
	KEY_P2P,       // Index 14 (R3,C2)
	KEY_ALL,       // Index 15 (R3,C3)
	KEY_CANCEL,    // Index 16 (R4,C0) - 菜单返回键
	KEY_CONFIRM,   // Index 17 (R4,C1) - 菜单确认键
};

extern int getKeyInput(void);
extern void beep(int timeInMs, int loopCnt);
extern const int keyIndexToKeyName[];

#endif /* __MATRIX_BOARD_H */

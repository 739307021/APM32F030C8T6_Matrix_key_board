/**
 * keypad.h - 按键矩阵扫描 (5行 x 4列, 共18键)
 *
 * 行驱动 (Output Push-Pull):
 *   R0: PB3, R1: PA15, R2: PA12, R3: PA11, R4: PA8
 *
 * 列读取 (Input Pull-up):
 *   C0: PB7, C1: PB6, C2: PB5, C3: PB4
 *
 * 布局:
 *   R0: { 0,  1,  2,  3}
 *   R1: { 4,  5,  6,  7}
 *   R2: { 8,  9, 10, 11}
 *   R3: {12, 13, 14, 15}
 *   R4: {16, 17, -1, -1}    (R4 C1=index 17 为确认键)
 */

#ifndef __KEYPAD_H
#define __KEYPAD_H

#include "main.h"

#define KEYPAD_ROWS  5
#define KEYPAD_COLS  4
#define KEYPAD_KEYS  18

void Keypad_Init(void);
void Keypad_Task(void);

/* 获取当前按下的按键索引 (0~17), 无按键返回 -1 */
int Keypad_GetKey(void);

/* 获取并清除长按取消键(CANCEL单独3s)触发标志, 1=已触发 */
int Keypad_GetLockHold(void);

/* 蜂鸣器非阻塞任务 */
void Beep_Task(void);

#endif /* __KEYPAD_H */

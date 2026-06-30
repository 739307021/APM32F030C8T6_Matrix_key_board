/**
 * matrix_board.c - 矩阵键盘板级实现
 */

#include "matrix_board.h"
#include "main.h"
#include "delay.h"
#include "keypad.h"

/**
 * beep - 阻塞式蜂鸣器 (PB10), 短促提示音
 */
void beep(int timeInMs, int loopCnt)
{
	while (loopCnt > 0)
	{
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_SET);
		Delay_ms(timeInMs);
		HAL_GPIO_WritePin(GPIOB, GPIO_PIN_10, GPIO_PIN_RESET);
		loopCnt--;

		if (loopCnt > 0)
			Delay_ms(80);
	}
}

/**
 * getKeyInput - 获取按键输入
 * 通过 Keypad_GetKey() 获取矩阵扫描的按键索引 (0~17),
 * 然后通过 keyIndexToKeyName[] 映射表转换为 KEY_NAME 枚举值.
 * 返回 KEY_NAME 值, 无按键返回 -1.
 */
int getKeyInput(void)
{
	int rawIndex = Keypad_GetKey();
	if (rawIndex < 0 || rawIndex >= 18)
		return -1;

	int key = keyIndexToKeyName[rawIndex];
	printf("----key down: raw=%d, key=%d, tick:%ld\n", rawIndex, key, HAL_GetTick());
	return key;
}

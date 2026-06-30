/**
 * keypad.c - 按键矩阵扫描 (5行x4列) + 蜂鸣器控制 + LED 联动
 *
 * 行驱动引脚 (Output Push-Pull):
 *   R0: PB3, R1: PA15, R2: PA12, R3: PA11, R4: PA8
 *
 * 列读取引脚 (Input with Pull-up):
 *   C0: PB7, C1: PB6, C2: PB5, C3: PB4
 *
 * 蜂鸣器: PB10 (高电平有效)
 * 旋钮: PB14(A) / PB12(B)
 */

#include "keypad.h"
#include "delay.h"
#include "tca9535.h"
#include "encoder.h"

/* 前面板按键锁定标志 (定义在 matrix_gui.c) */
extern volatile uint8_t g_isKeyLocked;

/* ---- 蜂鸣器 (PB10) ---- */
#define BEEP_PORT  GPIOB
#define BEEP_PIN   GPIO_PIN_10
#define BEEP_ON()  HAL_GPIO_WritePin(BEEP_PORT, BEEP_PIN, GPIO_PIN_SET)
#define BEEP_OFF() HAL_GPIO_WritePin(BEEP_PORT, BEEP_PIN, GPIO_PIN_RESET)

/* ---- 行/列 GPIO 定义 ---- */
static const GPIO_TypeDef* keypadRowPort[KEYPAD_ROWS] = {GPIOB, GPIOA, GPIOA, GPIOA, GPIOA};
static const uint16_t      keypadRowPin[KEYPAD_ROWS]  = {
    GPIO_PIN_3,  GPIO_PIN_15, GPIO_PIN_12, GPIO_PIN_11, GPIO_PIN_8
};
static const GPIO_TypeDef* keypadColPort[KEYPAD_COLS] = {GPIOB, GPIOB, GPIOB, GPIOB};
static const uint16_t      keypadColPin[KEYPAD_COLS]  = {
    GPIO_PIN_7, GPIO_PIN_6, GPIO_PIN_5, GPIO_PIN_4
};

/* 按键矩阵映射: keypadIndexMap[row][col] -> keyIndex (0~17) */
static const int keypadIndexMap[KEYPAD_ROWS][KEYPAD_COLS] = {
    { 0,  1,  2,  3},
    { 4,  5,  6,  7},
    { 8,  9, 10, 11},
    {12, 13, 14, 15},
    {16, 17, -1, -1}
};

/* 按键状态 */
static volatile uint8_t keyRawPrev[KEYPAD_KEYS];
static volatile uint8_t keyDebounce[KEYPAD_KEYS];
static volatile int     keyDownIndex = -1;

/* 长按取消键检测: CANCEL(index 16) 单独按住 >= 3秒 用于锁定/解锁 */
#define LOCK_HOLD_MS  3000  /* 3秒 */
static volatile uint32_t lockHoldStartMs = 0;
static volatile uint8_t  lockHoldTriggered = 0;   /* 达到3秒立即触发 */
static volatile uint8_t  lockHoldWaitRelease = 0; /* 触发后等待释放 */

/* 蜂鸣器非阻塞控制 */
static volatile uint32_t beep_off_ms = 0;

static void Beep_Pulse(uint32_t ms)
{
    BEEP_ON();
    beep_off_ms = HAL_GetTick() + ms;
}

void Beep_Task(void)
{
    if (beep_off_ms && HAL_GetTick() >= beep_off_ms)
    {
        BEEP_OFF();
        beep_off_ms = 0;
    }
}

void Keypad_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* 配置行引脚为推挽输出，初始高电平 */
    for (int i = 0; i < KEYPAD_ROWS; i++)
    {
        GPIO_InitStruct.Pin   = keypadRowPin[i];
        GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
        GPIO_InitStruct.Pull  = GPIO_NOPULL;
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init((GPIO_TypeDef*)keypadRowPort[i], &GPIO_InitStruct);
        HAL_GPIO_WritePin((GPIO_TypeDef*)keypadRowPort[i], keypadRowPin[i], GPIO_PIN_SET);
    }

    /* 配置列引脚为上拉输入 */
    GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull  = GPIO_PULLUP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    for (int i = 0; i < KEYPAD_COLS; i++)
    {
        GPIO_InitStruct.Pin = keypadColPin[i];
        HAL_GPIO_Init((GPIO_TypeDef*)keypadColPort[i], &GPIO_InitStruct);
    }

    /* 蜂鸣器引脚 (PB10) 初始化为推挽输出 */
    GPIO_InitStruct.Pin   = BEEP_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(BEEP_PORT, &GPIO_InitStruct);
    BEEP_OFF();
}

void Keypad_Task(void)
{
    /* 锁定旋钮读取，避免行驱动干扰 PB 引脚 */
    encoder_locked = 1;

    for (int row = 0; row < KEYPAD_ROWS; row++)
    {
        /* 所有行置高 */
        for (int r = 0; r < KEYPAD_ROWS; r++)
        {
            HAL_GPIO_WritePin((GPIO_TypeDef*)keypadRowPort[r], keypadRowPin[r], GPIO_PIN_SET);
        }

        /* 当前行置低 */
        HAL_GPIO_WritePin((GPIO_TypeDef*)keypadRowPort[row], keypadRowPin[row], GPIO_PIN_RESET);

        /* 延时等待 GPIO 稳定 */
        Delay_us(200);

        for (int col = 0; col < KEYPAD_COLS; col++)
        {
            int keyIndex = keypadIndexMap[row][col];
            if (keyIndex < 0) continue;

            uint8_t pressed = (HAL_GPIO_ReadPin((GPIO_TypeDef*)keypadColPort[col],
                                                 keypadColPin[col]) == GPIO_PIN_RESET);

            /* 消抖 */
            if (pressed)
            {
                if (keyDebounce[keyIndex] < 3)
                    keyDebounce[keyIndex]++;
            }
            else
            {
                if (keyDebounce[keyIndex] > 0)
                    keyDebounce[keyIndex]--;
            }

            /* 按下沿检测: 亮灯 + 蜂鸣 */
            if (keyDebounce[keyIndex] >= 2 && !keyRawPrev[keyIndex])
            {
                keyRawPrev[keyIndex] = 1;

                /* 锁定状态下仅 CANCEL(16)/CONFIRM(17) 亮灯, 其他键不亮 */
                if (!g_isKeyLocked || keyIndex == 16 || keyIndex == 17)
                {
                    TCA9535_SetLED(keyIndex, 1);
                }

                /* 蜂鸣器响一声 */
                Beep_Pulse(30);
            }

            /* 释放沿检测: 释放时才上报按键事件 */
            if (keyRawPrev[keyIndex] && keyDebounce[keyIndex] == 0)
            {
                keyRawPrev[keyIndex] = 0;
                keyDownIndex = keyIndex;   /* 释放时才记录，支持组合键 */

                /* 锁定状态下仅 CANCEL(16)/CONFIRM(17) 灭灯, 其他键不操作LED */
                if (!g_isKeyLocked || keyIndex == 16 || keyIndex == 17)
                {
                    TCA9535_SetLED(keyIndex, 0);
                }
            }
        }
    }

	/* 扫描结束，所有行恢复高电平 */
	for (int r = 0; r < KEYPAD_ROWS; r++)
	{
		HAL_GPIO_WritePin((GPIO_TypeDef*)keypadRowPort[r], keypadRowPin[r], GPIO_PIN_SET);
	}

	/* 长按取消键检测: CANCEL(index 16) 单独按住 >= 3秒立即触发，触发后等待释放才允许下次计时 */
	if (keyRawPrev[16] && !keyRawPrev[17])
	{
		if (!lockHoldWaitRelease)
		{
			if (lockHoldStartMs == 0)
			{
				lockHoldStartMs = HAL_GetTick();
				lockHoldTriggered = 0;
			}
			else if (!lockHoldTriggered && (HAL_GetTick() - lockHoldStartMs >= LOCK_HOLD_MS))
			{
				lockHoldTriggered = 1;
				lockHoldWaitRelease = 1;   /* 触发后必须等释放 */
			}
		}
	}
	else
	{
		lockHoldStartMs = 0;
		lockHoldWaitRelease = 0;   /* 释放后允许下次计时 */
	}
	
	/* 解锁旋钮读取 */
	encoder_locked = 0;
}

int Keypad_GetKey(void)
{
	int key = keyDownIndex;
	keyDownIndex = -1;
	return key;
}

/* 获取并清除长按取消键触发标志 */
int Keypad_GetLockHold(void)
{
	int triggered = lockHoldTriggered;
	lockHoldTriggered = 0;
	return triggered;
}

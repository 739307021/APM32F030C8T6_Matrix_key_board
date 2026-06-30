/**
 * encoder.h - EC11 旋钮编码器 (30定位)
 *
 * 管脚:
 *   ENC_A: PB14 (Input + Pull-up)
 *   ENC_B: PB12 (Input + Pull-up)
 *
 * 30定位 = 每圈30个卡位, 每个卡位产生1个脉冲 (带方向)
 */

#ifndef __ENCODER_H
#define __ENCODER_H

#include "main.h"

/* 锁定时间戳 (由 keypad 模块设置, 防止 GPIOB 干扰) */
extern volatile uint32_t encoder_lock_until;

void Encoder_Init(void);
void Encoder_Task(void);

/* 获取累计位置值 (正=顺时针, 负=逆时针) */
int32_t Encoder_GetValue(void);

/* 获取相对步进值 (上次读取后的变化量, 读取后清零) */
int32_t Encoder_GetDelta(void);

/* 获取归一化位置 (0~29, 对应30个定位) */
int Encoder_GetPosition(void);

/* 确认键回调 (可由按键处理调用) */
void Encoder_Confirm(void);

#endif /* __ENCODER_H */

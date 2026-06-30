/**
 * encoder.c - EC11 旋钮编码器 (30定位)
 *
 * 管脚:
 *   ENC_A: PB14 (Input + Pull-up)
 *   ENC_B: PB12 (Input + Pull-up)
 *
 * EC11 30定位编码器: 每圈30个卡位, 每个卡位产生完整格雷码序列
 * 格雷码状态机 + 消抖算法
 */

#include "encoder.h"
#include "delay.h"
#include <stdio.h>

/* 调试串口打印 (UART1 PA9/PA10 -> 电脑 COM3) */
extern UART_HandleTypeDef huart1;
#define ENC_DBG(fmt, ...) { \
    char _dbg[64]; \
    int _n = snprintf(_dbg, sizeof(_dbg), fmt, ##__VA_ARGS__); \
    HAL_UART_Transmit(&huart1, (uint8_t*)_dbg, _n, 10); \
}

/* 旋钮 GPIO */
#define ENC_A_PORT  GPIOB
#define ENC_A_PIN   GPIO_PIN_14
#define ENC_B_PORT  GPIOB
#define ENC_B_PIN   GPIO_PIN_12

#define ENC_PPR     30  /* 每圈脉冲数 (定位数) */

volatile uint32_t encoder_lock_until = 0;
volatile uint8_t  encoder_locked = 0;  /* 1=按键扫描中, 跳过旋钮读取 */

/* 旋钮状态 */
static volatile int32_t encoder_value    = 0;  /* 累计值 */
static volatile int32_t encoder_delta    = 0;  /* 增量 (上次读取后) */
static uint8_t          encoder_last_state = 0;
static uint32_t         confirm_end_ms     = 0;
static uint8_t          confirm_pending    = 0;

static int Encoder_Poll(void)
{
    static int enc_debounce_state = -1;
    static int enc_quad_count = 0;  /* 累积的正交步数 */
    static int enc_poll_cnt = 0;
    enc_poll_cnt++;

    /* 按键扫描期间跳过读取 (避免行驱动干扰 PB 引脚) */
    if (encoder_locked)
    {
        return 0;
    }

    int a = (HAL_GPIO_ReadPin(ENC_A_PORT, ENC_A_PIN) == GPIO_PIN_SET) ? 2 : 0;
    int b = (HAL_GPIO_ReadPin(ENC_B_PORT, ENC_B_PIN) == GPIO_PIN_SET) ? 1 : 0;
    int state = a | b;

    /* 消抖: 状态不变时跳过, 状态变化时直接确认 */
    if (state == enc_debounce_state)
        return 0;

    enc_debounce_state = state;

    /* 状态确认，处理编码器方向 */
    if (state == encoder_last_state)
        return 0;

    /* 顺时针: 0→2→3→1→0 (硬件 A/B 相序) */
    if ((encoder_last_state == 0 && state == 2) ||
        (encoder_last_state == 2 && state == 3) ||
        (encoder_last_state == 3 && state == 1) ||
        (encoder_last_state == 1 && state == 0))
    {
        enc_quad_count++;
        ENC_DBG("[%d] CW  %d->%d  quad=%d\r\n", enc_poll_cnt, encoder_last_state, state, enc_quad_count);
    }
    /* 逆时针: 0→1→3→2→0 (硬件 A/B 相序) */
    else if ((encoder_last_state == 0 && state == 1) ||
             (encoder_last_state == 1 && state == 3) ||
             (encoder_last_state == 3 && state == 2) ||
             (encoder_last_state == 2 && state == 0))
    {
        enc_quad_count--;
        ENC_DBG("[%d] CCW %d->%d  quad=%d\r\n", enc_poll_cnt, encoder_last_state, state, enc_quad_count);
    }

    encoder_last_state = state;

    /* EC11 每2个正交步 = 1个有效事件 (30定位每卡位4步, 降低阈值避免丢步) */
    if (enc_quad_count >= 2)
    {
        enc_quad_count -= 2;
        encoder_value++;
        encoder_delta++;
        ENC_DBG("[%d] *** DELTA+1  val=%ld ***\r\n", enc_poll_cnt, encoder_value);
        return 1;
    }
    else if (enc_quad_count <= -2)
    {
        enc_quad_count += 2;
        encoder_value--;
        encoder_delta--;
        ENC_DBG("[%d] *** DELTA-1  val=%ld ***\r\n", enc_poll_cnt, encoder_value);
        return 1;
    }
    return 0;
}

void Encoder_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOB_CLK_ENABLE();

    /* 旋钮引脚: 输入 + 上拉 */
    GPIO_InitStruct.Pin  = ENC_A_PIN | ENC_B_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    /* 读取初始状态 */
    encoder_last_state = ((HAL_GPIO_ReadPin(ENC_A_PORT, ENC_A_PIN) == GPIO_PIN_SET) ? 2 : 0) |
                         ((HAL_GPIO_ReadPin(ENC_B_PORT, ENC_B_PIN) == GPIO_PIN_SET) ? 1 : 0);

    encoder_value = 0;
    encoder_delta = 0;
}

void Encoder_Task(void)
{
    uint32_t now = HAL_GetTick();

    /* 确认消息超时处理 */
    if (confirm_end_ms && now >= confirm_end_ms)
    {
        confirm_end_ms = 0;
        confirm_pending = 0;
        return;
    }

    /* 处理待确认消息 */
    if (confirm_pending)
    {
        confirm_pending = 0;
        confirm_end_ms = now + 200;
        return;
    }

    /* 轮询旋钮 */
    Encoder_Poll();
}

int32_t Encoder_GetValue(void)
{
    return encoder_value;
}

int32_t Encoder_GetDelta(void)
{
    /* EC11 30定位编码器: Encoder_Poll 已将4个正交步归一化为1个卡位事件 */
    int32_t d = encoder_delta;
    encoder_delta = 0;
    return d;
}

int Encoder_GetPosition(void)
{
    /* 归一化到 0 ~ (ENC_PPR-1) */
    int pos = encoder_value % ENC_PPR;
    if (pos < 0)
        pos += ENC_PPR;
    return pos;
}

void Encoder_Confirm(void)
{
    confirm_pending = 1;
}

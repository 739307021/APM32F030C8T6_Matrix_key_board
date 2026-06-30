/**
 * tca9535.h - TCA9535 I2C 16位 GPIO 扩展器驱动
 *
 * 硬件连接:
 *   I2C1_SCL: PB8
 *   I2C1_SDA: PB9
 *   INT:      PB0 (TCA9535 中断输出, 低电平有效)
 *
 * TCA9535 控制前16个按键的 LED (低电平有效)
 * 第17个按键的 LED 由 PB11 直接控制
 */

#ifndef __TCA9535_H
#define __TCA9535_H

#include "main.h"

/* TCA9535 I2C 地址 (A2=A1=A0=0) */
#define TCA9535_ADDR        (0x20 << 1)

/* TCA9535 寄存器 */
#define TCA9535_REG_INPUT0   0x00
#define TCA9535_REG_INPUT1   0x01
#define TCA9535_REG_OUTPUT0  0x02
#define TCA9535_REG_OUTPUT1  0x03
#define TCA9535_REG_POL0     0x04
#define TCA9535_REG_POL1     0x05
#define TCA9535_REG_CONFIG0  0x06
#define TCA9535_REG_CONFIG1  0x07

/* 第17个LED引脚 */
#define LED17_PORT  GPIOB
#define LED17_PIN   GPIO_PIN_11

extern I2C_HandleTypeDef hi2c1;

void TCA9535_Init(void);
void TCA9535_SetLED(uint8_t keyIndex, uint8_t on);
void TCA9535_AllLEDsOff(void);
void TCA9535_AllLEDsOn(void);
void TCA9535_SetLED16(uint16_t mask);
void LED17_Set(uint8_t on);

#endif /* __TCA9535_H */

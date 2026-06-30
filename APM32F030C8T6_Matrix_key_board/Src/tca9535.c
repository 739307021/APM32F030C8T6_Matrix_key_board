/**
 * tca9535.c - TCA9535 I2C 16位 GPIO 扩展器驱动
 *
 * 前16个按键 (index 0~15) 的 LED 由 TCA9535 P0/P1 端口控制
 * 第17个按键 (index 16) 的 LED 由 PB11 控制
 * LED 低电平点亮
 */

#include "tca9535.h"
#include "delay.h"

I2C_HandleTypeDef hi2c1;

/* 当前输出寄存器值 (缓存, 避免频繁 I2C 读取) */
static uint16_t g_tca9535_output = 0xFFFF; /* 初始全灭 (高电平) */

static HAL_StatusTypeDef TCA9535_WriteReg(uint8_t reg, uint8_t data)
{
    return HAL_I2C_Mem_Write(&hi2c1, TCA9535_ADDR, reg,
                             I2C_MEMADD_SIZE_8BIT, &data, 1, 100);
}

static HAL_StatusTypeDef TCA9535_WriteReg16(uint8_t reg, uint16_t data)
{
    uint8_t buf[2];
    buf[0] = (uint8_t)(data & 0xFF);
    buf[1] = (uint8_t)(data >> 8);
    return HAL_I2C_Mem_Write(&hi2c1, TCA9535_ADDR, reg,
                             I2C_MEMADD_SIZE_8BIT, buf, 2, 100);
}

void TCA9535_Init(void)
{
    /* I2C1 初始化 (PB8=SCL, PB9=SDA) */
    __HAL_RCC_I2C1_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin       = GPIO_PIN_8 | GPIO_PIN_9;
    GPIO_InitStruct.Mode      = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Pull      = GPIO_PULLUP;
    GPIO_InitStruct.Speed     = GPIO_SPEED_FREQ_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF1_I2C1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    hi2c1.Instance             = I2C1;
    hi2c1.Init.Timing          = 0x2000090E; /* 100KHz @ 48MHz */
    hi2c1.Init.OwnAddress1     = 0;
    hi2c1.Init.AddressingMode  = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2     = 0;
    hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode   = I2C_NOSTRETCH_DISABLE;
    HAL_I2C_Init(&hi2c1);

    /* 配置 TCA9535: 两个端口均为输出 (Config=0x00) */
    TCA9535_WriteReg16(TCA9535_REG_CONFIG0, 0x0000);

    /* 初始全部输出高电平 (LED 全灭) */
    g_tca9535_output = 0xFFFF;
    TCA9535_WriteReg16(TCA9535_REG_OUTPUT0, g_tca9535_output);

    /* PB11 初始化为推挽输出, 高电平 (第17个LED灭) */
    GPIO_InitStruct.Pin   = LED17_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull  = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED17_PORT, &GPIO_InitStruct);
    HAL_GPIO_WritePin(LED17_PORT, LED17_PIN, GPIO_PIN_SET);
}

/**
 * TCA9535_SetLED - 设置单个按键 LED 状态
 * @param keyIndex: 按键索引 0~16 (0~15=TCA9535, 16=PB11)
 * @param on: 1=点亮, 0=熄灭
 */
void TCA9535_SetLED(uint8_t keyIndex, uint8_t on)
{
    if (keyIndex < 16)
    {
        /* TCA9535 端口: bit0~7=P0, bit8~15=P1 */
        if (on)
            g_tca9535_output &= ~(1 << keyIndex);  /* 低电平点亮 */
        else
            g_tca9535_output |= (1 << keyIndex);   /* 高电平熄灭 */

        TCA9535_WriteReg16(TCA9535_REG_OUTPUT0, g_tca9535_output);
    }
    else if (keyIndex == 16)
    {
        LED17_Set(on);
    }
}

/**
 * TCA9535_AllLEDsOff - 熄灭所有 LED
 */
void TCA9535_AllLEDsOff(void)
{
    g_tca9535_output = 0xFFFF;
    TCA9535_WriteReg16(TCA9535_REG_OUTPUT0, g_tca9535_output);
    HAL_GPIO_WritePin(LED17_PORT, LED17_PIN, GPIO_PIN_SET);
}

/**
 * TCA9535_AllLEDsOn - 点亮所有 LED
 */
void TCA9535_AllLEDsOn(void)
{
    g_tca9535_output = 0x0000;
    TCA9535_WriteReg16(TCA9535_REG_OUTPUT0, g_tca9535_output);
    HAL_GPIO_WritePin(LED17_PORT, LED17_PIN, GPIO_PIN_RESET);
}

/**
 * TCA9535_SetLED16 - 设置前16个LED (mask bit=1 点亮)
 */
void TCA9535_SetLED16(uint16_t mask)
{
    g_tca9535_output = ~mask;
    TCA9535_WriteReg16(TCA9535_REG_OUTPUT0, g_tca9535_output);
}

/**
 * LED17_Set - 控制第17个按键的 LED (PB11)
 */
void LED17_Set(uint8_t on)
{
    if (on)
        HAL_GPIO_WritePin(LED17_PORT, LED17_PIN, GPIO_PIN_RESET); /* 低电平点亮 */
    else
        HAL_GPIO_WritePin(LED17_PORT, LED17_PIN, GPIO_PIN_SET);
}

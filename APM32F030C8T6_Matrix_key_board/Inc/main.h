/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32f0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern SPI_HandleTypeDef hspi2;

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
/* ================================================================ */
/*                         管脚分配总览                              */
/* ================================================================ */
/*  LCD (SPI2):  PC13=RES, PC14=DC, PC15=CS, PA0=BLK               */
/*  USART1:      PA9=TX, PA10=RX                                    */
/*  USART2:      PA2=TX, PA3=RX                                     */
/*  红外:        PA6=IR_MCU (EXTI Falling)                          */
/*  按键矩阵行:  PB3=R0, PA15=R1, PA12=R2, PA11=R3, PA8=R4         */
/*  按键矩阵列:  PB7=C0, PB6=C1, PB5=C2, PB4=C3                    */
/*  I2C1:        PB8=SCL, PB9=SDA (TCA9535 LED驱动)                 */
/*  I2C中断:     PB0 (TCA9535 INT)                                  */
/*  蜂鸣器:      PB10 (高电平有效)                                   */
/*  第17个LED:   PB11 (第18个按键的LED, 低电平有效)                   */
/*  EC11旋钮:    PB14=A, PB12=B                                     */
/*  SPI2:        PB13=SCK, PB15=MOSI                                */
/* ================================================================ */

/* ---- LCD 显示引脚 ---- */
#define RES_Pin GPIO_PIN_13
#define RES_GPIO_Port GPIOC
#define DC_Pin GPIO_PIN_14
#define DC_GPIO_Port GPIOC
#define CS_Pin GPIO_PIN_15
#define CS_GPIO_Port GPIOC
#define BLK_Pin GPIO_PIN_0
#define BLK_GPIO_Port GPIOA

/* ---- 红外接收 ---- */
#define IR_MCU_Pin GPIO_PIN_6
#define IR_MCU_GPIO_Port GPIOA
/* USER CODE BEGIN Private defines */
#define 	UART1_BUF_SIZE 		128
#define 	UART2_BUF_SIZE 		1024
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/

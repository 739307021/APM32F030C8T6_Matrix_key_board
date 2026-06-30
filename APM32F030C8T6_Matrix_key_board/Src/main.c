/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "matrix_board.h"
#include "delay.h"
#include "matrix_gui.h"
#include "QDTFT_demo.h"
#include "string.h"
#include "keypad.h"
#include "encoder.h"
#include "tca9535.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
SPI_HandleTypeDef hspi2;
DMA_HandleTypeDef hdma_spi2_tx;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
int g_ledInterval = 10;
int g_noKeyDownTims = 0;

extern void uartCommProc(uint8_t idx);

extern uint8_t g_uartTxBuf[16];
extern uint8_t uart1RxBuffer[UART1_BUF_SIZE];
extern uint8_t uart2RxBuffer[UART2_BUF_SIZE];
extern volatile int uartRxCount[2];
extern volatile uint8_t uart2Proced;
extern char responseBuf[128];

/* 自动锁定相关 */
extern uint8_t g_autoLockIdx;
extern volatile int32_t g_autoLockCountdown;
extern const int16_t s_lockTimes[7];
static uint32_t s_lastSecondTick = 0;

/* 前面板按键锁定相关 */
extern volatile uint8_t g_isKeyLocked;

/* 重置自动锁定倒计时 */
static void resetAutoLockCountdown(void)
{
	int16_t sec = s_lockTimes[g_autoLockIdx];
	g_autoLockCountdown = (sec > 0) ? sec : -1;
}

/* 唤醒屏幕并重置倒计时 */
static void wakeScreen(void)
{
	LCD_LED_SET;
	g_isBackLightOn = 1;
	resetAutoLockCountdown();
}

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_SPI2_Init(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void processKey(int key);

int fputc(int ch, FILE *f)
{
	HAL_UART_Transmit(&huart1, (uint8_t *)&ch, 1, 1000);
	return ch;
}

void sendCmd(char* cmd, int timeout)
{
	uart2Proced = 0;
	strcpy(responseBuf, cmd);
	HAL_UART_Transmit(&huart2, (uint8_t*)responseBuf, strlen(responseBuf), 1000);
	
	int cnt;
	if(timeout == -1)  cnt = 0x7FFFFFFF;
	else cnt = timeout/10;
	while((uart2Proced == 0) && (cnt > 0))
	{
		Delay_ms(10);
		cnt--;
	}
}

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */
	int loopCnt = 0;
  /* USER CODE END 1 */
  

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
	Delay_Init();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  MX_SPI2_Init();
  /* USER CODE BEGIN 2 */

	/* 调试: 打印系统时钟信息 (UART1 -> COM3, 9600-8-N-1) */
	{
		char dbg_buf[128];
		int n;
		SystemCoreClockUpdate();
		n = snprintf(dbg_buf, sizeof(dbg_buf), "\r\n=== APM32F030 Boot ===\r\nSysClk=%lu Hz\r\nHSE=%lu\r\nBRR=%lu\r\n=================\r\n",
			SystemCoreClock,
			(uint32_t)HSE_VALUE,
			(uint32_t)(48000000UL / 9600));
		HAL_UART_Transmit(&huart1, (uint8_t*)dbg_buf, n, 1000);
	}

	
	HAL_NVIC_SetPriority(EXTI4_15_IRQn, 4, 5);
	HAL_NVIC_EnableIRQ(EXTI4_15_IRQn);
	
	HAL_UART_Receive_IT(&huart1, &uart1RxBuffer[uartRxCount[0]],1);
	HAL_UART_Receive_IT(&huart2,&uart2RxBuffer[uartRxCount[1]],1);
	
	/* 初始化 I2C1 + TCA9535 (LED 驱动) */
	TCA9535_Init();

	/* 初始全部 LED 点亮 (验证硬件) */
	TCA9535_AllLEDsOn();

	/* 初始化按键矩阵 (5行x4列) + 蜂鸣器 PB10 */
	Keypad_Init();

	/* 初始化旋钮编码器 (EC11 30定位: PB14/PB12) */
	Encoder_Init();
	
	GUI_Init();
	
// 串口通信已注释，直接进入菜单显示
// #if 1
// 	sendCmd("<WAIT>", -1);  // 等待主机启动
// 	sendCmd("<TYPE>", 1000);
// 	sendCmd("<IP>", 1000);
// 	sendCmd("<MODAL>", 1000);
// 	sendCmd("<IN>", 1000);
// 	sendCmd("<OUT>", 1000);
// 	sendCmd("<LANG>", 1000);
// 	sendCmd("<AUDIO>", 1000);
// 	
// #endif

	GUI_DrawWelcomWindow();
	
	g_isInitEnd = 1;
		
	beep(30, 1);
	
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
		/* 按键矩阵扫描 */
		Keypad_Task();
		/* 蜂鸣器定时任务 */
		Beep_Task();
		/* 旋钮轮询 */
		Encoder_Task();

		/* 旋钮事件处理: 顺时针 KEY_NEXT, 逆时针 KEY_PREV */
		int32_t encDelta = Encoder_GetDelta();
		while (encDelta > 0)
		{
			if(g_isBackLightOn == 0)
			{
				wakeScreen();
				encDelta = 0;  /* 丢弃本次旋转, 仅唤醒 */
			}
			else
			{
				processKey(KEY_NEXT);
				encDelta--;
				resetAutoLockCountdown();
			}
		}
		while (encDelta < 0)
		{
			if(g_isBackLightOn == 0)
			{
				wakeScreen();
				encDelta = 0;
			}
			else
			{
				processKey(KEY_PREV);
				encDelta++;
				resetAutoLockCountdown();
			}
		}

		int key = getKeyInput();
		if(key != -1)
		{
			if(g_isBackLightOn == 0)
			{
				wakeScreen();
			}
			else if(g_isKeyLocked)
			{
				/* 前面板已锁定，仅响应旋钮唤醒 */
				resetAutoLockCountdown();
			}
			else
			{
				processKey(key);
				resetAutoLockCountdown();
			}
			
			g_noKeyDownTims = 0;
		}
		
		/* 长按取消键 3s: 锁定/解锁前面板 */
		if(Keypad_GetLockHold())
		{
			g_isKeyLocked = !g_isKeyLocked;
			if(g_isKeyLocked)
			{
				/* 锁定：强制返回欢迎页 */
				GUI_DrawWelcomWindow();
				beep(30, 2);
			}
			else
			{
				/* 解锁 */
				beep(30, 1);
			}
			/* 刷新状态栏以显示/隐藏锁图标 */
			GUI_DrawStatusBar();

			/* 丢弃本次组合键释放时产生的按键事件，避免解锁后误触发菜单等操作 */
			while(Keypad_GetKey() != -1);
		}
		
		Delay_ms(1);		
		loopCnt++;
		
		/* 自动锁定倒计时: 每秒递减 */
		{
			uint32_t now = HAL_GetTick();
			if(now - s_lastSecondTick >= 1000)
			{
				s_lastSecondTick = now;
				if(g_isBackLightOn && g_autoLockCountdown > 0)
				{
					g_autoLockCountdown--;
					if(g_autoLockCountdown <= 0)
					{
						LCD_LED_CLR;
						g_isBackLightOn = 0;
						g_autoLockCountdown = 0;
					}
				}
			}
		}
		
		g_noKeyDownTims++;
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};

  /** Initializes the CPU, AHB and APB busses clocks 
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL6;
  RCC_OscInitStruct.PLL.PREDIV = RCC_PREDIV_DIV1;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB busses clocks 
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK)
  {
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USART1;
  PeriphClkInit.Usart1ClockSelection = RCC_USART1CLKSOURCE_PCLK1;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 7;
  hspi2.Init.CRCLength = SPI_CRC_LENGTH_DATASIZE;
  hspi2.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/** 
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void) 
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Channel4_5_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Channel4_5_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA1_Channel4_5_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOF_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, RES_Pin|DC_Pin|CS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, BLK_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : RES_Pin DC_Pin CS_Pin */
  GPIO_InitStruct.Pin = RES_Pin|DC_Pin|CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : BLK_Pin */
  GPIO_InitStruct.Pin = BLK_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* 按键矩阵/旋钮/I2C/蜂鸣器/LED17 等 GPIO 由各模块 Init 函数配置:
   *   Keypad_Init()  -> R0~R4行, C0~C3列, PB10蜂鸣器
   *   Encoder_Init() -> PB12, PB14旋钮
   *   TCA9535_Init() -> PB8/PB9 I2C, PB11 LED17
   *   PB0 (I2C INT) 在 stm32f0xx_it.c 中由 HAL_I2C_MspInit 配置
   */

  /*Configure GPIO pin : IR_MCU_Pin */
  GPIO_InitStruct.Pin = IR_MCU_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(IR_MCU_GPIO_Port, &GPIO_InitStruct);

}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */

  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(char *file, uint32_t line)
{ 
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */

/************************ (C) COPYRIGHT STMicroelectronics *****END OF FILE****/

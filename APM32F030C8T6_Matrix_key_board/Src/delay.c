#include  "delay.h"
 
uint8_t fac_us=0;
uint16_t fac_ms=0;
 
void Delay_Init()
{
	fac_us  = SystemCoreClock / 1000000;
	fac_ms  = fac_us * 1000;
}
 
/*
 * 软件忙等延时 - 完全不操作 SysTick，确保 HAL_GetTick() 持续以 1ms 递增
 * 使用 SysTick 当前值做微秒级忙等，不修改 SysTick 的任何寄存器。
 * 
 * 原理: 读取 SysTick->VAL（递减计数器），计算需要经过的 tick 数，
 *       等待 VAL 减少到目标值。由于 SysTick 以 HCLK 频率递减，
 *       fac_us = HCLK/1MHz，所以 nus * fac_us = 需要的 tick 数。
 */
void Delay_us(uint32_t nus)
{
	uint32_t target = nus * fac_us;
	uint32_t start  = SysTick->VAL;
	uint32_t delta;
	
	/* SysTick->VAL 是 24 位递减计数器
	 * 正常情况: cur <= start, delta = start - cur
	 * 回绕情况: cur > start, delta = start + (LOAD - cur + 1)
	 */
	while (1)
	{
		uint32_t cur = SysTick->VAL;
		if (cur <= start)
		{
			delta = start - cur;
		}
		else
		{
			/* 发生了回绕: 从 start 降到 0, 再从 LOAD 降到 cur */
			delta = start + (SysTick->LOAD - cur + 1);
		}
		if (delta >= target)
			break;
	}
}
 
void Delay_ms(uint32_t nms)
{
	uint32_t startTick = HAL_GetTick();
	while ((HAL_GetTick() - startTick) < nms)
	{
		/* 忙等，SysTick 中断正常触发 HAL_IncTick() */
	}
}

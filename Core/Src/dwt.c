#include "dwt.h"
#include "stm32h7xx_hal.h"
#include "logs.h"
#include <stdio.h>

void DWT_Init(void) {
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

	uint32_t a = DWT->CYCCNT;
	__NOP();
	uint32_t b = DWT->CYCCNT;
	printf("DWT delta: %lu cycles\n", (unsigned long) (b - a));
}

void delay_us(uint32_t us) {
	uint32_t start = DWT->CYCCNT;
	uint32_t cycles = us * (SystemCoreClock / 1000000U);
	while ((DWT->CYCCNT - start) < cycles) {
	}
}

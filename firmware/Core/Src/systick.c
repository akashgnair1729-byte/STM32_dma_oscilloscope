/*
 * systick.c
 *
 *  Created on: Dec 21, 2026
 *      Author: Akash
 */
#include "stm32f4xx.h"
#include "systick.h"

static volatile uint32_t ticks;            /* written in the ISR, so volatile */

void SysTick_Handler(void)
{
    ticks++;
}

void systick_init(void)
{
    SysTick->LOAD = 16000U - 1U;           /* 16 MHz / 16000 = 1 kHz */
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_TICKINT_Msk   |
                    SysTick_CTRL_ENABLE_Msk;
}

uint32_t millis(void)
{
    return ticks;
}

void delay_ms(uint32_t ms)
{
    uint32_t start = ticks;
    while ((uint32_t)(ticks - start) < ms) { }
}


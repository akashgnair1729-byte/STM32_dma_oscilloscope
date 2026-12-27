/*
 * testing.c
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */
#include <testsig.h>
#include "stm32f4xx.h"

void testsig_init(uint32_t freq_hz)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    GPIOB->MODER  &= ~(3U << 0);
    GPIOB->MODER  |=  (2U << 0);          /* PB0 alternate function */
    GPIOB->AFR[0] &= ~(0xFU << 0);
    GPIOB->AFR[0] |=  (2U << 0);          /* AF2 = TIM3 */

    TIM3->PSC   = 16U - 1U;               /* 1 MHz timer clock */
    TIM3->ARR   = (1000000U / freq_hz) - 1U;
    TIM3->CCR3  = (TIM3->ARR + 1U) / 2U;  /* 50% duty */
    TIM3->CCMR2 = (6U << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE;   /* PWM mode 1 */
    TIM3->CCER  = TIM_CCER_CC3E;          /* output enable */
    TIM3->EGR   = TIM_EGR_UG;             /* load the shadow registers */
    TIM3->CR1   = TIM_CR1_ARPE | TIM_CR1_CEN;
}


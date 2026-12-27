/*
 * adc.c
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */
#include "stm32f4xx.h"
#include "adc.h"

void adc1_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    GPIOA->MODER |= (3U << 0);                  /* PA0 in analog mode */

    ADC->CCR   |= ADC_CCR_TSVREFE;              /* enable internal channels (Vrefint = ch17) */
    ADC1->SMPR2 |= (7U << 0);                   /* ch0: 480-cycle sample time */
    ADC1->SMPR1 |= (7U << 21);                  /* ch17: 480 cycles (needs at least 10 us) */
    ADC1->CR2   |= ADC_CR2_ADON;                /* power the ADC on */
    for (volatile int i = 0; i < 1000; i++) { } /* short stabilisation wait */
}

uint16_t adc1_read(uint8_t channel)
{
    ADC1->SQR3 = channel;                       /* one conversion, this channel */
    ADC1->CR2 |= ADC_CR2_SWSTART;

    uint32_t t = 100000U;
    while (!(ADC1->SR & ADC_SR_EOC)) {
        if (--t == 0) return ADC_TIMEOUT_VALUE;
    }
    return (uint16_t)ADC1->DR;                  /* reading DR clears EOC */
}



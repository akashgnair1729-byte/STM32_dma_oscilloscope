/*
 * adc_dma.c
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */
#include "stm32f4xx.h"
#include "adc_dma.h"

static uint16_t          adc_buf[ADC_BUF_LEN];
static volatile uint8_t  ready;          /* 0 = none, 1 = first half, 2 = second half */
static volatile uint32_t overruns;

void adc_dma_init(uint32_t fs)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_DMA2EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    GPIOA->MODER |= (3U << 0);                       /* PA0 analog */

    /* TIM2: 1 MHz tick, one update event per sample, update event -> TRGO */
    TIM2->CR1 = 0;
    TIM2->PSC = 16U - 1U;
    TIM2->ARR = (1000000U / fs) - 1U;
    TIM2->CR2 = (2U << TIM_CR2_MMS_Pos);             /* MMS = 010: update -> TRGO */
    TIM2->EGR = TIM_EGR_UG;

    /* ADC1: channel 0, 56-cycle sample time, hardware trigger from TIM2 TRGO, DMA on */
    ADC1->SQR1  = 0;                                 /* one conversion per sequence */
    ADC1->SQR3  = 0;                                 /* channel 0 */
    ADC1->SMPR2 = (3U << 0);                         /* 56 cycles */
    ADC1->CR2   = ADC_CR2_ADON | ADC_CR2_DMA | ADC_CR2_DDS |
                  (1U << ADC_CR2_EXTEN_Pos) |        /* trigger on rising edge */
                  (6U << ADC_CR2_EXTSEL_Pos);        /* TIM2 TRGO: verify in RM0368 */

    /* DMA2 stream 0, channel 0 = ADC1: verify in the RM0368 DMA request table */
    DMA2_Stream0->CR &= ~DMA_SxCR_EN;
    while (DMA2_Stream0->CR & DMA_SxCR_EN) { }
    DMA2->LIFCR = DMA_LIFCR_CFEIF0 | DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CTEIF0 |
                  DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTCIF0;
    DMA2_Stream0->PAR  = (uint32_t)&ADC1->DR;
    DMA2_Stream0->M0AR = (uint32_t)adc_buf;
    DMA2_Stream0->NDTR = ADC_BUF_LEN;
    DMA2_Stream0->FCR  = 0;                          /* direct mode */
    DMA2_Stream0->CR   = DMA_SxCR_MSIZE_0 | DMA_SxCR_PSIZE_0 |   /* 16-bit both sides */
                         DMA_SxCR_MINC | DMA_SxCR_CIRC |         /* auto-increment, circular */
                         DMA_SxCR_HTIE | DMA_SxCR_TCIE;          /* half and full interrupts */
    NVIC_EnableIRQ(DMA2_Stream0_IRQn);
}

void adc_dma_start(void)
{
    ready = 0;
    DMA2_Stream0->CR |= DMA_SxCR_EN;
    TIM2->CNT = 0;
    TIM2->CR1 |= TIM_CR1_CEN;
}

void adc_dma_stop(void)
{
    TIM2->CR1 &= ~TIM_CR1_CEN;
    DMA2_Stream0->CR &= ~DMA_SxCR_EN;
}

void DMA2_Stream0_IRQHandler(void)
{
    uint32_t isr = DMA2->LISR;
    if (isr & DMA_LISR_HTIF0) {
        DMA2->LIFCR = DMA_LIFCR_CHTIF0;
        if (ready) overruns++;                       /* previous half never consumed */
        ready = 1;
    }
    if (isr & DMA_LISR_TCIF0) {
        DMA2->LIFCR = DMA_LIFCR_CTCIF0;
        if (ready) overruns++;
        ready = 2;
    }
}

const uint16_t *adc_dma_get_half(void)
{
    __disable_irq();
    uint8_t r = ready;
    ready = 0;
    __enable_irq();

    if (r == 0) return 0;
    return (r == 1) ? &adc_buf[0] : &adc_buf[ADC_HALF_LEN];
}

uint32_t adc_dma_overruns(void)
{
    return overruns;
}
void adc_dma_set_rate(uint32_t fs)
{
    TIM2->ARR = (1000000U / fs) - 1U;
    TIM2->EGR = TIM_EGR_UG;            /* restart the count with the new period */
}


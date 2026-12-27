/*
 * wavegen.c
 *
 *  Created on: Dec 24, 2026
 *      Author: Akash
 */
#include <math.h>
#include "stm32f4xx.h"
#include "wavegen.h"
#include "systick.h"

#define TABLE_LEN 256U
#define D_MIN     8U
#define D_MAX     247U

typedef enum { W_SQUARE, W_SINE, W_TRI, W_COUNT } wave_t;

static uint16_t table[W_COUNT][TABLE_LEN];
static uint16_t active[TABLE_LEN];            /* read by DMA */
static wave_t   shape = W_SQUARE;
static volatile uint8_t  pressed;
static volatile uint32_t pressed_at;

static void load(wave_t w)
{
    for (uint32_t i = 0; i < TABLE_LEN; i++) active[i] = table[w][i];
}

static void build_tables(void)
{
    for (uint32_t i = 0; i < TABLE_LEN; i++) {
        uint32_t ramp = (i < 128U) ? i : 255U - i;            /* 0..127..0 */
        table[W_SQUARE][i] = (i < 128U) ? D_MAX : D_MIN;
        table[W_TRI][i]    = (uint16_t)(D_MIN + ramp * (D_MAX - D_MIN) / 127U);
        table[W_SINE][i]   = (uint16_t)(127.5f + 119.5f * sinf(6.2831853f * i / TABLE_LEN));
    }
}

void wave_set_freq(uint32_t hz)
{
    if (hz < 20U || hz > 1000U) return;
    TIM4->ARR = 16000000U / (hz * TABLE_LEN) - 1U;            /* table step rate */
}

void wave_init(void)
{
    build_tables();
    load(shape);

    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_DMA1EN;
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN | RCC_APB1ENR_TIM4EN;
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    /* PB0 = TIM3 CH3, 62.5 kHz PWM carrier */
    GPIOB->MODER  = (GPIOB->MODER & ~(3U << 0)) | (2U << 0);
    GPIOB->AFR[0] = (GPIOB->AFR[0] & ~0xFU) | 2U;
    TIM3->PSC   = 0;
    TIM3->ARR   = 255;
    TIM3->CCMR2 = (6U << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE;
    TIM3->CCER  = TIM_CCER_CC3E;
    TIM3->EGR   = TIM_EGR_UG;
    TIM3->CR1   = TIM_CR1_CEN;

    /* DMA1 stream 6, channel 2 (TIM4_UP): table -> TIM3 CCR3, circular */
    DMA1_Stream6->CR &= ~DMA_SxCR_EN;
    while (DMA1_Stream6->CR & DMA_SxCR_EN) { }
    DMA1_Stream6->PAR  = (uint32_t)&TIM3->CCR3;
    DMA1_Stream6->M0AR = (uint32_t)active;
    DMA1_Stream6->NDTR = TABLE_LEN;
    DMA1_Stream6->CR   = (2U << DMA_SxCR_CHSEL_Pos) | DMA_SxCR_MSIZE_0 |
                         DMA_SxCR_PSIZE_0 | DMA_SxCR_MINC |
                         DMA_SxCR_CIRC | DMA_SxCR_DIR_0;
    DMA1_Stream6->CR  |= DMA_SxCR_EN;

    TIM4->PSC  = 0;
    wave_set_freq(100);
    TIM4->CR1  = TIM_CR1_ARPE;
    TIM4->EGR  = TIM_EGR_UG;
    TIM4->DIER = TIM_DIER_UDE;                /* update event requests DMA */
    TIM4->CR1 |= TIM_CR1_CEN;

    /* PA1 = pot (analog), ADC1 injected channel 1 */
    GPIOA->MODER |= (3U << 2);
    ADC1->SMPR2  |= (3U << 3);                /* 56 cycles */
    ADC1->JSQR    = (1U << 15);               /* one injected conversion: channel 1 */

    /* PA10 = button to GND: pull-up, falling-edge interrupt */
    GPIOA->MODER &= ~(3U << 20);
    GPIOA->PUPDR  = (GPIOA->PUPDR & ~(3U << 20)) | (1U << 20);
    SYSCFG->EXTICR[2] &= ~(0xFU << 8);        /* EXTI10 from port A */
    EXTI->FTSR |= (1U << 10);
    EXTI->IMR  |= (1U << 10);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void EXTI15_10_IRQHandler(void)
{
    if (EXTI->PR & (1U << 10)) {
        EXTI->PR = (1U << 10);                /* write 1 to clear */
        pressed_at = millis();
        pressed = 1;
    }
}

static int pot_read(uint16_t *out)
{
    uint32_t t = 100000U;
    ADC1->SR   = ~ADC_SR_JEOC;
    ADC1->CR2 |= ADC_CR2_JSWSTART;
    while (!(ADC1->SR & ADC_SR_JEOC)) { if (--t == 0U) return 0; }
    *out = (uint16_t)ADC1->JDR1;
    return 1;
}

void wave_task(void)
{
    static uint32_t last;
    static int32_t  applied = -1;
    uint16_t raw;

    /* debounce: act only if still low 30 ms after the last edge */
    if (pressed && millis() - pressed_at >= 30U) {
        pressed = 0;
        if (!(GPIOA->IDR & (1U << 10))) {
            shape = (wave_t)((shape + 1) % W_COUNT);
            load(shape);
        }
    }

    if (millis() - last < 100U) return;
    last = millis();
    if (pot_read(&raw)) {
        int32_t hz = 20 + (int32_t)((raw * 180U) / 4095U);    /* 20 to 200 Hz */
        if (applied < 0 || hz - applied >= 3 || applied - hz >= 3) {
            applied = hz;
            wave_set_freq((uint32_t)hz);      /* only when the knob moves */
        }
    }
}

const char *wave_name(void)
{
    static const char *const names[W_COUNT] = { "SQUARE", "SINE", "TRIANGLE" };
    return names[shape];
}


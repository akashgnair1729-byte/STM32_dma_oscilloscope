/*
 * adc_dma.h
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */

#include <stdint.h>
#pragma once
#define ADC_BUF_LEN   1024U              /* total samples: two halves of 512 */
#define ADC_HALF_LEN  (ADC_BUF_LEN / 2U)

void            adc_dma_init(uint32_t sample_rate_hz);
void            adc_dma_start(void);
void            adc_dma_stop(void);
const uint16_t *adc_dma_get_half(void);  /* pointer to a finished half, or 0 if none */
uint32_t        adc_dma_overruns(void);  /* halves we were too slow to read */
void adc_dma_set_rate(uint32_t fs);

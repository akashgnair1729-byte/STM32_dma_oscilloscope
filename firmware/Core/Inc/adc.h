/*
 * adc.h
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */

#include <stdint.h>

#define ADC_TIMEOUT_VALUE 0xFFFFU      /* a 12-bit result can never be this */

void     adc1_init(void);
uint16_t adc1_read(uint8_t channel);   /* returns ADC_TIMEOUT_VALUE on timeout */

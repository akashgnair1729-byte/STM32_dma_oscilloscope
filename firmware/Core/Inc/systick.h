/*
 * systick.h
 *
 *  Created on: Dec 21, 2026
 *      Author: Akash
 */

#include <stdint.h>

void     systick_init(void);
uint32_t millis(void);
void     delay_ms(uint32_t ms);

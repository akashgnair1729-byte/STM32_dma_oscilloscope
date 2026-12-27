/*
 * wavegen.h
 *
 *  Created on: Dec 24, 2026
 *      Author: Akash
 */

#pragma once
#include <stdint.h>

void        wave_init(void);              /* call AFTER scope_init() */
void        wave_task(void);              /* button and pot, call in main loop */
void        wave_set_freq(uint32_t hz);   /* 20 to 1000 Hz */
const char *wave_name(void);

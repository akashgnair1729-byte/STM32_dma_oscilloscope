/*
 * scope.h
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */

#include <stdint.h>
#include "adc_dma.h"
#pragma once
#define REC_LEN 1024U
#define WIN_LEN 512U

typedef enum { TRIG_AUTO = 0, TRIG_NORMAL } trig_mode_t;

typedef struct {
    uint16_t    level;      /* trigger level in ADC counts */
    uint16_t    hyst;       /* hysteresis in ADC counts */
    trig_mode_t mode;
} scope_cfg_t;

typedef struct {
    uint16_t min, max, mean;
    uint32_t vpp_mv;
    uint32_t freq_hz;       /* 0 if not measurable */
    uint8_t  triggered;
} scope_meas_t;

extern uint16_t     scope_window[WIN_LEN];
extern scope_cfg_t  scope_cfg;
extern scope_meas_t scope_meas;

void scope_init(uint32_t fs_hz);
int  scope_poll(void);      /* call from the main loop; returns 1 when a new window is ready */
void     scope_set_rate(uint32_t fs_hz);
uint32_t scope_rate(void);

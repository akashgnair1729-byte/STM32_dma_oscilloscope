/*
 * scope.c
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */
#include "scope.h"

static uint16_t rec[REC_LEN];
uint16_t     scope_window[WIN_LEN];
scope_cfg_t  scope_cfg = { 2048, 100, TRIG_AUTO };
scope_meas_t scope_meas;

static uint32_t fs;
static uint32_t miss;
static uint32_t skip;

static int find_trigger(uint32_t from, uint32_t to)
{
    uint16_t low = (scope_cfg.level > scope_cfg.hyst)
                 ? (uint16_t)(scope_cfg.level - scope_cfg.hyst) : 0;
    int armed = 0;
    for (uint32_t i = 0; i < to; i++) {
        if (rec[i] < low) {
            armed = 1;
        } else if (armed && rec[i] >= scope_cfg.level) {
            if (i >= from) return (int)i;
            armed = 0;
        }
    }
    return -1;
}

static void measure(void)
{
    uint16_t mn = 0xFFFF, mx = 0;
    uint32_t sum = 0;
    for (uint32_t i = 0; i < WIN_LEN; i++) {
        uint16_t v = scope_window[i];
        if (v < mn) mn = v;
        if (v > mx) mx = v;
        sum += v;
    }
    scope_meas.min    = mn;
    scope_meas.max    = mx;
    scope_meas.mean   = (uint16_t)(sum / WIN_LEN);
    scope_meas.vpp_mv = ((uint32_t)(mx - mn) * 3300U) / 4095U;

    /* frequency: count rising crossings of the mid level, with hysteresis */
    uint16_t mid  = (uint16_t)((mn + mx) / 2U);
    uint16_t h    = (uint16_t)((mx - mn) / 8U);
    uint16_t low  = (mid > h) ? (uint16_t)(mid - h) : 0;
    uint16_t high = (uint16_t)(mid + h);
    int armed = 0, first = -1, last = -1;
    uint32_t count = 0;
    for (uint32_t i = 0; i < WIN_LEN; i++) {
        if (scope_window[i] < low) {
            armed = 1;
        } else if (armed && scope_window[i] >= high) {
            armed = 0;
            if (count == 0) first = (int)i;
            last = (int)i;
            count++;
        }
    }
    scope_meas.freq_hz = (count >= 2 && (mx - mn) > 200U)
                       ? (fs * (count - 1U)) / (uint32_t)(last - first) : 0;
}

void scope_init(uint32_t fs_hz)
{
    fs = fs_hz;
    adc_dma_init(fs_hz);
    adc_dma_start();
}

int scope_poll(void)
{
    const uint16_t *h = adc_dma_get_half();
    if (!h) return 0;

    for (uint32_t i = 0; i < ADC_HALF_LEN; i++) {   /* slide the record along by one half */
        rec[i] = rec[i + ADC_HALF_LEN];
        rec[i + ADC_HALF_LEN] = h[i];
    }
    if (skip) { skip--; return 0; }

    int t = find_trigger(WIN_LEN / 2U, REC_LEN - WIN_LEN / 2U);
    if (t < 0) {
        if (scope_cfg.mode == TRIG_NORMAL) return 0;
        if (++miss < 4U) return 0;                  /* auto mode: free-run after a few halves */
        t = (int)(REC_LEN / 2U);
        scope_meas.triggered = 0;
    } else {
        scope_meas.triggered = 1;
    }
    miss = 0;

    for (uint32_t i = 0; i < WIN_LEN; i++)
        scope_window[i] = rec[(uint32_t)t - WIN_LEN / 2U + i];

    measure();
    return 1;
}
void scope_set_rate(uint32_t fs_hz)
{
    fs = fs_hz;
    skip = 3;                          /* discard buffers that mix old and new rates */
    miss = 0;
    adc_dma_set_rate(fs_hz);
}

uint32_t scope_rate(void) { return fs; }

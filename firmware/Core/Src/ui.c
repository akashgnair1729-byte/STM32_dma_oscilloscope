/*
 * ui.c
 *
 *  Created on: Dec 24, 2026
 *      Author: Akash
 */
#include <stdint.h>
#include "ui.h"
#include "i2c.h"
#include "ssd1306.h"
#include "scope.h"
#include "systick.h"
#include "wavegen.h"

static uint8_t ok;              /* 0 = no display, scope keeps running */
static uint8_t page = 8;        /* 8 = nothing left to send */

static void line(uint8_t y, const char *label, uint32_t v, const char *unit)
{
    char digits[11];
    int  i = 10;
    digits[10] = '\0';
    do { digits[--i] = (char)('0' + v % 10U); v /= 10U; } while (v);

    uint8_t x = 0;
    ssd1306_draw_string(x, y, label);
    while (*label++) x += 6;
    ssd1306_draw_string(x, y, &digits[i]);
    x += (uint8_t)((10 - i) * 6 + 6);
    ssd1306_draw_string(x, y, unit);
}

void ui_init(void)
{
    i2c1_init();
    delay_ms(100);                          /* display power-up */
    ok = (ssd1306_init() == I2C_OK);
}

void ui_task(void)
{
    static uint32_t last;
    if (!ok) return;

    if (page < 8U) {                        /* send one page per call */
        if (ssd1306_update_page(page++) != I2C_OK) ok = 0;
        return;
    }
    if (millis() - last < 500U) return;
    last = millis();

    ssd1306_clear();
    line(0,  "F: ",    scope_meas.freq_hz, "HZ");
    line(12, "VPP: ",  scope_meas.vpp_mv,  "MV");
    line(24, "MEAN: ", ((uint32_t)scope_meas.mean * 3300U) / 4095U, "MV");
    line(36, "RATE: ", scope_rate(), "");
    ssd1306_draw_string(0, 48, scope_cfg.mode == TRIG_AUTO ? "AUTO" : "NORMAL");
    ssd1306_draw_string(60, 48, scope_meas.triggered ? "TRIG: YES" : "TRIG: NO");
    ssd1306_draw_string(0, 56, wave_name());
    page = 0;
}


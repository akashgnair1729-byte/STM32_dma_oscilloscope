/*
 * cmd.c
 *
 *  Created on: Dec 24, 2026
 *      Author: Akash
 */
#include <stdint.h>
#include "cmd.h"
#include "uart.h"
#include "scope.h"
#include "wavegen.h"

static void execute(char op, uint32_t v)
{
    switch (op) {
    case 'R':                                   /* only rates that divide 1 MHz */
        if (v >= 1000U && v <= 100000U && (1000000U % v) == 0U) scope_set_rate(v);
        break;
    case 'L':
        if (v <= 3300U) scope_cfg.level = (uint16_t)((v * 4095U) / 3300U);
        break;
    case 'M':
        if (v <= 1U) scope_cfg.mode = v ? TRIG_NORMAL : TRIG_AUTO;
        break;
    case 'F':
        wave_set_freq(v);              /* range is checked inside (20 to 1000 Hz) */
        break;
    default:
        break;
    }
}

void cmd_poll(void)
{
    static char     op;
    static uint32_t val;
    static uint8_t  len;
    uint8_t c;

    while (uart2_getc(&c)) {
        if (c == '\n') {
            if (len >= 2U && len <= 7U) execute(op, val);
            len = 0;
        } else if (len == 0U) {
            op = (char)c; val = 0; len = 1;
        } else if (c >= '0' && c <= '9' && len <= 7U) {
            val = val * 10U + (uint32_t)(c - '0'); len++;
        } else {
            len = 8;                            /* bad line: ignore until newline */
        }
    }
}


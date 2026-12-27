/*
 * uart.h
 *
 *  Created on: Dec 21, 2026
 *      Author: Akash
 */

#include <stdint.h>
#pragma once
typedef struct {
    volatile uint32_t rx_overflow;   /* bytes dropped because the RX ring was full */
    volatile uint32_t rx_errors;     /* overrun, framing or noise errors */
} uart_stats_t;

extern uart_stats_t uart2_stats;

void uart2_init(void);
void uart2_putc(char c);
void uart2_puts(const char *s);
void uart2_put_u32(uint32_t v);
int  uart2_getc(uint8_t *c);         /* returns 1 if a byte was available */
uint16_t uart2_tx_free(void);

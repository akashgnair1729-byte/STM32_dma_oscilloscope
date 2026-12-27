/*
 * ring.h
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */

#include <stdint.h>
#pragma once
typedef struct {
    uint8_t          *buf;
    uint16_t          mask;     /* size - 1, so size must be a power of two */
    volatile uint16_t head;     /* written only by the producer */
    volatile uint16_t tail;     /* written only by the consumer */
} ring_t;

static inline int rb_put(ring_t *r, uint8_t b)
{
    uint16_t next = (uint16_t)((r->head + 1U) & r->mask);
    if (next == r->tail) return 0;          /* full */
    r->buf[r->head] = b;
    r->head = next;
    return 1;
}

static inline int rb_get(ring_t *r, uint8_t *b)
{
    if (r->tail == r->head) return 0;       /* empty */
    *b = r->buf[r->tail];
    r->tail = (uint16_t)((r->tail + 1U) & r->mask);
    return 1;
}

/*
 * frame.c
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */
#include "frame.h"
#include "crc16.h"
#include "uart.h"
#include "scope.h"
#include "adc_dma.h"

#define TYPE_WAVE   0x01U
#define HDR_LEN     12U
#define PAYLOAD_LEN (HDR_LEN + 2U * WIN_LEN)
#define FRAME_LEN   (2U + 4U + PAYLOAD_LEN + 2U)

static uint16_t crc;
static uint8_t  seq;
static uint32_t dropped;

static void put(uint8_t b)     { crc = crc16_update(crc, b); uart2_putc((char)b); }
static void put16(uint16_t v)  { put((uint8_t)(v & 0xFFU)); put((uint8_t)(v >> 8)); }
static void put32(uint32_t v)  { put16((uint16_t)(v & 0xFFFFU)); put16((uint16_t)(v >> 16)); }

int frame_send_waveform(uint32_t fs_hz)
{
    uint8_t this_seq = seq++;                       /* counts attempts, so drops show as gaps */
    if (uart2_tx_free() < FRAME_LEN) { dropped++; return 0; }

    uart2_putc((char)0xAA);
    uart2_putc((char)0x55);
    crc = 0xFFFFU;
    put(TYPE_WAVE);
    put(this_seq);
    put16(PAYLOAD_LEN);

    put32(fs_hz);
    put16((uint16_t)scope_meas.vpp_mv);
    put16((uint16_t)scope_meas.freq_hz);
    put16((uint16_t)(((uint32_t)scope_meas.mean * 3300U) / 4095U));
    put(scope_meas.triggered ? 1U : 0U);
    uint32_t ov = adc_dma_overruns();
    put((uint8_t)(ov > 255U ? 255U : ov));

    for (uint32_t i = 0; i < WIN_LEN; i++) put16(scope_window[i]);

    uint16_t c = crc;                               /* CRC is sent last and is not part of itself */
    uart2_putc((char)(c & 0xFFU));
    uart2_putc((char)(c >> 8));
    return 1;
}

uint32_t frame_dropped(void) { return dropped; }


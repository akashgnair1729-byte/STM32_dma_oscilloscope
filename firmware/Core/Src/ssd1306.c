/*
 * ssd1306.c
 *
 *  Created on: Dec 16, 2026
 *      Author: Akash
 */
#include "ssd1306.h"
#include "font5x7.h"
#define SSD1306_COL_OFFSET 2

static uint8_t fb[SSD1306_W * SSD1306_H / 8];     /* framebuffer, 1024 bytes */

static i2c_status_t send_cmd(uint8_t cmd)
{
    uint8_t buf[2] = { 0x00, cmd };               /* control byte: command */
    return i2c1_write(SSD1306_ADDR, buf, 2);
}

i2c_status_t ssd1306_init(void)
{
    static const uint8_t seq[] = {
        0xAE,             /* display off */
        0xD5, 0x80,       /* clock divide */
        0xA8, 0x3F,       /* multiplex ratio: 64 rows */
        0xD3, 0x00,       /* display offset */
        0x40,             /* start line 0 */
        0x8D, 0x14,       /* charge pump on */
        0x20, 0x02,       /* horizontal addressing mode */
        0xA1,             /* segment remap */
        0xC8,             /* COM scan direction reversed */
        0xDA, 0x12,       /* COM pins config */
        0x81, 0xCF,       /* contrast */
        0xD9, 0xF1,       /* pre-charge */
        0xDB, 0x40,       /* VCOMH level */
        0xA4,             /* show RAM content */
        0xA6,             /* normal (not inverted) */
        0xAF              /* display on */
    };
    for (uint32_t i = 0; i < sizeof(seq); i++) {
        i2c_status_t s = send_cmd(seq[i]);
        if (s != I2C_OK) return s;
    }
    return I2C_OK;
}

void ssd1306_clear(void)
{
    for (uint32_t i = 0; i < sizeof(fb); i++) fb[i] = 0;
}

void ssd1306_set_pixel(uint8_t x, uint8_t y, uint8_t on)
{
    if (x >= SSD1306_W || y >= SSD1306_H) return;
    uint16_t idx = x + (y / 8) * SSD1306_W;
    if (on) fb[idx] |=  (1U << (y % 8));
    else    fb[idx] &= ~(1U << (y % 8));
}

i2c_status_t ssd1306_update_page(uint8_t page)
{
    uint8_t cmds[] = {
        0x00,
        (uint8_t)(0xB0 | page),
        (uint8_t)(0x00 | (SSD1306_COL_OFFSET & 0x0F)),
        (uint8_t)(0x10 | (SSD1306_COL_OFFSET >> 4))
    };
    i2c_status_t s = i2c1_write(SSD1306_ADDR, cmds, sizeof(cmds));
    if (s != I2C_OK) return s;

    uint8_t buf[1 + SSD1306_W];
    buf[0] = 0x40;
    for (uint8_t c = 0; c < SSD1306_W; c++)
        buf[1 + c] = fb[page * SSD1306_W + c];
    return i2c1_write(SSD1306_ADDR, buf, sizeof(buf));
}

i2c_status_t ssd1306_update(void)
{
    for (uint8_t page = 0; page < 8; page++) {
        i2c_status_t s = ssd1306_update_page(page);
        if (s != I2C_OK) return s;
    }
    return I2C_OK;
}
void ssd1306_draw_char(uint8_t x, uint8_t y, char c)
{
    const uint8_t *g = font5x7_get(c);
    if (g == 0) return;                          /* unknown character: skip */
    for (uint8_t col = 0; col < 5; col++) {
        for (uint8_t row = 0; row < 7; row++) {
            ssd1306_set_pixel((uint8_t)(x + col), (uint8_t)(y + row),
                              (g[col] >> row) & 1U);
        }
    }
}

void ssd1306_draw_string(uint8_t x, uint8_t y, const char *s)
{
    while (*s) {
        ssd1306_draw_char(x, y, *s++);
        x = (uint8_t)(x + 6);                    /* 5 pixels + 1 gap */
    }
}

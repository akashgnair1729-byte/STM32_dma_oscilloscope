/*
 * ssd1306.h
 *
 *  Created on: Dec 16, 2026
 *      Author: Akash
 */

#include <stdint.h>
#include "i2c.h"
#pragma once
#define SSD1306_ADDR   0x3C
#define SSD1306_W      128
#define SSD1306_H      64

i2c_status_t ssd1306_init(void);
void         ssd1306_clear(void);
void         ssd1306_set_pixel(uint8_t x, uint8_t y, uint8_t on);
i2c_status_t ssd1306_update(void);
void ssd1306_draw_char(uint8_t x, uint8_t y, char c);
void ssd1306_draw_string(uint8_t x, uint8_t y, const char *s);
i2c_status_t ssd1306_update_page(uint8_t page);

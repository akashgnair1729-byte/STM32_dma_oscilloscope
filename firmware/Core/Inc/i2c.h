/*
 * i2c.h
 *
 *  Created on: Dec 16, 2026
 *      Author: Akash
 */

#include <stdint.h>
#pragma once
typedef enum { I2C_OK = 0, I2C_ERR_TIMEOUT, I2C_ERR_NACK } i2c_status_t;

void         i2c1_init(void);
i2c_status_t i2c1_write(uint8_t addr7, const uint8_t *data, uint16_t len);

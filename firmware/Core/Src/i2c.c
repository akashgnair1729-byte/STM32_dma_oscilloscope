/*
 * i2c.c
 *
 *  Created on: Dec 16, 2026
 *      Author: Akash
 */
#include "stm32f4xx.h"
#include "i2c.h"

#define I2C_TIMEOUT 100000U

void i2c1_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;

    /* PB8 = SCL, PB9 = SDA: alternate function 4, open-drain */
    GPIOB->MODER   &= ~((3U << 16) | (3U << 18));
    GPIOB->MODER   |=  ((2U << 16) | (2U << 18));
    GPIOB->OTYPER  |=  (1U << 8) | (1U << 9);
    GPIOB->OSPEEDR |=  (3U << 16) | (3U << 18);
    GPIOB->PUPDR   &= ~((3U << 16) | (3U << 18));
    GPIOB->PUPDR   |=  ((1U << 16) | (1U << 18));
    GPIOB->AFR[1]  &= ~((0xFU << 0) | (0xFU << 4));
    GPIOB->AFR[1]  |=  ((4U << 0) | (4U << 4));

    I2C1->CR1  |= I2C_CR1_SWRST;
    I2C1->CR1  &= ~I2C_CR1_SWRST;
    I2C1->CR2   = 16;     /* APB1 clock = 16 MHz */
    I2C1->CCR   = 80;     /* 100 kHz: 16 MHz / (2 x 100 kHz) */
    I2C1->TRISE = 17;     /* 16 + 1 */
    I2C1->CR1  |= I2C_CR1_PE;
}

i2c_status_t i2c1_write(uint8_t addr7, const uint8_t *data, uint16_t len)
{
    i2c_status_t st = I2C_OK;
    uint32_t t, tmp;

    t = I2C_TIMEOUT;
    while (I2C1->SR2 & I2C_SR2_BUSY) { if (--t == 0) return I2C_ERR_TIMEOUT; }

    I2C1->CR1 |= I2C_CR1_START;
    t = I2C_TIMEOUT;
    while (!(I2C1->SR1 & I2C_SR1_SB)) { if (--t == 0) { st = I2C_ERR_TIMEOUT; goto stop; } }

    I2C1->DR = (uint8_t)(addr7 << 1);            /* write direction */
    t = I2C_TIMEOUT;
    while (!(I2C1->SR1 & (I2C_SR1_ADDR | I2C_SR1_AF))) {
        if (--t == 0) { st = I2C_ERR_TIMEOUT; goto stop; }
    }
    if (I2C1->SR1 & I2C_SR1_AF) {                /* no ACK: nobody at that address */
        I2C1->SR1 &= ~I2C_SR1_AF;
        st = I2C_ERR_NACK;
        goto stop;
    }
    tmp = I2C1->SR1; tmp = I2C1->SR2; (void)tmp; /* reading both clears ADDR */

    for (uint16_t i = 0; i < len; i++) {
        t = I2C_TIMEOUT;
        while (!(I2C1->SR1 & I2C_SR1_TXE)) { if (--t == 0) { st = I2C_ERR_TIMEOUT; goto stop; } }
        I2C1->DR = data[i];
    }
    if (len > 0) {
        t = I2C_TIMEOUT;
        while (!(I2C1->SR1 & I2C_SR1_BTF)) { if (--t == 0) { st = I2C_ERR_TIMEOUT; break; } }
    }

stop:
    I2C1->CR1 |= I2C_CR1_STOP;
    return st;
}


/*
 * crc16.h
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */

#include <stdint.h>

/* CRC-16/CCITT-FALSE: poly 0x1021, init 0xFFFF. Check value for "123456789" is 0x29B1 */
static inline uint16_t crc16_update(uint16_t crc, uint8_t b)
{
    crc ^= (uint16_t)((uint16_t)b << 8);
    for (int i = 0; i < 8; i++)
        crc = (crc & 0x8000U) ? (uint16_t)((crc << 1) ^ 0x1021U) : (uint16_t)(crc << 1);
    return crc;
}

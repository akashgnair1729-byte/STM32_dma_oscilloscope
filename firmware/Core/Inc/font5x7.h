/*
 * font5x7.h
 *
 *  Created on: Dec 16, 2026
 *      Author: Akash
 */

#include <stdint.h>

/* returns 5 column bytes for the character, or 0 if not in the font */
const uint8_t *font5x7_get(char c);

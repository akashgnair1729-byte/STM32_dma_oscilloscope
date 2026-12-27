/*
 * frame.h
 *
 *  Created on: Dec 22, 2026
 *      Author: Akash
 */

#include <stdint.h>

int      frame_send_waveform(uint32_t fs_hz);   /* 1 if queued, 0 if skipped */
uint32_t frame_dropped(void);

#ifndef BUZZER_H
#define BUZZER_H

#include <stdbool.h>
#include <stdint.h>

bool buzzer_init(void);
/* Frequency in hundredths of hertz, scaled by 2^(octave - 5). */
void buzzer_play(uint32_t base_centihz, uint8_t octave);
void buzzer_stop(void);

#endif

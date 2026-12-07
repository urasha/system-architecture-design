#ifndef MUSIC_H
#define MUSIC_H

#include <stdint.h>

void music_print_settings(void);
void music_command(uint8_t symbol, uint32_t now_ms);
void music_update(uint32_t now_ms);
void music_stop(void);

#endif

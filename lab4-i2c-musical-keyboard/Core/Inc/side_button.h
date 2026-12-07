#ifndef SIDE_BUTTON_H
#define SIDE_BUTTON_H

#include <stdbool.h>
#include <stdint.h>

bool side_button_init(uint32_t now_ms);
bool side_button_press_event(uint32_t now_ms);

#endif

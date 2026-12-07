#ifndef KEYPAD_H
#define KEYPAD_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    KEYPAD_EVENT_NONE,
    KEYPAD_EVENT_PRESSED,
    KEYPAD_EVENT_ONLINE,
    KEYPAD_EVENT_OFFLINE
} KeypadEventType;

typedef struct {
    KeypadEventType type;
    uint8_t code;
} KeypadEvent;

bool keypad_init(void);
KeypadEvent keypad_update(uint32_t now_ms);

#endif

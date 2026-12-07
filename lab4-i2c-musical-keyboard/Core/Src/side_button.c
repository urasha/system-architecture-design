#include "side_button.h"

#include "button.h"
#include "custom_gpio.h"

enum { SIDE_PIN = 15U, DEBOUNCE_MS = 30U };
static Button button;

static bool is_pressed(void)
{
    return !custom_gpio_read_pin(GPIOC, SIDE_PIN);
}

bool side_button_init(uint32_t now_ms)
{
    const CustomGpioConfig config = {
        .mode = CUSTOM_GPIO_MODE_INPUT,
        .pull = CUSTOM_GPIO_NO_PULL
    };
    if (!custom_gpio_init(GPIOC, (uint16_t)(1U << SIDE_PIN), &config)) {
        return false;
    }
    button_init(&button, is_pressed(), now_ms, DEBOUNCE_MS);
    return true;
}

bool side_button_press_event(uint32_t now_ms)
{
    return button_update(&button, is_pressed(), now_ms).type == BUTTON_EVENT_PRESSED;
}

#include "main.h"

#include "buzzer.h"
#include "clock.h"
#include "keypad.h"
#include "music.h"
#include "side_button.h"
#include "uart_driver.h"

#include <stdio.h>
#include <string.h>

static void print_mode(bool test_mode)
{
    const char *message = test_mode ? "Режим: тест клавиатуры\r\n"
        : "Режим: музыкальная клавиатура\r\n";
    (void)uart_write(message, strlen(message));
}

static void handle_key(uint8_t code, bool test_mode, uint32_t now_ms)
{
    if (test_mode) {
        char line[40];
        (void)snprintf(line, sizeof(line), "Код кнопки: %u\r\n", (unsigned)code);
        (void)uart_write(line, strlen(line));
        return;
    }

    static const uint8_t commands[12] = {
        '1', '2', '3', '4', '5', '6', '7', '+', '-', 'A', 'a', '\r'
    };
    music_command(commands[code - 1U], now_ms);
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    if (!buzzer_init() || !uart_init() || !keypad_init()
        || !side_button_init(HAL_GetTick())) {
        Error_Handler();
    }

    bool test_mode = true;
    print_mode(test_mode);
    while (1) {
        const uint32_t now_ms = HAL_GetTick();
        music_update(now_ms);
        if (side_button_press_event(now_ms)) {
            test_mode = !test_mode;
            music_stop();
            print_mode(test_mode);
            if (!test_mode) {
                music_print_settings();
            }
        }

        const KeypadEvent event = keypad_update(now_ms);
        switch (event.type) {
        case KEYPAD_EVENT_PRESSED:
            handle_key(event.code, test_mode, HAL_GetTick());
            break;
        case KEYPAD_EVENT_ONLINE: {
            static const char message[] = "I2C: PCA9538 подключён\r\n";
            (void)uart_write(message, sizeof(message) - 1U);
            break;
        }
        case KEYPAD_EVENT_OFFLINE: {
            static const char message[] = "I2C: ошибка связи с PCA9538\r\n";
            (void)uart_write(message, sizeof(message) - 1U);
            break;
        }
        case KEYPAD_EVENT_NONE:
            break;
        }
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}

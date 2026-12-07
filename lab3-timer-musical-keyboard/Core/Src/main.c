#include "main.h"

#include "buzzer.h"
#include "clock.h"
#include "music.h"
#include "uart_driver.h"

int main(void)
{
    HAL_Init();
    SystemClock_Config();
    if (!buzzer_init() || !uart_init()) {
        Error_Handler();
    }
    static const char greeting[] = "Музыкальная клавиатура: 1–7, +, -, A, a, Enter\r\n";
    (void)uart_write(greeting, sizeof(greeting) - 1U);
    music_print_settings();

    bool previous_cr = false;
    while (1) {
        const uint32_t now_ms = HAL_GetTick();
        music_update(now_ms);

        /* Leave room for both a command reply and the next scale note. */
        if (uart_tx_free() < 256U) {
            continue;
        }
        if (uart_take_rx_error()) {
            static const char error[] = "Ошибка приёма UART\r\n";
            (void)uart_write(error, sizeof(error) - 1U);
            previous_cr = false;
        }
        uint8_t byte;
        if (!uart_read_byte(&byte)) {
            continue;
        }
        const bool crlf_tail = byte == '\n' && previous_cr;
        previous_cr = byte == '\r';
        if (!crlf_tail) {
            music_command(byte == '\n' ? '\r' : byte, now_ms);
        }
    }
}

void Error_Handler(void)
{
    __disable_irq();
    while (1) {
    }
}

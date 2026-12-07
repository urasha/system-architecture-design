#include "music.h"

#include "buzzer.h"
#include "uart_driver.h"

#include <stdio.h>
#include <string.h>

enum {
    NOTE_COUNT = 7U,
    OCTAVE_MIN = 1U,
    OCTAVE_MAX = 9U,
    DURATION_MIN_MS = 100U,
    DURATION_MAX_MS = 5000U,
    DURATION_STEP_MS = 100U
};

typedef struct {
    const char *name;
    uint32_t centihz;
} Note;

static const Note notes[NOTE_COUNT] = {
    {"До", 26163U}, {"Ре", 29367U}, {"Ми", 32963U}, {"Фа", 34923U},
    {"Соль", 39200U}, {"Ля", 44000U}, {"Си", 49388U}
};

typedef enum {
    PLAYBACK_IDLE,
    PLAYBACK_NOTE,
    PLAYBACK_SCALE
} Playback;

static uint8_t octave = 5U;
static uint32_t duration_ms = 1000U;
static Playback playback;
static uint8_t current_note;
static uint8_t playing_octave;
static uint32_t playing_duration_ms;
static uint32_t note_started_ms;

void music_print_settings(void)
{
    char line[128];
    (void)snprintf(line, sizeof(line), "Октава %u/9, длительность %lu.%lu с\r\n",
        (unsigned)octave, (unsigned long)(duration_ms / 1000U),
        (unsigned long)(duration_ms % 1000U / 100U));
    (void)uart_write(line, strlen(line));
}

static void play_current_note(void)
{
    const Note *note = &notes[current_note];
    buzzer_play(note->centihz, playing_octave);

    char line[128];
    (void)snprintf(line, sizeof(line), "%s, октава %u/9, длительность %lu.%lu с\r\n",
        note->name, (unsigned)playing_octave,
        (unsigned long)(playing_duration_ms / 1000U),
        (unsigned long)(playing_duration_ms % 1000U / 100U));
    (void)uart_write(line, strlen(line));
}

void music_stop(void)
{
    buzzer_stop();
    playback = PLAYBACK_IDLE;
}

void music_command(uint8_t symbol, uint32_t now_ms)
{
    if ((symbol >= '1' && symbol <= '7') || symbol == '\r') {
        playback = symbol == '\r' ? PLAYBACK_SCALE : PLAYBACK_NOTE;
        current_note = symbol == '\r' ? 0U : (uint8_t)(symbol - '1');
        playing_octave = octave;
        playing_duration_ms = duration_ms;
        note_started_ms = now_ms;
        play_current_note();
        return;
    }

    switch (symbol) {
    case '+':
        if (octave < OCTAVE_MAX) {
            ++octave;
        }
        break;
    case '-':
        if (octave > OCTAVE_MIN) {
            --octave;
        }
        break;
    case 'A':
        if (duration_ms < DURATION_MAX_MS) {
            duration_ms += DURATION_STEP_MS;
        }
        break;
    case 'a':
        if (duration_ms > DURATION_MIN_MS) {
            duration_ms -= DURATION_STEP_MS;
        }
        break;
    default: {
        char line[64];
        (void)snprintf(line, sizeof(line), "неверный символ (код 0x%02X)\r\n",
            (unsigned)symbol);
        (void)uart_write(line, strlen(line));
        return;
    }
    }
    music_print_settings();
}

void music_update(uint32_t now_ms)
{
    if (playback == PLAYBACK_IDLE || now_ms - note_started_ms < playing_duration_ms) {
        return;
    }

    if (playback == PLAYBACK_SCALE && current_note + 1U < NOTE_COUNT) {
        ++current_note;
        note_started_ms = now_ms;
        play_current_note();
    } else {
        music_stop();
    }
}

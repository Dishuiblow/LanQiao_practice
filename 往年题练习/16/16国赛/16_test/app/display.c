#include "display.h"
#include "bsp.h"
#include "lcd.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#define WIDTH 20

static char cache[7][WIDTH];

static void line(unsigned row, const char *format, ...)
{
    char text[WIDTH + 1];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof text, format, args);
    va_end(args);

    size_t used = strlen(text);
    memset(text + used, ' ', WIDTH - used);
    text[WIDTH] = '\0';
    if (memcmp(text, cache[row], WIDTH) != 0) {
        LCD_DisplayStringLine(row * Line1, (uint8_t *)text);
        memcpy(cache[row], text, WIDTH);
    }
}

/* A displayed tenth of a kHz is 100 Hz. Round once, including carries. */
static unsigned tenths(uint32_t hz)
{
    return (hz + 50U) / 100U;
}

static void record_lines(unsigned row, char prefix, const Record *record)
{
    if (record->count == 0) {
        line(row,     "  %cN=NA", prefix);
        line(row + 1, "  %cT=NA", prefix);
        return;
    }
    unsigned cf = tenths(record->hz);
    Timestamp t = record->when;
    line(row, "  %cN=%lu", prefix, (unsigned long)record->count);
    line(row + 1, "  %cT=%u.%u@%02u:%02u:%02u", prefix, cf / 10, cf % 10,
         t.hour, t.minute, t.second);
}

void Display_Init(void)
{
    LCD_Init();
    LCD_SetBackColor(Black);
    LCD_SetTextColor(White);
}

void Display_Update(const DisplayState *state)
{
    static int previous = -1;
    static const char *const titles[] = {"IDLE", "PARA", "RECD", "OUTP", "OUTP", "OUTP"};
    if (previous != (int)state->page) {
        LCD_Clear(Black);
        memset(cache, 0, sizeof cache);
        previous = state->page;
        line(1, "       %s", titles[state->page]);
    }

    switch (state->page) {
    case IDLE: {
        Timestamp t = Clock_Read();
        line(3, "     UN:%s", state->input);
        line(5, "     %02u-%02u-%02u", t.year, t.month, t.day);
        line(6, "     %02u:%02u:%02u", t.hour, t.minute, t.second);
        break;
    }
    case PARA:
        line(3, "     F:%uKHz", state->edit.khz);
        line(4, "     D:%u%%", state->edit.duty);
        line(5, "     T:%u", state->edit.seconds);
        line(6, "     CH:PA%u", state->edit.pin);
        break;
    case RECD:
        record_lines(3, 'S', &state->success);
        record_lines(5, 'F', &state->failure);
        break;
    case OUTP_RUN: {
        unsigned of = tenths(state->output_hz);
        unsigned cf = tenths(IC_GetFreqHz());
        line(3, "     T:%02u", state->remaining);
        line(4, "     OF:%u.%uKHz", of / 10, of % 10);
        line(5, "     OD:%u%%", state->active.duty);
        line(6, "     CF:%u.%uKHz", cf / 10, cf % 10);
        break;
    }
    case OUTP_FAIL:
        line(3, "       FAIL");
        line(4, "      RETRY:%u", 4U - state->failures);
        break;
    case OUTP_LOCK:
        line(3, "       LOCK");
        line(4, "      RETRY:0");
        line(5, "      WAIT:%02u", state->remaining);
        break;
    }
}

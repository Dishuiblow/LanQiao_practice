#include "key.h"
#include "main.h"

typedef struct {
    GPIO_TypeDef *port;
    uint16_t pin;
    bool down;
    bool ignore;
    uint8_t changed;
    uint16_t held;
} Key;

static Key keys[] = {
    {GPIOB, GPIO_PIN_0, false, false, 0, 0},
    {GPIOB, GPIO_PIN_1, false, false, 0, 0},
    {GPIOB, GPIO_PIN_2, false, false, 0, 0},
    {GPIOA, GPIO_PIN_0, false, false, 0, 0}
};
static volatile uint8_t events;
static volatile bool call_light;

void Key_Scan10ms(void)
{
    for (unsigned i = 0; i < 4; ++i) {
        Key *k = &keys[i];
        bool pressed = HAL_GPIO_ReadPin(k->port, k->pin) == GPIO_PIN_RESET;
        uint8_t bit = 1U << i;

        if (pressed != k->down) {
            /* First sample plus two complete 10 ms intervals. */
            if (++k->changed < 3) {
                continue;
            }
            k->down = pressed;
            if (pressed) {
                k->held = 0;
                if (!k->ignore) {
                    events |= bit;
                }
            } else {
                if (bit == B2_DOWN && !k->ignore && k->held <= 200) {
                    events |= B2_SHORT;
                }
                k->ignore = false;
            }
        } else if (!pressed) {
            k->ignore = false;
        } else if (!k->ignore) {
            if (bit == B2_DOWN && k->held < 301) {
                ++k->held;
                if (k->held == 201) {
                    events |= B2_LONG_2S;
                } else if (k->held == 301) {
                    events |= B2_LONG_3S;
                }
            } else if (bit == B4_DOWN) {
                k->held = (k->held + 1U) % 40U;
            }
        }
        k->changed = 0;
    }
    call_light = keys[3].down && !keys[3].ignore && keys[3].held < 20;
}

uint8_t Key_Events(void)
{
    __disable_irq();
    uint8_t pending = events;
    events = 0;
    __enable_irq();
    return pending;
}

/* Do not interpret a held key as a new press on the next page. */
void Key_Reset(void)
{
    __disable_irq();
    for (unsigned i = 0; i < 4; ++i) {
        keys[i].ignore = keys[i].down || keys[i].changed != 0;
    }
    events = 0;
    call_light = false;
    __enable_irq();
}

bool Key_CallLight(void)
{
    return call_light;
}

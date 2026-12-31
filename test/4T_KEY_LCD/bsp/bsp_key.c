#include "bsp_key.h"

static key_t keys[2]=
{
    {GPIOB,GPIO_PIN_1},
    {GPIOB,GPIO_PIN_2}
};

static uint8_t KEY_Read (key_t *k)
{
    return HAL_GPIO_ReadPin (k->port,k->pin) == GPIO_PIN_RESET;
}

static void KEY_Debounce(key_t *k)
{
    uint8_t pressed = KEY_Read(k);

    if (pressed != k->state)
    {
        k->count++;

        if (k->count >= KEY_DEBOUNCE_COUNT)
        {
            k->count = 0;
            k->state = pressed;

            if (pressed)
            {
                k->down = 1;
            }
        }
    }
    else
    {
        k->count = 0;
    }
}

void KEY_scan(void)
{
    static uint32_t last_time = 0;
    uint32_t now = HAL_GetTick();

    if (now - last_time < KEY_SCAN_TIME)
    {
        return ;
    }

    last_time = now;

    for (uint8_t i = 0; i < 2 ; i++)
    {
        KEY_Debounce(&keys[i]);
    }
}

uint8_t KEY_GetDown(uint8_t id)
{
    if (id != KEY2 && id != KEY3)
    {
        return 0;
    }

    key_t *k = &keys[id - KEY2];

    if (k->down)
    {
        k->down = 0;
        return 1;
    }

    return 0;
}

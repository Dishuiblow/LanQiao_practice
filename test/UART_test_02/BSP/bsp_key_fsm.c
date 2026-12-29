#include "bsp_key_fsm.h"

static key_t keys[4]=
{
    {GPIOB,GPIO_PIN_0},
    {GPIOB,GPIO_PIN_1},
    {GPIOB,GPIO_PIN_2},
    {GPIOA,GPIO_PIN_0}
};

static void Key_Debounce(key_t *k)
{
    uint8_t pressed = (HAL_GPIO_ReadPin(k->port,k->pin) == GPIO_PIN_RESET);
    if(pressed != k->state)
    {
        k->count ++;
        if(k->count >= KEY_DEBOUNCE_COUNT)
        {
            k->count = 0;
            k->state = pressed;
        }
    }
    else
    {
        k->count = 0;
    }
}

static void Key_FSM(key_t *k,uint32_t now)
{
    switch (k->fsm)
    {
        case key_idle:
        {
            if(k->state)
            {
                k->down = 1;
                k->press_time = now;
                k->fsm = key_pressed;
            }
            break;
        }
        case key_pressed:
        {
            if(!k->state)
            {
                k->up = 1;
                if(now - k->press_time >= KEY_LONG_TIME)
                {
                    k->long_press = 1;
                }
                else
                {
                    k->short_press = 1;
                }
                k->fsm = key_idle;
            }
            else if(now - k->press_time >= KEY_LONG_TIME)
            {
                k->long_press = 1;
                k->fsm = key_long_pressed;
            }
            break;
        }
        case key_long_pressed:
        {
            if(!k->state)
            {
                k->up = 1;
                k->fsm = key_idle;
            }
            break;
        }
        default :
        {
            k->fsm = key_idle;
            break;
        }
    }
}

void KEY_Scan(void)
{
    static uint32_t last_time = 0;

    uint32_t now = HAL_GetTick();

    if(now - last_time < KEY_SCAN_TIME)
    {
        return;
    }

    last_time = now;

    for(uint8_t i = 0; i < 4; i++)
    {
        key_t *k = &keys[i];

        Key_Debounce(k);

        Key_FSM(k, now);
    }
}

uint8_t KEY_Getshort(uint8_t id)
{
    if(id < 1 || id > 4)
        return 0;

    key_t *k = &keys[id - 1];

    if(k->short_press)
    {
        k->short_press = 0;
        return 1;
    }

    return 0;
}

uint8_t KEY_Getlong(uint8_t id)
{
    if(id < 1 || id > 4)
        return 0;

    key_t *k = &keys[id - 1];

    if(k->long_press)
    {
        k->long_press = 0;
        return 1;
    }

    return 0;
}

uint8_t KEY_GetDown(uint8_t id)
{
    if(id < 1 || id > 4)
        return 0;

    key_t *k = &keys[id - 1];

    if(k->down)
    {
        k->down = 0;
        return 1;
    }

    return 0;
}

uint8_t KEY_GetUp(uint8_t id)
{
    if(id < 1 || id > 4)
        return 0;

    key_t *k = &keys[id - 1];

    if(k->up)
    {
        k->up = 0;
        return 1;
    }

    return 0;
}

uint8_t KEY_GetHold(uint8_t id)
{
    if(id < 1 || id > 4)
        return 0;

    return keys[id - 1].state;
}

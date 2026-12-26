#include "bsp_key.h"

typedef struct
{
    GPIO_TypeDef *Port;
    uint16_t pin;
    //消抖
    uint8_t state;
    uint8_t count;
    //事件
    uint8_t down;
    uint8_t up;
    uint8_t short_event;
    uint8_t long_event;
    //长按计时
    uint32_t press_time;
    uint8_t long_sent;
}key_t;

static key_t keys[4]=
{
    {GPIOB,GPIO_PIN_0},
    {GPIOB,GPIO_PIN_1},
    {GPIOB,GPIO_PIN_2},
    {GPIOA,GPIO_PIN_0}
};

void KEY_Scan(void)
{
    static uint32_t last_time = 0;
    uint32_t now = HAL_GetTick();

    if(now - last_time < KEY_Scan_Time)
    {
        return;
    }
    last_time = now;

    for(uint8_t i = 0; i < 4; i++)
    {
        key_t *k = &keys[i];
        uint8_t pressed = (HAL_GPIO_ReadPin(k->Port,k->pin) == GPIO_PIN_RESET);
        if(pressed != k->state)
        {
            k->count++;
            if(k->count >= KEY_Debounce_Count)
            {
                k->count = 0;
                k->state = pressed;
                //确认按下
                if(pressed)
                {
                    k->down = 1;
                    k->press_time = now;
                    k->long_sent = 0;
                }
                //确认按下
                else
                {
                    k->up = 1;
                    if(!k->long_sent)
                    {
                        if(now - k->press_time >= KEY_Long_Time)
                        {
                            k->long_event = 1;
                            k->long_sent = 1;
                        }
                        else
                        {
                            k->short_event = 1;
                        }
                    }
                }
            }
        }
        else
        {
            k->count = 0;
        }
        if(k->state && !k->long_sent && now - k->press_time >= KEY_Long_Time)
        {
            k->long_event = 1;
            k->long_sent = 1;
        }
    }
}

uint8_t KEY_Getshort(uint8_t id)
{
    if(id < 1 || id > 4)
    {
        return 0;
    }

    key_t *k = &keys[id - 1];
    if(k->short_event)
    {
        k->short_event = 0;
        return 1;
    }
    return 0;
}

uint8_t KEY_Getlong(uint8_t id)
{
    if(id < 1 || id > 4)
    {
        return 0;
    }
    key_t *k = &keys[id - 1];
    if(k->long_event)
    {
        k->long_event = 0;
        return 1;
    }
    return 0;
}
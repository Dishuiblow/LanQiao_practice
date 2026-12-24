/**
 * @brief 只包含按键消抖，后续在其余任务中补充长按，固定时间按，双击等功能
 */
#include "bsp_key.h"

typedef struct
{
    GPIO_TypeDef *Port;
    uint16_t pin;
    uint8_t state;
    uint8_t count;
}key_t;

static key_t keys[4]=
{
    {GPIOB,GPIO_PIN_0,0,0},
    {GPIOB,GPIO_PIN_1,0,0},
    {GPIOB,GPIO_PIN_2,0,0},
    {GPIOA,GPIO_PIN_0,0,0}
};

uint8_t key_scan(void)
{
    static uint32_t last_time = 0;
    uint8_t key_value = key_none;

    if(HAL_GetTick() - last_time < 10)
    {
        return key_none;
    }
    last_time = HAL_GetTick();

    for(uint8_t i = 0; i < 4; i++)
    {
        uint8_t pressed = (HAL_GPIO_ReadPin(keys[i].Port,keys[i].pin) == GPIO_PIN_RESET);
        if(pressed != keys[i].state)
        {
            keys[i].count++;
            if(keys[i].count >= 3)
            {
                keys[i].count = 0;
                keys[i].state = pressed;

                if(pressed == 1)
                {
                    key_value = i+1;
                }
            }
        }
        else
        {
            keys[i].count = 0;
        }

    }
    return key_value;
}
#include "bsp_led.h"

/**
 * @brief LED显示函数
 * @param led 每一位对应一个LED，1亮0灭
 */
void LED_Display(uint8_t led)
{
    GPIOC->ODR = (GPIOC->ODR & 0x00FF)
               | ((uint32_t)(uint8_t)(~led) << 8);

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

/**
 * @brief 从左到右依次点亮，全部熄灭后循环
 */
void LED_Flow(void)
{
    static uint8_t led = 0;
    static uint32_t last_time = 0;

    if(HAL_GetTick() - last_time < 200)
    {
        return;
    }

    last_time = HAL_GetTick();

    if(led == LED_ALL)
    {
        led = LED_NONE;
    }
    else
    {
        led = (led >> 1) | LED8;
    }

    LED_Display(led);
}

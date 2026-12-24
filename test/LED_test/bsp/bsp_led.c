#include "bsp_led.h"

static uint8_t led = 0;
static uint32_t last_time = 0;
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
void LED_Reset(uint8_t first)
{
    led = first;               // 设置初始灯效
    last_time = HAL_GetTick(); // 重新开始计时
    LED_Display(led);          // 立即刷新LED
}
/**
 * @brief 从左到右依次点亮，全部熄灭后循环
 */
void LED_Flow(void)
{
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

void LED_Flash(void)
{
    if(HAL_GetTick() - last_time < 1000)
    {
        return;
    }
    last_time = HAL_GetTick();
    led ^= LED_ALL;
    LED_Display(led);
}
/*
void LED_Switch(void)
{
    static uint32_t last_time = 0;
    if(HAL_GetTick() - last_time < 200)
    {
        return;
    }
    last_time = HAL_GetTick();

    LED_Display(LED1 | LED3 | LED5 | LED7);
    HAL_Delay(200);
    LED_Display(LED2 | LED4 | LED6 | LED8);
}
*/
void LED_Switch(void)
{
    if(HAL_GetTick() - last_time < 200)
    {
        return;
    }

    last_time = HAL_GetTick();
    led ^= LED_ALL;
    LED_Display(led);
}
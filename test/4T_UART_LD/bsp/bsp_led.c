#include "bsp_led.h"

void LED_Display(uint8_t led)
{
    GPIOC->ODR = (GPIOC->ODR & 0x00FF)
               | ((uint32_t)(uint8_t)(~led) << 8);

    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

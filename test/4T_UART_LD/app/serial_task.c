#include "serial_task.h"
#include "usart.h"
#include "bsp_led.h"

static uint8_t rx_data;
static volatile uint8_t led_state = LED_NONE;
static volatile uint8_t flash_request = 0;
void Serial_Init(void)
{
    HAL_UART_Receive_IT(&huart2, &rx_data,1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2)
    {
        switch (rx_data)
        {
            case 'X':
                led_state ^= LED1;
                break;

            case 'Y':
                led_state ^= LED2;
                break;

            default:
                flash_request = 1;
                break;
        }

        HAL_UART_Receive_IT(&huart2, &rx_data, 1);
    }
}

void Serial_Task(void)
{
    static uint8_t last_led = LED_NONE;
    static uint8_t flashing = 0;
    static uint32_t start_ms = 0;
    uint8_t current_led = led_state;
    uint32_t elapsed ;

    if(flash_request)
    {
        flash_request = 0;
        start_ms = HAL_GetTick();
        flashing = 1;
    }

    if (flashing)
    {
        elapsed = HAL_GetTick() - start_ms;
        if(elapsed >= FLASH_DURATION_MS)
        {
            flashing = 0;
        }
        else if ((elapsed/FLASH_INTERVAL_MS)%2 == 0)
        {
            current_led |= LED3;
        }
    }

    if (last_led != current_led)
    {
        LED_Display(current_led);
        last_led = current_led;
    }
}
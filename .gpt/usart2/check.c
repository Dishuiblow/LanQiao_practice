#include "main.h"
extern UART_HandleTypeDef huart2;
#include "bsp_led.h"
static uint8_t rx_byte;
static volatile uint8_t requested_mode = '4';
static uint8_t active_mode = '4';
void check(void) {
LED_Reset(LED_NONE);
if (HAL_UART_Receive_IT(&huart2, &rx_byte, 1) != HAL_OK)
{
    Error_Handler();
}
while(1) {
uint8_t mode = requested_mode;
if (mode != active_mode)
{
    active_mode = mode;
    switch (mode)
    {
        case '1': LED_Reset(LED8); break;
        case '2': LED_Reset(LED1 | LED3 | LED5 | LED7); break;
        case '3': LED_Reset(LED_ALL); break;
        case '4': LED_Reset(LED_NONE); break;
    }
}

switch (active_mode)
{
    case '1': LED_Flow();   break;
    case '2': LED_Switch(); break;
    case '3': LED_Flash();  break;
    case '4': break;
}
}
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART2) return;

    if (rx_byte >= '1' && rx_byte <= '4')
    {
        requested_mode = rx_byte;
    }
    (void)HAL_UART_Receive_IT(huart, &rx_byte, 1);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2 && huart->RxState == HAL_UART_STATE_READY)
    {
        (void)HAL_UART_Receive_IT(huart, &rx_byte, 1);
    }
}

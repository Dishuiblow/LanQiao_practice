#include "bsp_serial.h"
#include "usart.h"

static uint8_t rx_byte;
static volatile uint8_t mode = '4';

void Serial_Init(void)
{
    if (HAL_UART_Receive_IT(&huart2, &rx_byte, 1) != HAL_OK)
    {
        Error_Handler();
    }
}

uint8_t Serial_GetMode(void)
{
    return mode;
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART2) return;

    if (rx_byte >= '1' && rx_byte <= '4')
    {
        mode = rx_byte;
    }

    HAL_UART_Receive_IT(huart, &rx_byte, 1);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2 && huart->RxState == HAL_UART_STATE_READY)
    {
        HAL_UART_Receive_IT(huart, &rx_byte, 1);
    }
}

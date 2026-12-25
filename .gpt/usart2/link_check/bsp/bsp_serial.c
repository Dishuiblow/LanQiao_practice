#include "bsp_serial.h"
#include "usart.h"

static uint8_t rx_data;
static volatile uint8_t mode = '4';

void serial_init(void)
{
    if(HAL_UART_Receive_IT(&huart2,&rx_data,1) != HAL_OK)
    {
        Error_Handler();
    }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if(huart->Instance == USART2)
    {
        if(rx_data >= '1' && rx_data <= '4')
        {
            mode = rx_data;
        }
        HAL_UART_Receive_IT(&huart2,&rx_data,1);
    }
}

uint8_t serial_getmode(void)
{
    return mode;
}
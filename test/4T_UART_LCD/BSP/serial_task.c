#include "serial_task.h"
#include "USART.h"
#include "lcd.h"

static uint8_t rx_data;
static volatile uint8_t lcd_state ;

void serial_init(void)
{
	HAL_UART_Receive_IT(&huart1,&rx_data,1);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	if(huart->Instance == USART1)
	{
		switch (rx_data)
		{
			case 'X':
				lcd_state = 1;
				break;
			default :
				lcd_state = 2;
				break;
		}
		HAL_UART_Receive_IT(&huart1,&rx_data,1);
	}
}

void serial_task(void)
{
	static uint8_t last_state = 0;
	uint8_t state = lcd_state;

	if(state == last_state)
	{
		return ;
	}

	last_state = lcd_state;

	switch(state)
	{
		case 1:
			LCD_DisplayStringLine(Line4,(uint8_t *)"     UART TEST     ");
			break;
		case 2:
			LCD_DisplayStringLine(Line4,(uint8_t *)"       ERROR        ");
	}
}

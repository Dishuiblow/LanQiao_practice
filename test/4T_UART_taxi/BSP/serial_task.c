/**
 * @file serial_task.c
 * @author liu
 * @brief 多字节串口解析
 * @version 0.1
 * @date 2027-01-02
 * 
 * @copyright Copyright (c) 2027
 * 
 */

#include "serial_task.h"
#include "usart.h"
#include "lcd.h"
#include <stdio.h>

#define QUEUE_SIZE 32u
static volatile uint8_t queue[QUEUE_SIZE];
static volatile uint8_t head, tail;
static uint8_t rx_data;

static void queue_result(uint8_t km)
{
    uint8_t next = (head + 1u) % QUEUE_SIZE;
    if (next != tail)
    {
        queue[head] = km;
        head = next;
    }
}

static void parse_byte(uint8_t ch)
{
    static unsigned km;
    static uint8_t digits, saw_cr, invalid;

    if (ch == '\n')
    {
        if (!invalid && saw_cr && km >= 1u && km <= 100u)
            queue_result((uint8_t)km);
        else
            queue_result(0);

        km = digits = saw_cr = invalid = 0;
    }
    else if (saw_cr)
    {
        invalid = 1;
    }
    else if (ch == '\r')
    {
        saw_cr = 1;
    }
    else if (ch >= '0' && ch <= '9' && digits < 3u)
    {
        km = km * 10u + (ch - '0');
        digits++;
    }
    else
    {
        invalid = 1;
    }
}
void serial_init(void)
{
    HAL_UART_Receive_IT(&huart1, &rx_data, 1);
}
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart != &huart1) return;
    parse_byte(rx_data);
    HAL_UART_Receive_IT(huart, &rx_data, 1);
}
static void taxi_show(unsigned km)
{
    char line[21];
    unsigned cents = 600u;
    if (km > 2u)
    {
        cents += (km - 2u) * 168u;
    }
    snprintf(line, sizeof(line), "      Kmeter:%-3u", km);
    LCD_DisplayStringLine(Line3, (uint8_t *)line);
    snprintf(line, sizeof(line), "      Total:%u.%02u  ",cents / 100u, cents % 100u);
    LCD_DisplayStringLine(Line4, (uint8_t *)line);
}

void serial_task(void)
{
    static const uint8_t error_msg[] = "ERROR\r\n";
    uint8_t km;

    if (head == tail) return;
    km = queue[tail];
    tail = (tail + 1u) % QUEUE_SIZE;

    if (km == 0)
    {
        HAL_UART_Transmit(&huart1, error_msg, sizeof(error_msg) - 1u, 50);
    }
    else
    {
        taxi_show(km);
    }
}


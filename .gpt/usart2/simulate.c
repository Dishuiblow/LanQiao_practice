#include "bsp_led.h"

#include "bsp_led.c"
static uint8_t rx_byte;
static volatile uint8_t requested_mode = '4';
static uint8_t active_mode = '4';
void start(void){LED_Reset(LED_NONE);
if (HAL_UART_Receive_IT(&huart2, &rx_byte, 1) != HAL_OK)
{
    Error_Handler();
}
}
void step(void){uint8_t mode = requested_mode;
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

void send_byte(uint8_t b) {
    assert(armed); *armed=b; armed=NULL; huart2.RxState=0;
    HAL_UART_RxCpltCallback(&huart2); assert(armed); step();
}
int main(void){
    start(); step(); assert(lamps==0);
    send_byte('1'); assert(lamps==128); tick=199; send_byte('1'); assert(lamps==128);
    tick=200; step(); assert(lamps==192);
    tick=201; send_byte('2'); assert(lamps==85);
    send_byte(13); send_byte(10); send_byte(1); send_byte('x'); assert(lamps==85);
    tick=401; step(); assert(lamps==170);
    send_byte('3'); assert(lamps==255); tick=1400; step(); assert(lamps==255);
    tick=1401; step(); assert(lamps==0); tick=2401; step(); assert(lamps==255);
    send_byte('4'); tick=6000; step(); assert(lamps==0);
    armed=NULL; huart2.RxState=0; HAL_UART_ErrorCallback(&huart2); send_byte('1'); assert(lamps==128);
    puts("PASS: startup, four modes, timings, duplicate/invalid input, RX rearm and error recovery");
}

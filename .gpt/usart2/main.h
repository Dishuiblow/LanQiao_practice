
#pragma once
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#define USART2 2
#define HAL_OK 0
#define HAL_UART_STATE_READY 0
#define GPIO_PIN_2 4
#define GPIO_PIN_SET 1
#define GPIO_PIN_RESET 0
#define GPIOD 4
typedef struct { int Instance, RxState; } UART_HandleTypeDef;
UART_HandleTypeDef huart2={2,0};
static uint8_t *armed;
static int HAL_UART_Receive_IT(UART_HandleTypeDef *h,uint8_t *p,int n){
    assert(h==&huart2 && n==1 && !armed); armed=p; h->RxState=1; return 0;
}
static void Error_Handler(void){assert(0);}
static struct {uint32_t ODR;} port;
#define GPIOC (&port)
static uint32_t tick;
static uint32_t HAL_GetTick(void){return tick;}
static uint8_t lamps;
static void HAL_GPIO_WritePin(int p,int pin,int val){
    assert(p==GPIOD && pin==4); if(val) lamps=(uint8_t)~(port.ODR>>8);
}

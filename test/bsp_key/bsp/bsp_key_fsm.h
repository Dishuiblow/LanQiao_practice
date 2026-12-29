#ifndef BSP_KEY_FSM_H
#define BSP_KEY_FSM_H

#include "main.h"

#define KEY_SCAN_TIME       10
#define KEY_DEBOUNCE_COUNT   3
#define KEY_LONG_TIME     2000

typedef enum
{
    key_idle = 0,
    key_pressed,
    key_long_pressed
}key_state;

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t state;
    uint8_t count;
    key_state fsm;
    uint32_t press_time;
    uint8_t down;
    uint8_t up;
    uint8_t short_press;
    uint8_t long_press;
}key_t;

void KEY_Scan(void);
void Key_Debounce(key_t *k);
void Key_FSM(key_t *k,uint32_t now);


#endif
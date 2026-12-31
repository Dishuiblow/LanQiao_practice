#ifndef BSP_KEY_H
#define BSP_KEY_H

#include "main.h"

#define KEY_SCAN_TIME 10
#define KEY_DEBOUNCE_COUNT 3
#define KEY2 2
#define KEY3 3

typedef struct
{
    GPIO_TypeDef *port;
    uint16_t pin;
    uint8_t state;
    uint8_t count;
    uint8_t down;
}key_t;

void KEY_scan(void);
uint8_t KEY_GetDown(uint8_t id);

#endif
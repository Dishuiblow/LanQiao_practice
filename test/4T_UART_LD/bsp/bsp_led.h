#ifndef BSP_LED_H
#define BSP_LED_H

#include "main.h"

#define LED1 (1<<0)
#define LED2 (1<<1)
#define LED3 (1<<2)
#define LED4 (1<<3)
#define LED5 (1<<4)
#define LED6 (1<<5)
#define LED7 (1<<6)
#define LED8 (1<<7)
#define LED_ALL 0xFF 
#define LED_NONE 0x00

void LED_Display(uint8_t led);

#endif

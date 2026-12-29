/**
 * @brief 规定1为亮，0为灭，不按照实际硬件接线设置变量
 */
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

#define LED_NONE 0x00
#define LED_ALL 0xFF 

typedef enum
{
    LED_MODE_OFF,
    LED_MODE_ON,
    LED_MODE_FLASH,
    LED_MODE_FLOW

} LED_Mode_t;

void LED_Display(uint8_t led);
void LED_Flow(void);
void LED_Flash(void);
void LED_Switch(void);
void LED_Reset(uint8_t first);

#endif
#ifndef BSP_H
#define BSP_H

#include <stdbool.h>
#include "app.h"

void BSP_Init(void);
void LED_SetMask(uint8_t mask);
void ADC_Update(void);
char ADC_MapChar(uint8_t value);
char ADC_InputChar(void);
int16_t ADC_TrimHz(void);
uint32_t IC_GetFreqHz(void);
bool PWM_Start(uint8_t pin, uint32_t hz, uint8_t duty);
void PWM_Stop(void);
Timestamp Clock_Read(void);
bool Clock_SetTime(uint8_t hour, uint8_t minute, uint8_t second);
bool Clock_SetDate(uint8_t year, uint8_t month, uint8_t day);

#endif

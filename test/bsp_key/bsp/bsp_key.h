#ifndef BSP_KEY_H
#define BSP_KEY_H

#include "main.h"

#define KEY_Scan_Time 10
#define KEY_Debounce_Count 3
#define KEY_Long_Time 3000   //根据题意只需修改此处长按时间

void KEY_Scan(void);
uint8_t KEY_Getshort(uint8_t id);
uint8_t KEY_Getlong(uint8_t id);

#endif
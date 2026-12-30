#ifndef SERIAL_TASK_H
#define SERIAL_TASK_H

#include "main.h"

#define FLASH_INTERVAL_MS 100
#define FLASH_DURATION_MS 5000

void Serial_Init(void);
void Serial_Task(void);

#endif
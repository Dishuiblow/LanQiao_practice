#ifndef SERIAL_H
#define SERIAL_H

#include <stdbool.h>
#include "app.h"

void Serial_Init(void);
void Serial_Process(void);
bool Serial_Verify(const char *input, Timestamp when);

#endif

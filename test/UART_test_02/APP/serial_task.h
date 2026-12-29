#ifndef SERIAL_TASK_H
#define SERIAL_TASK_H

#include "main.h"
#define SEND_PERIOD_MS 200

typedef enum
{
    Tx_IDLE,
    Tx_ONCE,
    Tx_Repeat
}TxMode_t;
void serial_task(void);

#endif
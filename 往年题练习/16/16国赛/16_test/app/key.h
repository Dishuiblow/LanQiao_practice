#ifndef KEY_H
#define KEY_H

#include <stdbool.h>
#include <stdint.h>

enum {
    B1_DOWN = 1, B2_DOWN = 2, B3_DOWN = 4, B4_DOWN = 8,
    B2_SHORT = 16, B2_LONG_2S = 32, B2_LONG_3S = 64
};

void Key_Scan10ms(void);
uint8_t Key_Events(void);
void Key_Reset(void);
bool Key_CallLight(void);

#endif

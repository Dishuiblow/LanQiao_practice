#ifndef APP_H
#define APP_H

#include <stdint.h>
#include <stdbool.h>

#define PASSWORD_MAX 10
#define PASSWORD_CHARS "0123456789ABCDEFXYZ@#$%&=+"

typedef enum { IDLE, PARA, RECD, OUTP_RUN, OUTP_FAIL, OUTP_LOCK } Page;
typedef enum { FIELD_F, FIELD_D, FIELD_T, FIELD_CH } Field;

typedef struct {
    uint8_t khz;
    uint8_t duty;
    uint8_t seconds;
    uint8_t pin;
} Parameters;

typedef struct {
    uint8_t year, month, day;
    uint8_t hour, minute, second;
} Timestamp;

typedef struct {
    uint32_t count;
    uint32_t hz;
    Timestamp when;
} Record;

typedef struct {
    Page page;
    Field field;
    Parameters active, edit;
    char input[PASSWORD_MAX + 1];
    uint8_t failures;
    uint8_t remaining;
    uint32_t output_hz;
    Record success, failure;
} DisplayState;

void App_Init(void);
void App_Run(void);
bool App_RemoteStart(uint8_t pin, uint32_t hz, uint8_t duty, uint8_t seconds);

#endif

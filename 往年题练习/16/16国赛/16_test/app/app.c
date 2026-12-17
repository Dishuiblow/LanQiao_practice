#include "app.h"
#include "bsp.h"
#include "display.h"
#include "key.h"
#include "serial.h"
#include "tim.h"
#include <string.h>

#define TICKS_PER_SECOND 100U

static DisplayState ui = {
    .page = IDLE,
    .active = {10, 20, 5, 6}
};
static volatile uint32_t ticks;
static volatile bool refresh;
static uint32_t page_start;
static uint8_t page_seconds;
static uint32_t remote_start;
static uint8_t remote_seconds;

void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *timer)
{
    if (timer->Instance == TIM6) {
        Key_Scan10ms();
        if (++ticks % 10U == 0) {
            refresh = true;
        }
    }
}

static void show(Page page, uint8_t seconds)
{
    Key_Reset();
    ui.page = page;
    ui.remaining = seconds;
    page_seconds = seconds;
    page_start = ticks;
}

static void tune_local(void)
{
    ui.output_hz = ui.active.khz * 1000 + ADC_TrimHz();
    if (!remote_seconds) {
        PWM_Start(ui.active.pin, ui.output_hz, ui.active.duty);
    }
}

bool App_RemoteStart(uint8_t pin, uint32_t hz, uint8_t duty, uint8_t seconds)
{
    if (!PWM_Start(pin, hz, duty)) {
        return false;
    }
    remote_start = ticks;
    remote_seconds = seconds;
    return true;
}

static void submit(void)
{
    Timestamp when = Clock_Read();
    uint32_t cf = IC_GetFreqHz();
    bool success = Serial_Verify(ui.input, when);
    Record *record = success ? &ui.success : &ui.failure;
    ++record->count;
    record->hz = cf;
    record->when = when;

    ui.input[0] = '\0';
    remote_seconds = 0;
    if (success) {
        ui.failures = 0;
        tune_local();
        show(OUTP_RUN, ui.active.seconds);
    } else {
        PWM_Stop();
        if (++ui.failures == 4) {
            show(OUTP_LOCK, 10);
        } else {
            show(OUTP_FAIL, 3);
        }
    }
}

static void adjust(int direction)
{
    Parameters *p = &ui.edit;
    switch (ui.field) {
    case FIELD_F:
        /* Even with +500 Hz trim, leave at least 50 clocks per cycle. */
        if ((direction > 0 && p->khz < 19) || (direction < 0 && p->khz > 1)) {
            p->khz += direction;
        }
        break;
    case FIELD_D:
        if ((direction > 0 && p->duty < 95) || (direction < 0 && p->duty > 5)) {
            p->duty += 5 * direction;
        }
        break;
    case FIELD_T:
        if ((direction > 0 && p->seconds < 99) || (direction < 0 && p->seconds > 1)) {
            p->seconds += direction;
        }
        break;
    case FIELD_CH:
        p->pin = p->pin == 6 ? 7 : 6;
        break;
    }
}

static void handle_keys(uint8_t keys)
{
    switch (ui.page) {
    case IDLE:
        if (keys & B1_DOWN) {
            ui.edit = ui.active;
            ui.field = FIELD_F;
            show(PARA, 0);
        } else if (keys & B2_LONG_2S) {
            ui.input[0] = '\0';
        } else if (keys & B2_SHORT) {
            size_t n = strlen(ui.input);
            if (n < PASSWORD_MAX) {
                ui.input[n] = ADC_InputChar();
                ui.input[n + 1] = '\0';
            }
        } else if (keys & B3_DOWN) {
            submit();
        }
        break;
    case PARA:
        if (keys & B1_DOWN) {
            ui.active = ui.edit;
            show(RECD, 0);
        } else if (keys & B2_DOWN) {
            ui.field = (Field)((ui.field + 1) % 4);
        } else if (keys & (B3_DOWN | B4_DOWN)) {
            adjust((keys & B3_DOWN) ? 1 : -1);
        }
        break;
    case RECD:
        if (keys & B1_DOWN) {
            show(IDLE, 0);
        } else if (keys & B2_LONG_3S) {
            memset(&ui.success, 0, sizeof ui.success);
            memset(&ui.failure, 0, sizeof ui.failure);
        }
        break;
    case OUTP_RUN:
        if (keys & B2_DOWN) {
            remote_seconds = 0;
            PWM_Stop();
            show(IDLE, 0);
        }
        break;
    case OUTP_FAIL:
    case OUTP_LOCK:
        break;
    }
}

static void countdowns(uint32_t now)
{
    if (page_seconds) {
        uint32_t elapsed = (now - page_start) / TICKS_PER_SECOND;
        if (elapsed < page_seconds) {
            ui.remaining = page_seconds - elapsed;
        } else {
            if (ui.page == OUTP_LOCK) {
                ui.failures = 0;
            } else if (ui.page == OUTP_RUN && !remote_seconds) {
                PWM_Stop();
            }
            show(IDLE, 0);
        }
    }
    if (remote_seconds && now - remote_start >= remote_seconds * TICKS_PER_SECOND) {
        remote_seconds = 0;
        if (ui.page == OUTP_RUN) {
            tune_local();
        } else {
            PWM_Stop();
        }
    }
}

static void update_leds(void)
{
    uint8_t mask = 0;
    if (ui.page == OUTP_RUN || remote_seconds) {
        mask |= 1;
    }
    if (ui.page == OUTP_LOCK) {
        mask |= 2;
    }
    if (ui.page == IDLE && Key_CallLight()) {
        mask |= 4;
    }
    LED_SetMask(mask);
}

void App_Init(void)
{
    BSP_Init();
    Display_Init();
    Serial_Init();
    Display_Update(&ui);
    __HAL_TIM_CLEAR_FLAG(&htim6, TIM_FLAG_UPDATE);
    if (HAL_TIM_Base_Start_IT(&htim6) != HAL_OK) {
        Error_Handler();
    }
}

void App_Run(void)
{
    static uint32_t processed;
    uint32_t now = ticks;
    if (now != processed) {
        processed = now;
        countdowns(now);
        uint8_t keys = Key_Events();
        if (keys) {
            handle_keys(keys);
        }
    }
    Serial_Process();
    update_leds();
    if (refresh) {
        refresh = false;
        ADC_Update();
        if (ui.page == OUTP_RUN) {
            tune_local();
        }
        Display_Update(&ui);
    }
}

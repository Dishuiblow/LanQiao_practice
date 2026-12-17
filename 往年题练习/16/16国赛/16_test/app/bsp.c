#include "bsp.h"
#include "adc.h"
#include "rtc.h"
#include "tim.h"

#define TIMER_HZ 1000000UL

static uint8_t r37, r38;
static volatile uint32_t capture_ms, capture_hz;

void LED_SetMask(uint8_t mask)
{
    static uint8_t last = 0xff;
    if (mask == last) {
        return;
    }
    last = mask;
    /* Keep the shared LCD bus isolated until all eight bits are valid. */
    GPIOC->ODR = (GPIOC->ODR & 0xffU) | ((mask ^ 0xffU) << 8);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_SET);
    HAL_GPIO_WritePin(GPIOD, GPIO_PIN_2, GPIO_PIN_RESET);
}

static uint8_t sample(ADC_HandleTypeDef *adc)
{
    uint32_t sum = 0;
    for (unsigned i = 0; i < 8; ++i) {
        if (HAL_ADC_Start(adc) != HAL_OK || HAL_ADC_PollForConversion(adc, 2) != HAL_OK) {
            Error_Handler();
        }
        sum += HAL_ADC_GetValue(adc);
    }
    HAL_ADC_Stop(adc);
    return (uint8_t)(sum / (8U * 16U));
}

void ADC_Update(void)
{
    r37 = sample(&hadc2);
    r38 = sample(&hadc1);
}

char ADC_MapChar(uint8_t value)
{
    return PASSWORD_CHARS[value >= 250 ? 25 : value / 10];
}

char ADC_InputChar(void)
{
    return ADC_MapChar(r37);
}

int16_t ADC_TrimHz(void)
{
    return (int16_t)((r38 * 1000 + 127) / 255 - 500);
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
    static uint16_t previous;
    static bool have_edge;
    static uint32_t elapsed_us, periods;

    if (htim->Instance != TIM3 || htim->Channel != HAL_TIM_ACTIVE_CHANNEL_1) {
        return;
    }
    uint16_t current = (uint16_t)HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
    uint32_t now = HAL_GetTick();
    uint32_t gap_ms = now - capture_ms;
    uint32_t delta = (uint16_t)(current - previous);
    previous = current;
    capture_ms = now;

    if (!have_edge || gap_ms > 200) {
        have_edge = true;
        capture_hz = elapsed_us = periods = 0;
        return;
    }

    /* With slow signals, use the ms clock only to resolve whole 65536 us wraps. */
    while (delta + 32768U < gap_ms * 1000U) {
        delta += 65536U;
    }
    if (delta != 0) {
        elapsed_us += delta;
        ++periods;
        if (elapsed_us >= 2000U || capture_hz == 0) {
            capture_hz = (TIMER_HZ * periods + elapsed_us / 2U) / elapsed_us;
            elapsed_us = periods = 0;
        }
    }
}

uint32_t IC_GetFreqHz(void)
{
    uint32_t last = capture_ms;
    return HAL_GetTick() - last > 200U ? 0 : capture_hz;
}

static void silence(TIM_HandleTypeDef *timer)
{
    __HAL_TIM_SET_COMPARE(timer, TIM_CHANNEL_1, 0);
    timer->Instance->EGR = TIM_EGR_UG;
}

void PWM_Stop(void)
{
    silence(&htim16);
    silence(&htim17);
}

/* Below 50 ticks a rounded pulse can miss the duty tolerance. Try both
   adjacent integer periods, in order of increasing frequency error. */
static uint32_t pwm_period(uint32_t hz, uint8_t duty)
{
    uint32_t ticks = (TIMER_HZ + hz / 2U) / hz;
    if (ticks >= 50U) {
        return ticks;
    }
    for (unsigned i = 0; i < 2; ++i) {
        int error = (int)(ticks * duty % 100U);
        if ((error <= (int)ticks || error >= 100 - (int)ticks) &&
            hz * ticks * 98U <= TIMER_HZ * 100U &&
            hz * ticks * 102U >= TIMER_HZ * 100U) {
            return ticks;
        }
        ticks = ticks * hz > TIMER_HZ ? ticks - 1U : ticks + 1U;
    }
    return 0;
}

bool PWM_Start(uint8_t pin, uint32_t hz, uint8_t duty)
{
    TIM_HandleTypeDef *active = pin == 6 ? &htim16 : &htim17;
    TIM_HandleTypeDef *other = pin == 6 ? &htim17 : &htim16;
    uint32_t ticks = pwm_period(hz, duty);
    if (ticks == 0) {
        return false;
    }
    uint32_t pulse = (ticks * duty + 50U) / 100U;
    if (other->Instance->CCR1 != 0) {
        silence(other);
    }
    if (active->Instance->ARR != ticks - 1U || active->Instance->CCR1 != pulse) {
        /* Latch ARR and CCR together on the next natural update during tuning. */
        bool starting = active->Instance->CCR1 == 0;
        active->Instance->CR1 |= TIM_CR1_UDIS;
        __HAL_TIM_SET_AUTORELOAD(active, ticks - 1U);
        __HAL_TIM_SET_COMPARE(active, TIM_CHANNEL_1, pulse);
        active->Instance->CR1 &= ~TIM_CR1_UDIS;
        if (starting) {
            active->Instance->EGR = TIM_EGR_UG;
        }
    }
    return true;
}

Timestamp Clock_Read(void)
{
    RTC_TimeTypeDef time;
    RTC_DateTypeDef date;
    HAL_RTC_GetTime(&hrtc, &time, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &date, RTC_FORMAT_BIN);
    Timestamp stamp = {date.Year, date.Month, date.Date, time.Hours, time.Minutes, time.Seconds};
    return stamp;
}

bool Clock_SetTime(uint8_t hour, uint8_t minute, uint8_t second)
{
    if (hour >= 24 || minute >= 60 || second >= 60) {
        return false;
    }
    RTC_TimeTypeDef time = {0};
    time.Hours = hour;
    time.Minutes = minute;
    time.Seconds = second;
    return HAL_RTC_SetTime(&hrtc, &time, RTC_FORMAT_BIN) == HAL_OK;
}

bool Clock_SetDate(uint8_t year, uint8_t month, uint8_t day)
{
    static const uint8_t days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    if (month < 1 || month > 12) {
        return false;
    }
    bool leap = year % 4 == 0;  /* 2000..2099 */
    if (day < 1 || day > days[month - 1] + (month == 2 && leap)) {
        return false;
    }
    /* 2000-01-01 was Saturday. RTC numbers Monday through Sunday 1..7. */
    unsigned offset = year * 365U + (year + 3U) / 4U + day - 1U;
    for (unsigned m = 1; m < month; ++m) {
        offset += days[m - 1] + (m == 2 && leap);
    }
    RTC_DateTypeDef date = {0};
    date.WeekDay = (offset + 5U) % 7U + 1U;
    date.Year = year;
    date.Month = month;
    date.Date = day;
    return HAL_RTC_SetDate(&hrtc, &date, RTC_FORMAT_BIN) == HAL_OK;
}

void BSP_Init(void)
{
    LED_SetMask(0);
    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_SINGLE_ENDED) != HAL_OK ||
        HAL_ADCEx_Calibration_Start(&hadc2, ADC_SINGLE_ENDED) != HAL_OK ||
        HAL_TIM_PWM_Start(&htim16, TIM_CHANNEL_1) != HAL_OK ||
        HAL_TIM_PWM_Start(&htim17, TIM_CHANNEL_1) != HAL_OK ||
        HAL_TIM_IC_Start_IT(&htim3, TIM_CHANNEL_1) != HAL_OK) {
        Error_Handler();
    }
    ADC_Update();
}

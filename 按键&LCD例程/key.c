/**
 * 定时器扫描+软件消抖+按键事件标志位
 */
#include "key.h"
#include "main.h"

typedef struct {
    GPIO_TypeDef *port;   // 对应IO口
    uint16_t pin;         // 引脚
    bool down;            // 消抖后是否按下
    bool ignore;          // 是否忽略本次按键
    uint8_t changed;      // 消抖计数器
    uint16_t held;        // 按住事件计数器，单位为10ms
} Key;
//开饭板中按键对应的各个IO口为低电平有效，即按下为0，松开为1
static Key keys[] = {
    {GPIOB, GPIO_PIN_0, false, false, 0, 0},
    {GPIOB, GPIO_PIN_1, false, false, 0, 0},
    {GPIOB, GPIO_PIN_2, false, false, 0, 0},
    {GPIOA, GPIO_PIN_0, false, false, 0, 0}
};

/**
 * @param events 按键事件
 * @param call_light 呼叫灯的亮灭状态
 */
static volatile uint8_t events;
static volatile bool call_light;

void Key_Scan10ms(void)
{
    //先遍历四个按键
    for (unsigned i = 0; i < 4; ++i) {
        Key *k = &keys[i];
        //读取按键电平
        bool pressed = HAL_GPIO_ReadPin(k->port, k->pin) == GPIO_PIN_RESET;
        //左移一位，对应上B1_DOWN到B4_DOWN的值，比方说B3_DOWN的i=2，即10，左移一位100，恰好对应4
        uint8_t bit = 1U << i;
        //软件消抖
        if (pressed != k->down) {
            /* First sample plus two complete 10 ms intervals. */
            if (++k->changed < 3) {
                continue;
            }
            k->down = pressed;
            if (pressed) {
                k->held = 0;
                if (!k->ignore) {
                    events |= bit;
                }
            } else {
                if (bit == B2_DOWN && !k->ignore && k->held <= 200) {
                    events |= B2_SHORT;
                }
                k->ignore = false;
            }
        } else if (!pressed) {
            k->ignore = false;
        } else if (!k->ignore) {
            if (bit == B2_DOWN && k->held < 301) {
                ++k->held;
                if (k->held == 201) {
                    events |= B2_LONG_2S;
                } else if (k->held == 301) {
                    events |= B2_LONG_3S;
                }
            } else if (bit == B4_DOWN) {
                k->held = (k->held + 1U) % 40U;
            }
        }
        k->changed = 0;
    }
    call_light = keys[3].down && !keys[3].ignore && keys[3].held < 20;
}

uint8_t Key_Events(void)
{
    __disable_irq();
    uint8_t pending = events;
    events = 0;
    __enable_irq();
    return pending;
}

/* Do not interpret a held key as a new press on the next page. */
void Key_Reset(void)
{
    __disable_irq();
    for (unsigned i = 0; i < 4; ++i) {
        keys[i].ignore = keys[i].down || keys[i].changed != 0;
    }
    events = 0;
    call_light = false;
    __enable_irq();
}

bool Key_CallLight(void)
{
    return call_light;
}

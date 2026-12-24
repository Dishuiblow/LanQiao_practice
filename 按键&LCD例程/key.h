#ifndef KEY_H
#define KEY_H

#include <stdbool.h>
#include <stdint.h>
/**
 * @brief 定义按键事件，每个按键事件占用一个二进制位，因此当事件同时发生可用与运算进行判断
 */
enum {
    B1_DOWN = 1, B2_DOWN = 2, B3_DOWN = 4, B4_DOWN = 8,
    B2_SHORT = 16, B2_LONG_2S = 32, B2_LONG_3S = 64
};

void Key_Scan10ms(void);  //按键扫描
uint8_t Key_Events(void); //获取按键事件
void Key_Reset(void);     //充值按键状态
bool Key_CallLight(void); //获取B4闪烁状态

#endif

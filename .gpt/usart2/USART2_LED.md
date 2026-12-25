# 用 USART2 切换四种 LED 灯效

目标板使用 STM32G431RBT6。沿用 `test/LED_test` 的灯效和时钟，单独建立 `test/USART2_test`。每次接收一个字符，主循环持续运行最近一次选中的灯效。上电全灭。

## 1. 在 CubeMX 里建立独立工程

1. 用 CubeMX 打开 `test/LED_test/LED_test.ioc`，先用 **File → Save Project As** 另存。工程名填 `USART2_test`，确认新文件是 `test/USART2_test/USART2_test.ioc`。生成之前检查 Project Manager 的工程名和路径，保留原来的按键练习。
2. 在 **Pinout & Configuration** 中检查 `System Core → SYS → Debug = Serial Wire`。保留 HSE 外部晶振 24 MHz，PLL 的 M、N、R 分别为 6、40、2，SYSCLK 和 PCLK1 均为 80 MHz。若从空工程开始，在 RCC 中选 HSE 的 Crystal/Ceramic Resonator，再按这些参数配置时钟。
3. 保留 PC8～PC15 和 PD2 的 GPIO_Output 配置。全部选推挽输出、无上下拉、低速。PC8～PC15 初始为 High，PD2 初始为 Low。旧工程的按键输入可以保留，本实验不调用按键扫描。
4. 打开 **Connectivity → USART2**，Mode 选 **Asynchronous**，Hardware Flow Control 选 **Disable**。在芯片图确认 **PA2 = USART2_TX、PA3 = USART2_RX**。如果自动分配到其他脚，点击 PA2、PA3 分别指定这两个功能。保持 TX/RX Swap 关闭。
5. 在 **Parameter Settings** 设置下表参数。其他高级选项保持默认，可在 GPIO Settings 给 PA3 选 Pull-up，避免模块拔掉后 RX 悬空。

| 参数 | 值 |
| --- | --- |
| Baud Rate | 115200 Bits/s |
| Word Length | 8 Bits |
| Parity | None |
| Stop Bits | 1 |
| Data Direction | Receive and Transmit |
| Oversampling | 16 Samples |

6. 打开 **NVIC Settings**，勾选 **USART2 global interrupt**，优先级沿用默认即可。单字符中断接收无需 DMA，也无需开启空闲中断。
7. **Project Manager → Project** 中选 MDK-ARM。在 **Code Generator** 勾选按外设生成独立的 .c/.h 文件及保留用户代码。点 **Generate Code**。

生成后先核对三处，再写应用代码。

- `Core/Src/usart.c` 有 `huart2`、`MX_USART2_UART_Init()`，引脚为 PA2 和 PA3。
- `Core/Src/main.c` 在进入循环前调用了 `MX_GPIO_Init()` 和 `MX_USART2_UART_Init()`。
- `Core/Src/stm32g4xx_it.c` 里的 `USART2_IRQHandler()` 调用了 `HAL_UART_IRQHandler(&huart2)`。如果没有，回 CubeMX 检查 NVIC 并重新生成。

## 2. 在 Keil 复用灯效

将原工程 `bsp/bsp_led.c` 和 `bsp/bsp_led.h` 复制到新工程的 `bsp` 目录。打开新工程的 .uvprojx，在工程树建一个 bsp 组，加入新目录下的 `bsp_led.c`。在 **Options for Target → C/C++ → Include Paths** 加入 `..\bsp`，这里以 .uvprojx 在 MDK-ARM 目录为准。

只复用 LED 驱动。原工程 main.c 包含按键扫描逻辑，保留新工程自动生成的 main.c，按下面五个位置填写。若另存时带入了旧的按键代码或 `bsp_key.h`，去掉这些旧内容。保留 CubeMX 的 USER CODE 注释。

## 3. 在 main.c 填写五处代码

### ① USER CODE BEGIN Includes

确认文件顶部已有 CubeMX 生成的 `#include "usart.h"`。在用户头文件区加上 LED 头文件。

```c
#include "bsp_led.h"
```

### ② USER CODE BEGIN PV

```c
static uint8_t rx_byte;
static volatile uint8_t requested_mode = '4';
static uint8_t active_mode = '4';
```

`rx_byte` 是 HAL 写入的一个字节。`requested_mode` 由中断写、主循环读，用 volatile 让主循环每次都读取它。`active_mode` 记录正在显示的灯效。

### ③ USER CODE BEGIN 2

放在 `MX_USART2_UART_Init();` 之后。上电先把全灭状态写进锁存器，然后启动第一次接收。

```c
LED_Reset(LED_NONE);
if (HAL_UART_Receive_IT(&huart2, &rx_byte, 1) != HAL_OK)
{
    Error_Handler();
}
```

### ④ USER CODE BEGIN 3

把下面内容放进已有的 `while (1)` 循环体内，保留原有的循环右花括号。每次循环先读一次命令，只有切换模式时才重置初始灯态和计时。

```c
uint8_t mode = requested_mode;
if (mode != active_mode)
{
    active_mode = mode;
    switch (mode)
    {
        case '1': LED_Reset(LED8); break;
        case '2': LED_Reset(LED1 | LED3 | LED5 | LED7); break;
        case '3': LED_Reset(LED_ALL); break;
        case '4': LED_Reset(LED_NONE); break;
    }
}

switch (active_mode)
{
    case '1': LED_Flow();   break;
    case '2': LED_Switch(); break;
    case '3': LED_Flash();  break;
    case '4': break;
}
```

原驱动中的三个灯效函数用 `HAL_GetTick()` 判断时间是否到了。每轮都调用当前灯效，它就能自行推进。若在每轮都调用 `LED_Reset()`，计时会反复清零，灯效就停在第一帧。

### ⑤ USER CODE BEGIN 4

这两个回调放在 main 函数外。接收长度为 1，因此每次接收完成后，都要重新启动下一次接收。即使收到回车、换行或无效字符也要继续接收。错误回调负责在 HAL 因溢出等错误停止接收后恢复。

```c
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance != USART2) return;

    if (rx_byte >= '1' && rx_byte <= '4')
    {
        requested_mode = rx_byte;
    }
    (void)HAL_UART_Receive_IT(huart, &rx_byte, 1);
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART2 && huart->RxState == HAL_UART_STATE_READY)
    {
        (void)HAL_UART_Receive_IT(huart, &rx_byte, 1);
    }
}
```

## 4. 接线与测试

先断电接线。USB 转 TTL 模块使用 **3.3 V 逻辑电平**。模块 TXD 接 PA3，GND 接 GND。模块 RXD 可接 PA2，便于以后回传。开发板由下载口供电时，不接模块 VCC。板载 DAP 虚拟串口走 USART1，串口助手要选外接模块的 COM 口。不同版型的 J3 排针布局不同，按实际板上的 PA2、PA3 丝印接线。

编译并下载后，让程序运行。在串口助手打开 115200、8N1、无流控，选择文本或 ASCII 发送。先发一个 `2`，观察奇偶灯能否持续交替，再依次试其他命令。示例没有发送回显，直接观察 LED。

| 发送字符 | HEX 等价字节 | 现象 |
| --- | --- | --- |
| 1 | 31 | LED8 先亮，每 200 ms 多亮一盏，全亮后清空循环 |
| 2 | 32 | 奇数灯先亮，每 200 ms 切换一次奇偶组 |
| 3 | 33 | 八灯先全亮，每 1 s 翻转一次亮灭状态 |
| 4 | 34 | 立即全灭，保持到下一条有效命令 |

重复发送同一字符不会重启灯效。发送 `x`、回车或换行时，灯效保持不变。该程序只保存最新有效命令，一次发送 `1234` 很可能直接停在全灭，测试时逐个发送。

## 5. 出现问题时

- 完全没反应时，在回调的字符判断处打断点，单发字符 `2`。若进不了回调，检查模块的 COM 口、TXD 到 PA3、共地、NVIC 和首次接收。若收到的是 `0x02`，切回文本发送或在 HEX 模式发 `32`。
- 只能接收一次时，检查回调末尾的重新接收语句，尤其要放在字符范围判断的外面。
- 回调能收到 `0x32`，但灯没有交替时，检查 `active_mode`、PD2 和 PC8～PC15，并确认主循环一直在运行。调试时停在断点上会暂停灯效。
- 若提示找不到 `bsp_led.h`，检查 Include Paths。若链接时提示 `LED_Reset` 未定义，检查是否把 `bsp_led.c` 加到了当前 Keil 目标。

本地依据为 `材料/CT117E-M4产品手册.pdf` 第 6、8、9 页、`材料/STM32G431开发板_原理图_2023.pdf` 的 DAP 下载器和外扩引脚部分，以及 `test/LED_test/bsp/bsp_led.c`。

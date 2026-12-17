#include "serial.h"
#include "bsp.h"
#include "usart.h"
#include <stdio.h>
#include <string.h>

#define FRAME_SIZE 64
#define QUEUE_SIZE 4

static char password[PASSWORD_MAX + 1] = "A35#";
static uint8_t rx[FRAME_SIZE];
static char lines[QUEUE_SIZE][FRAME_SIZE];
static volatile uint8_t head, tail;

static void receive(void)
{
    HAL_UARTEx_ReceiveToIdle_IT(&huart1, rx, sizeof rx);
}

void Serial_Init(void)
{
    receive();
}

static void send_line(const char *text)
{
    char line[20];
    int n = snprintf(line, sizeof line, "%s\r\n", text);
    HAL_UART_Transmit(&huart1, (uint8_t *)line, (uint16_t)n, 30);
}

void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *uart, uint16_t size)
{
    static unsigned length;
    static bool invalid;
    if (uart->Instance != USART1) {
        return;
    }

    /* The producer owns lines[head] until the complete line is published. */
    for (unsigned i = 0; i < size; ++i) {
        uint8_t ch = rx[i];
        bool end = ch == '\r' || ch == '\n';
        if (!end) {
            if (ch == 0 || length == FRAME_SIZE - 1) {
                invalid = true;
            } else {
                lines[head][length++] = (char)ch;
            }
        }
        if (end || (i + 1 == size && size < FRAME_SIZE)) {
            if (length || invalid) {
                lines[head][invalid ? 0 : length] = '\0';
                uint8_t next = (head + 1U) % QUEUE_SIZE;
                if (next != tail) {
                    head = next;
                }
            }
            length = 0;
            invalid = false;
        }
    }
    receive();
}

void HAL_UART_ErrorCallback(UART_HandleTypeDef *uart)
{
    if (uart->Instance == USART1 && uart->RxState == HAL_UART_STATE_READY) {
        receive();
    }
}

bool Serial_Verify(const char *input, Timestamp when)
{
    bool ok = strcmp(input, password) == 0;
    char log[16];
    snprintf(log, sizeof log, "%c:%02u%02u%02u%02u%02u%02u",
             ok ? 'S' : 'F', when.year, when.month, when.day,
             when.hour, when.minute, when.second);
    send_line(log);
    return ok;
}

static bool digit(char c)
{
    return c >= '0' && c <= '9';
}

static bool valid_password(const char *s)
{
    size_t length = strlen(s);
    if (length < 4 || length > PASSWORD_MAX) {
        return false;
    }
    bool number = false, letter = false, symbol = false;
    for (size_t i = 0; i < length; ++i) {
        char c = s[i];
        if (!strchr(PASSWORD_CHARS, c)) {
            return false;
        }
        if (digit(c)) {
            number = true;
        } else if (c >= 'A' && c <= 'Z') {
            letter = true;
        } else {
            symbol = true;
        }
        if (i >= 2) {
            int step = c - s[i - 1];
            if (step == s[i - 1] - s[i - 2]) {
                if (step == 0 || (digit(c) && digit(s[i - 2]) && (step == 1 || step == -1))) {
                    return false;
                }
            }
        }
    }
    return number && letter && symbol;
}

static bool set_clock(const char *s, bool date)
{
    if (strlen(s) != 6 || strspn(s, "0123456789") != 6) {
        return false;
    }
    uint8_t field[3];
    for (unsigned i = 0; i < 3; ++i) {
        field[i] = (s[2 * i] - '0') * 10 + s[2 * i + 1] - '0';
    }
    return date ? Clock_SetDate(field[0], field[1], field[2])
                : Clock_SetTime(field[0], field[1], field[2]);
}

static bool number_field(const char **cursor, uint32_t limit, uint32_t *value)
{
    const char *p = *cursor;
    uint32_t n = 0;
    while (digit(*p)) {
        n = n * 10U + (*p++ - '0');
        if (n > limit) {
            return false;
        }
    }
    *cursor = p;
    *value = n;
    return n != 0;
}

static bool execute(const char *cmd)
{
    if (strncmp(cmd, "SET:", 4) == 0 && valid_password(cmd + 4)) {
        strcpy(password, cmd + 4);
        return true;
    }
    if (strncmp(cmd, "TIME:", 5) == 0) {
        return set_clock(cmd + 5, false);
    }
    if (strncmp(cmd, "DATE:", 5) == 0) {
        return set_clock(cmd + 5, true);
    }
    if (strncmp(cmd, "PA6:", 4) == 0 || strncmp(cmd, "PA7:", 4) == 0) {
        const char *p = cmd + 4;
        uint32_t hz, duty, seconds;
        if (number_field(&p, 100000, &hz) && hz >= 100 && *p++ == ':' &&
            number_field(&p, 99, &duty) && *p++ == '%' && *p++ == ':' &&
            number_field(&p, 99, &seconds) && *p == '\0') {
            return App_RemoteStart(cmd[2] - '0', hz, duty, seconds);
        }
    }
    return false;
}

void Serial_Process(void)
{
    if (tail != head) {
        const char *cmd = lines[tail];
        send_line(strcmp(cmd, "?") == 0 ? password : (execute(cmd) ? "OK" : "ERROR"));
        tail = (tail + 1U) % QUEUE_SIZE;
    }
}

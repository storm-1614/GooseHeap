#pragma once
#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// Shell 负责切换和分发输入。返回 false 表示退出调试。
void console_enter(void);
bool console_route(char c);
bool console_attached(void);

// Arduino 端只能访问自己的输入和当前会话的输出。
uint8_t console_available(void);
int console_peek(void);
int console_read(void);
bool console_write(uint8_t value);

#ifdef __cplusplus
}
#endif

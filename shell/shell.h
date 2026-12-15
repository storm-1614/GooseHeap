#ifndef SHELL_H
#define SHELL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ShellWriteFn)(uint8_t c);

void shell_init(void);
void shell_execute(char *cmd);
void shell_input(char c);
void shell_task_func(void);

// 在 ESP 交互任务中执行一条 shell 命令，输出通过 writer 发出。
// 返回非 0 表示命令被识别，0 表示未知命令。
uint8_t shell_execute_remote(char *cmd, ShellWriteFn writer);

#ifdef __cplusplus
}
#endif

#endif

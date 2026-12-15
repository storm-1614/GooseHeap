#ifndef SHELL_H
#define SHELL_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*ShellWriteFn)(uint8_t c);
typedef uint8_t (*ShellAppHandler)(const char *line);

void shell_init(void);
void shell_execute(char *cmd);
void shell_input(char c);
void shell_task_func(void);

uint8_t shell_execute_remote(char *cmd, ShellWriteFn writer);
void shell_set_app_handler(ShellAppHandler handler);

#ifdef __cplusplus
}
#endif

#endif

/* GooseHeap OS */
#include <avr/io.h>
#include <stdlib.h>

#include "kernel/port.h"
#include "shell/shell.h"
#include "task/task.h"
#include "timer/timer.h"
#include "drivers/uart/uart.h"

#ifdef GOOSE_ARDUINO
void arduino_task(void);
static Task app_task;
static uint8_t app_stack[512];
#else
void task1_func(void);
void task2_func(void);
static Task task1, task2;
static uint8_t task1_stack[TASK_STACK_SIZE], task2_stack[TASK_STACK_SIZE];
#endif

#if defined(GOOSE_SHELL) || !defined(GOOSE_ARDUINO)
static Task shell_task;
static uint8_t shell_task_stack[TASK_STACK_SIZE];
#endif

int main(void)
{
    port_init();
    uart_init();
#if defined(GOOSE_SHELL) || !defined(GOOSE_ARDUINO)
    shell_init();
#endif
    timer1_init();

#ifdef GOOSE_ARDUINO
    // 任务栈在静态区，不能再让 avr-libc 根据当前 SP 推断堆上限。
    __malloc_heap_end = (char *)(RAMEND - 128);
    task_init(&app_task, APP_NAME, app_stack, sizeof app_stack, arduino_task);
#else
    task_init(&task1, "task1", task1_stack, TASK_STACK_SIZE, task1_func);
    task_init(&task2, "task2", task2_stack, TASK_STACK_SIZE, task2_func);
#endif

#if defined(GOOSE_SHELL) || !defined(GOOSE_ARDUINO)
    task_init(&shell_task, "shell", shell_task_stack, TASK_STACK_SIZE, shell_task_func);
#endif
    // 空闲任务必须最后注册。
    task_init(&idle_task, "idle", idle_task_stack, TASK_STACK_SIZE, idle_task_func);
    os_start_first();
}

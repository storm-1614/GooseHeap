/* GooseHeap OS */
#include <avr/io.h>
#include <stdlib.h>

#include "kernel/port.h"
#include "shell/shell.h"
#include "task/task.h"
#include "timer/timer.h"
#include "drivers/uart/uart.h"
#include "arduino/runtime.h"
#include "application/led_strip/led_strip.h"
#include "application/esp_bridge/esp_bridge.h"

#ifdef GOOSE_ARDUINO
void arduino_task(void);
static Task app_task;
static uint8_t app_stack[320];
static Task led_strip_task;
static uint8_t led_strip_stack[160];
static Task esp_task;
static uint8_t esp_stack[192];
#else
void task1_func(void);
void task2_func(void);
static Task task1, task2;
static uint8_t task1_stack[TASK_STACK_SIZE], task2_stack[TASK_STACK_SIZE];
#endif

#if defined(GOOSE_SHELL) || !defined(GOOSE_ARDUINO)
static Task shell_task;
static uint8_t shell_task_stack[160];
#endif

int main(void)
{
    port_init();
    uart_init();
    timer1_init();

#ifdef GOOSE_ARDUINO
    // 任务栈在静态区，不能再让 avr-libc 根据当前 SP 推断堆上限。
    __malloc_heap_end = (char *)(RAMEND - 128);
    task_init(&app_task, APP_NAME, app_stack, sizeof app_stack, arduino_task_init, arduino_task_loop);
    task_init(&led_strip_task, "strip", led_strip_stack, sizeof led_strip_stack, led_strip_init, led_strip_loop);
    task_init(&esp_task, "esp", esp_stack, sizeof esp_stack, esp_bridge_init, esp_bridge_loop);
#else
    task_init(&task1, "task1", task1_stack, TASK_STACK_SIZE, task1_func);
    task_init(&task2, "task2", task2_stack, TASK_STACK_SIZE, task2_func);
#endif

#if defined(GOOSE_SHELL) || !defined(GOOSE_ARDUINO)
    task_init(&shell_task, "shell", shell_task_stack, sizeof shell_task_stack, shell_init, shell_task_func);
#endif
    // 空闲任务必须最后注册。
    task_init(&idle_task, "idle", idle_task_stack, sizeof idle_task_stack, NULL,idle_task_func);
    os_start_first();
}

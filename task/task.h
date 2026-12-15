#ifndef TASK_H
#define TASK_H

#include "../include/bool.h"
#include <stdint.h>
#include <string.h>

#define MAX_TASK 8

#define SAVE_CONTEXT(sreg_patch)                                                                                       \
    "push r0\n\t"                                                                                                      \
    "in r0, __SREG__\n\t" sreg_patch "cli\n\t"                                                                         \
    "push r0\n\t"                                                                                                      \
    "push r1\n\t"                                                                                                      \
    "clr r1\n\t"                                                                                                       \
    "push r2\n\t"                                                                                                      \
    "push r3\n\t"                                                                                                      \
    "push r4\n\t"                                                                                                      \
    "push r5\n\t"                                                                                                      \
    "push r6\n\t"                                                                                                      \
    "push r7\n\t"                                                                                                      \
    "push r8\n\t"                                                                                                      \
    "push r9\n\t"                                                                                                      \
    "push r10\n\t"                                                                                                     \
    "push r11\n\t"                                                                                                     \
    "push r12\n\t"                                                                                                     \
    "push r13\n\t"                                                                                                     \
    "push r14\n\t"                                                                                                     \
    "push r15\n\t"                                                                                                     \
    "push r16\n\t"                                                                                                     \
    "push r17\n\t"                                                                                                     \
    "push r18\n\t"                                                                                                     \
    "push r19\n\t"                                                                                                     \
    "push r20\n\t"                                                                                                     \
    "push r21\n\t"                                                                                                     \
    "push r22\n\t"                                                                                                     \
    "push r23\n\t"                                                                                                     \
    "push r24\n\t"                                                                                                     \
    "push r25\n\t"                                                                                                     \
    "push r26\n\t"                                                                                                     \
    "push r27\n\t"                                                                                                     \
    "push r28\n\t"                                                                                                     \
    "push r29\n\t"                                                                                                     \
    "push r30\n\t"                                                                                                     \
    "push r31\n\t"                                                                                                     \
    "in r24, __SP_L__\n\t"                                                                                             \
    "in r25, __SP_H__\n\t"                                                                                             \
    "lds r26, current_task\n\t"                                                                                        \
    "lds r27, current_task+1\n\t"                                                                                      \
    "st X+, r24\n\t"                                                                                                   \
    "st X, r25\n\t"

#define RESTORE_CONTEXT()                                                                                              \
    "lds r26, current_task\n\t"                                                                                        \
    "lds r27, current_task+1\n\t"                                                                                      \
    "ld r24, X+\n\t"                                                                                                   \
    "ld r25, X\n\t"                                                                                                    \
    "out __SP_H__, r25\n\t"                                                                                            \
    "out __SP_L__, r24\n\t"                                                                                            \
    "pop r31\n\t"                                                                                                      \
    "pop r30\n\t"                                                                                                      \
    "pop r29\n\t"                                                                                                      \
    "pop r28\n\t"                                                                                                      \
    "pop r27\n\t"                                                                                                      \
    "pop r26\n\t"                                                                                                      \
    "pop r25\n\t"                                                                                                      \
    "pop r24\n\t"                                                                                                      \
    "pop r23\n\t"                                                                                                      \
    "pop r22\n\t"                                                                                                      \
    "pop r21\n\t"                                                                                                      \
    "pop r20\n\t"                                                                                                      \
    "pop r19\n\t"                                                                                                      \
    "pop r18\n\t"                                                                                                      \
    "pop r17\n\t"                                                                                                      \
    "pop r16\n\t"                                                                                                      \
    "pop r15\n\t"                                                                                                      \
    "pop r14\n\t"                                                                                                      \
    "pop r13\n\t"                                                                                                      \
    "pop r12\n\t"                                                                                                      \
    "pop r11\n\t"                                                                                                      \
    "pop r10\n\t"                                                                                                      \
    "pop r9\n\t"                                                                                                       \
    "pop r8\n\t"                                                                                                       \
    "pop r7\n\t"                                                                                                       \
    "pop r6\n\t"                                                                                                       \
    "pop r5\n\t"                                                                                                       \
    "pop r4\n\t"                                                                                                       \
    "pop r3\n\t"                                                                                                       \
    "pop r2\n\t"                                                                                                       \
    "pop r1\n\t"                                                                                                       \
    "pop r0\n\t"                                                                                                       \
    "out __SREG__, r0\n\t"                                                                                             \
    "pop r0\n\t"

#define TASK_STACK_SIZE 192
#define IDLE_TASK_STACK_SIZE 64

typedef void (*TaskHook)(void);

// 任务状态
typedef enum
{
    TASK_READY,
    TASK_WAITING,
    TASK_SLEEPING
} TaskState;

/* 任务结构体
 * sp 放在第一个成员使得内联汇编获取结构体地址就可以直接访问 SP
 */
typedef struct
{
    uint16_t sp;        // 任务的 SP 值
    const char *name;   // 任务名称
    TaskState state;    // 任务状态
    uint32_t wake_tick; // 唤醒时间
    TaskHook init;
    TaskHook loop;
} Task;

extern Task *current_task;
extern Task idle_task;
extern uint8_t idle_task_stack[IDLE_TASK_STACK_SIZE];

#ifdef __cplusplus
extern "C"
{
#endif

    void task_init(Task *task, const char *name, uint8_t *stack, uint16_t stack_size, TaskHook init, TaskHook loop);
    __attribute__((naked, noreturn)) void os_start_first(void);
    __attribute__((naked, noinline)) void os_switch_blocked(void);
    __attribute__((noinline)) void schedule_next(void);
    __attribute__((naked, noinline)) void os_yield(void);
    void idle_task_func(void);

    void task_wake_expired(uint32_t now);

    void os_sleep(uint32_t ms);

    BOOL task_get_snapshot(uint8_t idx, Task *snapshot, BOOL *running, uint32_t *remaining);
    uint8_t task_get_current_index(void);

    BOOL task_is_idle(void);
    void task_wake_by_index(uint8_t idx);

#ifdef __cplusplus
}
#endif

#endif

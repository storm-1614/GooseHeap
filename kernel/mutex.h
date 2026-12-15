#ifndef MUTEX_H
#define MUTEX_H

#include "include/bool.h"
#include <stdint.h>

#define MUTEX_NO_OWNER 0xFF

typedef struct
{
    volatile uint8_t locked;    // 0 未锁定，1 已锁定
    volatile uint8_t owner;     // 持锁任务的 task_table 索引
    volatile uint8_t wait_mask; // 等待锁的任务位图
} Mutex;

#define MUTEX_INIT {0, MUTEX_NO_OWNER, 0}

void mutex_init(Mutex *m);
void mutex_lock(Mutex *m);
BOOL mutex_trylock(Mutex *m);
BOOL mutex_unlock(Mutex *m);

#endif // !MUTEX_H

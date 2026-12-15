#include <avr/interrupt.h>
#include <avr/io.h>

#include "../task/task.h"
#include "mutex.h"
#include "../kernel/panic.h"

// 初始化锁
void mutex_init(Mutex *m)
{
    m->locked = 0;
    m->owner = MUTEX_NO_OWNER;
    m->wait_mask = 0;
}

// 非阻塞式尝试加锁
BOOL mutex_trylock(Mutex *m)
{
    uint8_t sreg = SREG;
    cli();

    if (!m->locked)
    {
        m->locked = 1;
        m->owner = task_get_current_index();
        SREG = sreg;
        return TRUE;
    }

    SREG = sreg;
    return FALSE;
}

// 加锁，抢不到就阻塞让出 CPU
void mutex_lock(Mutex *m)
{
    OS_ASSERT(m!=NULL, "mute_lock: null");
    OS_ASSERT(!task_is_idle(), "mutex_lock: idle connot block");
    // 避免 idle 被阻塞
    if (m == NULL || task_is_idle())
        return;

    for (;;)
    {
        uint8_t sreg = SREG;
        cli();

        if (!m->locked)
        {
            m->locked = 1;
            m->owner = task_get_current_index();
            SREG = sreg;
            return;
        }

        uint8_t idx = task_get_current_index();
        m->wait_mask |= (uint16_t)(1U << idx);
        current_task->state = TASK_WAITING;

        os_switch_blocked();

        asm volatile("" ::: "memory");
    }
}

BOOL mutex_unlock(Mutex *m)
{
    uint8_t sreg = SREG;
    cli();

    if (!m->locked || m->owner != task_get_current_index()) // 校验所有权
    {
        SREG = sreg;
        return FALSE;
    }

    // 释放锁
    m->locked = 0;
    m->owner = MUTEX_NO_OWNER;

    // 从位图中唤醒一个等待者
    if (m->wait_mask != 0)
    {
        for (uint8_t i = 0; i < MAX_TASK; i++)
        {
            uint8_t bit = (uint8_t)(1U << i);

            if (m->wait_mask & bit)
            {
                m->wait_mask &= (uint8_t)~bit; // 清除该位
                task_wake_by_index(i);
                break;
            }
        }
    }

    SREG = sreg;
    return TRUE;
}

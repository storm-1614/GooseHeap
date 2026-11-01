#include "wiring.h"
#include "../task/task.h"
#include "../timer/timer.h"
#include <util/atomic.h>

/* 获得系统运行时间
 * 返回系统 tick 中断计数
/*/
uint32_t millis(void)
{
    uint32_t now;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        now = tick;
    }

    return now;
}

/* 阻塞当前任务
 * 通过 os_sleep() 让出 CPU
 */
void delay(uint32_t ms)
{
    os_sleep(ms);
}

#include "wiring.h"
#include "task/task.h"
#include "timer/timer.h"

// GooseHeap 已在调度前完成外设初始化。
void init(void) {}

uint32_t millis(void)
{
    return timer_millis();
}

uint32_t micros(void)
{
    return timer_micros();
}

void delay(uint32_t ms)
{
    os_sleep(ms);
}

void delayMicroseconds(unsigned int us)
{
    timer_delay_us(us);
}

void yield(void)
{
    os_yield();
}

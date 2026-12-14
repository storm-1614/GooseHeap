#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>
#include <util/delay_basic.h>

#include "../task/task.h"
#include "timer.h"

volatile uint32_t tick = 0;

// 初始化 timer1
void timer1_init(void)
{
#if defined(GOOSE_TIMER1_PWM)
    // Fast PWM 模式 14。ICR1 决定 1 ms 周期，OCR1A/B 留给 D9/D10。
    TCCR1A = _BV(WGM11);
    TCCR1B = _BV(WGM13) | _BV(WGM12);
    ICR1 = 249;
    TIMSK1 = _BV(TOIE1);
#else
    // CTC 模式
    TCCR1B |= (1 << WGM12);

    // 每 1 ms
    OCR1A = 249;

    // 开启 Compare 中断
    TIMSK1 |= (1 << OCIE1A);

#endif
    // 64 分频
    TCCR1B |= (1 << CS11) | (1 << CS10);
}

void tick_increment()
{
    tick++;

    task_wake_expired(tick);
}

#define CONTEXT_SWITCH_ISR()                                                                                           \
    SAVE_CONTEXT("")                                                                                                   \
    "call tick_increment\n\t"                                                                                          \
    "call schedule_next\n\t" RESTORE_CONTEXT() "reti\n\t"

#if defined(GOOSE_TIMER1_PWM)
ISR(TIMER1_OVF_vect, ISR_NAKED)
#else
ISR(TIMER1_COMPA_vect, ISR_NAKED)
#endif
{
    // tick++;
    asm volatile(CONTEXT_SWITCH_ISR());
}

uint32_t timer_millis(void)
{
    uint32_t now;

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        now = tick;
    }

    return now;
}

uint32_t timer_micros(void)
{
    uint32_t ms;
    uint16_t count;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        ms = tick;
        count = TCNT1;
        // 溢出已发生但 ISR 还没运行。
#ifndef GOOSE_TIMER1_PWM
        if ((TIFR1 & _BV(OCF1A)) && count < 249)
#else
        if ((TIFR1 & _BV(TOV1)) && count < 249)
#endif
            ++ms;
    }
    return ms * 1000UL + count * 4UL;
}

void timer_delay_us(unsigned int us)
{
    // 16 MHz，_delay_loop_2 每轮约四个时钟周期。
    if (us <= 1) return;
    while (us > 16000) {
        _delay_loop_2(64000);
        us -= 16000;
    }
    _delay_loop_2(us * 4U - 3U);
}

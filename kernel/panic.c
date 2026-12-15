#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/delay.h>

#include "../task/task.h"
#include "panic.h"

#ifndef F_CPU
#define F_CPU 16000000UL
#endif

// panic 状态关闭中断，需要再实现轮询发送
static void panic_putc(char c)
{
    while (!(UCSR0A & (1 << UDRE0)))
    {
    }
    UDR0 = c;
}

static void panic_puts(const char *s)
{
    while (*s)
    {
        panic_putc(*s++);
    }
}

__attribute__((noreturn)) void os_panic(const char *msg)
{
    cli();
    UCSR0B &= ~(1 << UDRIE0); // 关闭 UART 发送空中断

    panic_puts("\r\n [OS PANIC] ");
    panic_puts(msg ? msg : "unknown");

    if (current_task && current_task->name)
    {
        panic_puts("(task: ");
        panic_puts(current_task->name);
        panic_puts(")");
    }

    panic_puts("\r\n");

    DDRB |= (1 << PB5);

    while (1)
    {
        PORTB ^= (1 << PB5);
        _delay_ms(100);
    }
}

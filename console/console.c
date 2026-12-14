#include "console.h"
#include "drivers/uart/uart.h"
#include <util/atomic.h>

#define INPUT_SIZE 32
static volatile bool attached;
static volatile uint8_t input[INPUT_SIZE];
static volatile uint8_t head, tail;

void console_enter(void)
{
    // 先发完 Shell 的进入提示，退出时才可以直接丢弃调试输出。
    uart_flush();
    attached = true;
}

bool console_attached(void)
{
    return attached;
}

bool console_route(char c)
{
    // 终端通常把 Alt+E 编码为 ESC 后接 e 或 E。
    // 在入队之前识别，即使应用不读输入、队列已满也能退出。
    static bool escaped;
    if (escaped && (c == 'e' || c == 'E'))
    {
        escaped = false;
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
        {
            attached = false;
            head = tail = 0;
            uart_discard_tx();
        }
        return false;
    }

    bool was_escape = escaped;
    escaped = c == '\x1b';
    if (escaped || was_escape || c == '\r' || c == '\n')
        return true;

    uint8_t next = (head + 1) % INPUT_SIZE;
    if (next != tail)
    {
        input[head] = (uint8_t)c;
        head = next;
    }
    return true;
}

uint8_t console_available(void)
{
    uint8_t count;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        count = (INPUT_SIZE + head - tail) % INPUT_SIZE;
    }
    return count;
}

int console_peek(void)
{
    int value;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        value = head == tail ? -1 : input[tail];
    }
    return value;
}

int console_read(void)
{
    int value = -1;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (head != tail)
        {
            value = input[tail];
            tail = (tail + 1) % INPUT_SIZE;
        }
    }
    return value;
}

bool console_write(uint8_t value)
{
    // 检查归属和入队不可被切换打断。队列满时必须先恢复中断。
    for (;;)
    {
        ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
        {
            if (!attached) return false;
            if (uart_try_putc(value)) return true;
        }
        if (bit_is_clear(SREG, SREG_I)) return false;
    }
}

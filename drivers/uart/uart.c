/* uart.c
 *
 */

#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

#include "uart.h"

static volatile char rx_buffer[UART_RX_SIZE], tx_buffer[UART_TX_SIZE];
static volatile uint8_t rx_head, rx_tail, tx_head, tx_tail;
static volatile BOOL written;
static Mutex uart_mutex = MUTEX_INIT;

void uart_lock(void)
{
    mutex_lock(&uart_mutex);
}

void uart_unlock(void)
{
    mutex_unlock(&uart_mutex);
}

void uart_begin(uint32_t baud, uint8_t config)
{
    if (!baud || baud > F_CPU / 8)
        return;
    // Uno 优先使用双速模式，57600 与 Arduino 引导程序保持兼容。
    uint32_t divisor = (F_CPU / 4 / baud - 1) / 2;
    uint8_t speed = _BV(U2X0);
    if (divisor > 4095 || baud == 57600)
    {
        speed = 0;
        divisor = (F_CPU / 8 / baud - 1) / 2;
    }
    if (divisor > 4095)
        return;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        UCSR0A = speed;
        UBRR0 = divisor;
        UCSR0C = config;
        UCSR0B |= _BV(TXEN0) | _BV(RXEN0) | _BV(RXCIE0);
    }
}

void uart_init(void)
{
    uart_begin(9600, _BV(UCSZ01) | _BV(UCSZ00));
}

uint8_t uart_available(void)
{
    return (UART_RX_SIZE + rx_head - rx_tail) % UART_RX_SIZE;
}

uint8_t uart_available_for_write(void)
{
    uint8_t space;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        space = (UART_TX_SIZE - 1 + tx_tail - tx_head) % UART_TX_SIZE;
    }
    return space;
}

int uart_peek(void)
{
    return rx_head == rx_tail ? -1 : (uint8_t)rx_buffer[rx_tail];
}

// 接收字符
BOOL uart_try_getc(char *c)
{
    // 如果 buffer 为空就返回
    if (rx_head == rx_tail)
        return FALSE;

    // 取出 tail 指向的字符
    *c = rx_buffer[rx_tail];

    // tail 前移
    rx_tail = (rx_tail + 1) % UART_RX_SIZE;

    return TRUE;
}

// 仅在中断内或关中断时调用。队列发完后关掉空寄存器中断。
static void transmit_next(void)
{
    if (tx_head != tx_tail)
    {
        UDR0 = tx_buffer[tx_tail];
        written = TRUE;
        // AVR 写 1 清除上一次发送完成标记，等最后一个停止位发出才置位。
        UCSR0A = (UCSR0A & _BV(U2X0)) | _BV(TXC0);
        tx_tail = (tx_tail + 1) % UART_TX_SIZE;
    }
    if (tx_head == tx_tail)
        UCSR0B &= ~_BV(UDRIE0);
}

static void poll_if_masked(void)
{
    if (bit_is_clear(SREG, SREG_I) && bit_is_set(UCSR0A, UDRE0))
        transmit_next();
}

void uart_flush(void)
{
    while (tx_head != tx_tail)
        poll_if_masked();
    if (!written)
        return;
    while (bit_is_clear(UCSR0A, TXC0))
        poll_if_masked();
}

// 丢弃软件队列，已进入硬件移位寄存器的字节仍会发完。
void uart_discard_tx(void)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        UCSR0B &= ~_BV(UDRIE0);
        tx_tail = tx_head;
    }
}

void uart_end(void)
{
    uart_flush();
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        UCSR0B = 0;
        written = FALSE;
        rx_tail = rx_head;
    }
}

BOOL uart_try_putc(char c)
{
    BOOL queued = FALSE;
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        uint8_t next = (tx_head + 1) % UART_TX_SIZE;
        if (next != tx_tail)
        {
            tx_buffer[tx_head] = c;
            tx_head = next;
            UCSR0B |= _BV(UDRIE0);
            queued = TRUE;
        }
    }
    return queued;
}

void uart_putc(char c)
{
    while (!uart_try_putc(c))
        poll_if_masked();
}

void uart_puts(const char *s)
{
    while (*s)
    {
        uart_putc(*s++);
    }
}

// 发送 u32
void uart_put_u32(uint32_t n)
{
    char buf[10];
    uint8_t i = 0;
    if (n == 0)
    {
        buf[0] = '0';
        i = 1;
    }

    while (n > 0)
    {
        buf[i++] = (n % 10) + '0';
        n /= 10;
    }

    while (i > 0)
    {
        uart_putc(buf[--i]);
    }
}

void uart_put_hex_digit(uint8_t n)
{
    if (n < 10)
    {
        uart_putc('0' + n);
    }
    else
    {
        uart_putc('A' + (n - 10));
    }
}

void uart_put_hex16(uint16_t n)
{
    uart_puts("0x");

    uart_put_hex_digit((n >> 12) & 0xF);
    uart_put_hex_digit((n >> 8) & 0xF);
    uart_put_hex_digit((n >> 4) & 0xF);
    uart_put_hex_digit(n & 0xF);
}

// UART 接收 中断
ISR(USART_RX_vect)
{
    uint8_t status = UCSR0A;
    char c = UDR0;
    if (status & _BV(UPE0))
        return;

    uint8_t next = (rx_head + 1) % UART_RX_SIZE;

    if (next != rx_tail)
    {
        rx_buffer[rx_head] = c;
        rx_head = next;
    }
}

ISR(USART_UDRE_vect)
{
    transmit_next();
}

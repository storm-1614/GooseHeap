#include "ws2812.h"
#include "../gpio/gpio.h"
#include "../soft_uart/soft_uart.h"
#include <avr/io.h>
#include <util/atomic.h>
#include <util/delay.h>
#if F_CPU != 16000000UL
#error "WS2812 requires 16 MHz"
#endif

void ws2812_init(uint8_t pin)
{
    if (pin > 13)
        return;
    // 通过 GPIO 层配置，顺带断开对应引脚的 PWM 输出。
    gpio_write(pin, GPIO_LOW);
    gpio_mode(pin, GPIO_OUTPUT);
}

#define WS2812_SEND_ASM(port_io)                                                     \
    asm volatile(                                                                    \
        ".macro pixel_bit            \n\t"                                          \
        "out %[port], %[hi]         \n\t"                                          \
        ".rept 4                     \n\t"                                          \
        "nop                         \n\t"                                          \
        ".endr                       \n\t"                                          \
        "sbrs %[data], 7             \n\t"                                          \
        "out %[port], %[lo]          \n\t"                                          \
        ".rept 5                     \n\t"                                          \
        "nop                         \n\t"                                          \
        ".endr                       \n\t"                                          \
        "out %[port], %[lo]          \n\t"                                          \
        ".endm                       \n\t"                                          \
        "ld %[data], Z+              \n\t"                                          \
        "1:                          \n\t"                                          \
        ".rept 7                     \n\t"                                          \
        "pixel_bit                   \n\t"                                          \
        "lsl %[data]                 \n\t"                                          \
        ".rept 6                     \n\t"                                          \
        "nop                         \n\t"                                          \
        ".endr                       \n\t"                                          \
        ".endr                       \n\t"                                          \
        "pixel_bit                   \n\t"                                          \
        "dec %[left]                 \n\t"                                          \
        "breq 2f                     \n\t"                                          \
        "ld %[data], Z+              \n\t"                                          \
        "nop                         \n\t"                                          \
        "rjmp 1b                     \n\t"                                          \
        "2:                          \n\t"                                          \
        ".purgem pixel_bit           \n\t"                                          \
        : [data] "=&r"(data), [left] "+&r"(remaining), "+&z"(next)                   \
        : [port] "I"(port_io), [hi] "r"(high), [lo] "r"(low)                        \
        : "memory", "cc")

void ws2812_show(uint8_t pin, const uint8_t *pixels, uint8_t count)
{
    if (!pixels || !count || pin > 13)
        return;

    const uint8_t bit = pin < 8 ? pin : (uint8_t)(pin - 8);
    const uint8_t mask = (uint8_t)_BV(bit);
    volatile uint8_t *port = pin < 8 ? &PORTD : &PORTB;

    // 帧间复位允许调度。发送 60 颗灯需要连续屏蔽中断约 1800 微秒。
    _delay_us(300);
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        uint8_t level = *port;
        uint8_t high = level | mask;
        uint8_t low = level & (uint8_t)~mask;
        uint8_t bytes = (uint8_t)(count * 3);
        const uint8_t *next = pixels;
        uint8_t remaining = bytes;
        uint8_t data;

        if (pin < 8)
            WS2812_SEND_ASM(_SFR_IO_ADDR(PORTD));
        else
            WS2812_SEND_ASM(_SFR_IO_ADDR(PORTB));
        soft_uart_abort_rx();
    }
}

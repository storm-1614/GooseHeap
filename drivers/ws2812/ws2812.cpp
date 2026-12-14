#include "ws2812.h"
#include <avr/io.h>
#include <util/atomic.h>
#include <util/delay.h>
#if F_CPU != 16000000UL
#error "NeoPixel D5 requires 16 MHz"
#endif

void ws2812_init()
{
    PORTD &= ~_BV(PD5);
    DDRD |= _BV(DDD5);
}

void ws2812_show(const uint8_t *pixels, uint8_t count)
{
    if (!count)
        return;
    // 帧间复位允许调度。发送 30 颗灯需要连续屏蔽中断约 900 微秒。
    _delay_us(300);
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        const uint8_t high = PORTD | _BV(PD5);
        const uint8_t low = PORTD & ~_BV(PD5);
        const uint8_t *next = pixels;
        uint8_t remaining = count * 3;
        uint8_t data;

        // 16 MHz 下每位占 20 个周期。0 在第 6 周期拉低，1 在第 12 周期拉低。
        // 前七位的尾部用来左移，最后一位的尾部用来取下一字节。
        asm volatile(
            ".macro pixel_bit            \n\t"
            "out %[port], %[hi]         \n\t"
            ".rept 4                     \n\t"
            "nop                         \n\t"
            ".endr                       \n\t"
            "sbrs %[data], 7             \n\t"
            "out %[port], %[lo]          \n\t"
            ".rept 5                     \n\t"
            "nop                         \n\t"
            ".endr                       \n\t"
            "out %[port], %[lo]          \n\t"
            ".endm                       \n\t"
            "ld %[data], Z+              \n\t"
            "1:                          \n\t"
            ".rept 7                     \n\t"
            "pixel_bit                   \n\t"
            "lsl %[data]                 \n\t"
            ".rept 6                     \n\t"
            "nop                         \n\t"
            ".endr                       \n\t"
            ".endr                       \n\t"
            "pixel_bit                   \n\t"
            "dec %[left]                 \n\t"
            "breq 2f                     \n\t"
            "ld %[data], Z+              \n\t"
            "nop                         \n\t"
            "rjmp 1b                     \n\t"
            "2:                          \n\t"
            ".purgem pixel_bit           \n\t"
            : [data] "=&r"(data), [left] "+&r"(remaining), "+&z"(next)
            : [port] "I"(_SFR_IO_ADDR(PORTD)), [hi] "r"(high), [lo] "r"(low)
            : "memory", "cc");
    }
}

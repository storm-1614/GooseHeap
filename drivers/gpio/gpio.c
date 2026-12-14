#include "gpio.h"
#include <avr/io.h>
#include <util/atomic.h>

/* 配置 GPIO 引脚工作模式
 * uint8_t pin 选择端口： 0 ~ 19
 * uint8_t mode 选择模式 GPIO_INPUT GPIO_OUTPUT GPIO_INPUT_PULLUP
 */
void gpio_mode(uint8_t pin, uint8_t mode)
{
    volatile uint8_t *ddr; // 硬件寄存器指针
    volatile uint8_t *port;
    uint8_t bit;

    /* 引脚映射
     * 引脚     AVR 端口    寄存器位
     * D0-D7    PORTD       PD0-PD7
     * D8-D13   PORTB       PB0-PB5
     * A0-A5    PORTC       PC0-PC5
     */
    if (pin <= 7)
    {
        ddr = &DDRD;   // 方向寄存器
        port = &PORTD; // 端口寄存器
        bit = pin;
    }
    else if (pin <= 13)
    {
        ddr = &DDRB;
        port = &PORTB;
        bit = pin - 8;
    }
    else if (pin <= 19)
    {
        ddr = &DDRC;
        port = &PORTC;
        bit = pin - 14;
    }
    else
    {
        return;
    }

    // 如果模式错误就退出
    if (mode > GPIO_INPUT_PULLUP)
        return;

    uint8_t mask = (uint8_t)(1U << bit); // 根据 bit 构造寄存器掩码

    // 原子地写寄存器
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (mode == GPIO_OUTPUT)
        {
            *ddr |= mask;
        }
        else if (mode == GPIO_INPUT)
        {
            *ddr &= (uint8_t)~mask;
            *port &= (uint8_t)~mask;
        }
        else if (mode == GPIO_INPUT_PULLUP)
        {
            *ddr &= (uint8_t)~mask;
            *port |= mask;
        }
    }
}

// 数字读写前将引脚控制权从定时器交还给 PORT。
static void disconnect_pwm(uint8_t pin)
{
    switch (pin)
    {
    case 3:  TCCR2A &= ~_BV(COM2B1); break;
    case 5:  TCCR0A &= ~_BV(COM0B1); break;
    case 6:  TCCR0A &= ~_BV(COM0A1); break;
    case 9:  TCCR1A &= ~_BV(COM1A1); break;
    case 10: TCCR1A &= ~_BV(COM1B1); break;
    case 11: TCCR2A &= ~_BV(COM2A1); break;
    }
}

/* 设置 GPIO 引脚输出锁存值
 * pin: Arduino 引脚编号
 * value: GPIO_HIGH/ GPIO_LOW
 */
void gpio_write(uint8_t pin, uint8_t value)
{
    volatile uint8_t *port;
    uint8_t bit;

    // 端口映射
    if (pin <= 7)
    {
        port = &PORTD;
        bit = pin;
    }
    else if (pin <= 13)
    {
        port = &PORTB;
        bit = pin - 8;
    }
    else if (pin <= 19)
    {
        port = &PORTC;
        bit = pin - 14;
    }
    else
    {
        return;
    }

    uint8_t mask = (uint8_t)(1U << bit);

    // 写入端口
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        disconnect_pwm(pin);
        if (value != GPIO_LOW)
        {
            *port |= mask;
        }
        else
        {
            *port &= (uint8_t)~mask;
        }
    }
}

/* 读取 Arduino 引脚电平
 * uint8_t pin 对应 Arduino 引脚
 */
uint8_t gpio_read(uint8_t pin)
{
    volatile uint8_t *reg;
    uint8_t bit;

    if (pin <= 7)
    {
        reg = &PIND;
        bit = pin;
    }
    else if (pin <= 13)
    {
        reg = &PINB;
        bit = pin - 8;
    }
    else if (pin <= 19)
    {
        reg = &PINC;
        bit = pin - 14;
    }
    else
    {
        return GPIO_LOW; // 简化，不是真的低电平
    }

    uint8_t mask = (uint8_t)(1U << bit);

    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { disconnect_pwm(pin); }
    // 读对应 pin 位
    return (*reg & mask) ? GPIO_HIGH : GPIO_LOW;
}

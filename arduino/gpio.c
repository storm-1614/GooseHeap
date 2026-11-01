#include "gpio.h"
#include <avr/io.h>
#include <util/atomic.h>

/* 配置 GPIO 引脚工作模式
 * uint8_t pin 选择端口： 0 ~ 13
 * uint8_t mode 选择模式 INPUT OUTPUT INPUT_PULLUP
 */
void pinMode(uint8_t pin, uint8_t mode)
{
    volatile uint8_t *ddr; // 硬件寄存器指针
    volatile uint8_t *port;
    uint8_t bit;

    /* 引脚映射
     * 引脚     AVR 端口    寄存器位
     * D0-D7    PORTD       PD0-PD7
     * D8-D13   PORTB       PB0-PB5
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
    else
    {
        return;
    }

    // 如果模式错误就退出
    if (mode > INPUT_PULLUP)
        return;

    uint8_t mask = (uint8_t)(1U << bit); // 根据 bit 构造寄存器掩码

    // 原子地写寄存器
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (mode == OUTPUT)
        {
            *ddr |= mask;
        }
        else if (mode == INPUT)
        {
            *ddr &= (uint8_t)~mask;
            *port &= (uint8_t)~mask;
        }
        else if (mode == INPUT_PULLUP)
        {
            *ddr &= (uint8_t)~mask;
            *port |= mask;
        }
    }
}

/* 设置 GPIO 引脚输出锁存值
 * pin: Arduino 引脚编号
 * value: HIGH/ LOW
 */
void digitalWrite(uint8_t pin, uint8_t value)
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
    else
    {
        return;
    }

    uint8_t mask = (uint8_t)(1U << bit);

    // 写入端口
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE)
    {
        if (value == HIGH)
        {
            *port |= mask;
        }
        else if (value == LOW)
        {
            *port &= (uint8_t)~mask;
        }
    }
}

/* 读取 Arduino 引脚电平
 * uint8_t pin 对应 Arduino 引脚
 */
uint8_t digitalRead(uint8_t pin)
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
    else
    {
        return LOW; // 简化，不是真的低电平
    }

    uint8_t mask = (uint8_t)(1U << bit);

    // 读对应 pin 位
    return (*reg & mask) ? HIGH : LOW;
}

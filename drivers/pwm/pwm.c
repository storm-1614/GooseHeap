#include "pwm.h"
#include "drivers/gpio/gpio.h"
#include <avr/io.h>

void pwm_init(void)
{
    // Timer0 快速 PWM，Timer2 相位修正 PWM，均为 64 分频。
    // Timer1 由内核配置，不能在这里改它的计数周期。
    TCCR0A = _BV(WGM01) | _BV(WGM00);
    TCCR0B = _BV(CS01) | _BV(CS00);
    TCCR2A = _BV(WGM20);
    TCCR2B = _BV(CS22);
}

void pwm_write(uint8_t pin, int value)
{
    if (pin >= 20)
        return;

    gpio_mode(pin, GPIO_OUTPUT);
    if (value <= 0 || value >= 255)
    {
        gpio_write(pin, value >= 255 ? GPIO_HIGH : GPIO_LOW);
        return;
    }

    switch (pin)
    {
    case 3:  OCR2B = value; TCCR2A |= _BV(COM2B1); break;
    case 5:  OCR0B = value; TCCR0A |= _BV(COM0B1); break;
    case 6:  OCR0A = value; TCCR0A |= _BV(COM0A1); break;
    case 11: OCR2A = value; TCCR2A |= _BV(COM2A1); break;
#ifdef GOOSE_TIMER1_PWM
    // Timer1 与调度器共享，计数范围是 0..249，需缩放占空比。
    case 9:
        OCR1A = (uint16_t)value * 250 / 256;
        TCCR1A |= _BV(COM1A1);
        break;
    case 10:
        OCR1B = (uint16_t)value * 250 / 256;
        TCCR1A |= _BV(COM1B1);
        break;
#endif
    default:
        // 独立 Shell 的 OCR1A 用于调度，D9/D10 和普通 GPIO 一样输出高低电平。
        gpio_write(pin, value >= 128 ? GPIO_HIGH : GPIO_LOW);
    }
}

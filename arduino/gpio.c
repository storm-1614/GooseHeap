// 官方宏 digitalPinToPort 等需要在一个编译单元中定义 Uno 引脚表。
#define ARDUINO_MAIN
#include "gpio.h"
#include "drivers/gpio/gpio.h"

void pinMode(uint8_t pin, uint8_t mode)
{
    gpio_mode(pin, mode);
}

void digitalWrite(uint8_t pin, uint8_t value)
{
    gpio_write(pin, value);
}

int digitalRead(uint8_t pin)
{
    return gpio_read(pin);
}

#include "analog.h"
#include "drivers/adc/adc.h"
#include "drivers/pwm/pwm.h"

void analogReference(uint8_t mode)
{
    adc_set_reference(mode);
}

int analogRead(uint8_t pin)
{
    // Arduino 接受 ADC 通道 0..5 和引脚编号 A0..A5，驱动只认通道。
    return adc_read(pin >= A0 ? pin - A0 : pin);
}

void analogWrite(uint8_t pin, int value)
{
    pwm_write(pin, value);
}

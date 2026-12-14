#include "adc.h"
#include <avr/io.h>

static uint8_t reference = 1; // AVcc

void adc_init(void)
{
    // AVcc 参考电压，启用 ADC。16 MHz 时经 128 分频得到 125 kHz。
    ADMUX = _BV(REFS0);
    ADCSRA = _BV(ADEN) | _BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0);
}

void adc_set_reference(uint8_t mode)
{
    // 只保存 REFS1:0 的值，等下一次采样时一起切换参考电压和通道。
    reference = mode & 3;
}

uint16_t adc_read(uint8_t channel)
{
    if (channel > 5)
        return 0;
    // 当前只有应用任务访问 ADC。转换完成后硬件自动清零 ADSC。
    ADMUX = (reference << REFS0) | channel;
    ADCSRA |= _BV(ADSC);
    while (ADCSRA & _BV(ADSC))
    {
    }
    return ADC;
}

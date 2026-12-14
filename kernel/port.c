#include "port.h"
#include "drivers/adc/adc.h"
#include "drivers/gpio/gpio.h"
#include "drivers/pwm/pwm.h"

void port_init(void)
{
    gpio_mode(13, GPIO_OUTPUT);
    adc_init();
    pwm_init();
}

#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { GPIO_INPUT, GPIO_OUTPUT, GPIO_INPUT_PULLUP };
enum { GPIO_LOW, GPIO_HIGH };

void gpio_mode(uint8_t pin, uint8_t mode);
void gpio_write(uint8_t pin, uint8_t value);
uint8_t gpio_read(uint8_t pin);

#ifdef __cplusplus
}
#endif

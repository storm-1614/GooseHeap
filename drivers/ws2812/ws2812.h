#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void ws2812_init(uint8_t pin);
void ws2812_show(uint8_t pin, const uint8_t *pixels, uint8_t count);

#ifdef __cplusplus
}
#endif

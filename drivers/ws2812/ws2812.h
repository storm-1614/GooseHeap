#pragma once
#include <stdint.h>

void ws2812_init();
void ws2812_show(const uint8_t *pixels, uint8_t count);

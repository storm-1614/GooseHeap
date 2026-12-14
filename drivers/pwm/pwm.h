#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void pwm_init(void);
void pwm_write(uint8_t pin, int value);

#ifdef __cplusplus
}
#endif

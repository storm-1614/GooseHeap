#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void adc_init(void);
void adc_set_reference(uint8_t mode);
uint16_t adc_read(uint8_t channel);

#ifdef __cplusplus
}
#endif

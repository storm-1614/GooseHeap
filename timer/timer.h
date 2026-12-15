#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

extern volatile uint32_t tick;

void timer1_init(void);
uint32_t timer_millis(void);
uint32_t timer_micros(void);
void timer_delay_us(unsigned int us);

#ifdef __cplusplus
}
#endif

#endif

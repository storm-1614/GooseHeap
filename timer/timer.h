#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

extern volatile uint32_t tick;

void timer1_init(void);
uint32_t timer_millis(void);
uint32_t timer_micros(void);
void timer_delay_us(unsigned int us);

#endif

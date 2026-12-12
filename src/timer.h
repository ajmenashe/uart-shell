#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void timer_init(void);   /* Timer0, CTC mode, 1 ms tick */
uint32_t millis(void);   /* ms since boot, read atomically */

#endif

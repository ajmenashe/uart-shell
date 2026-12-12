#ifndef GPIO_H
#define GPIO_H

#include <stdint.h>

/* LED on Arduino pin 13 = PB5 (also the Uno's on-board LED). */

void gpio_init(void);
void gpio_led_set(uint8_t on);
void gpio_led_toggle(void);

/* Blink: period_ms == 0 stops blinking. */
void gpio_blink_start(uint16_t period_ms);
void gpio_blink_update(uint32_t now_ms);

#endif

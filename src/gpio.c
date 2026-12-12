/*
 * gpio.c - LED pin access and non-blocking blink.
 *
 * Datasheet: section "I/O-Ports" (DDRx, PORTx, PINx).
 */
#include <avr/io.h>

#include "gpio.h"

/* The LED is on PB5. _BV(5) = 0b00100000: only bit 5 is set. */
#define LED_MASK _BV(PB5)

void gpio_init(void)
{
    /* Bit 5 of DDRB = 1 makes PB5 an output. Other bits stay untouched. */
    DDRB |= LED_MASK;
}

void gpio_led_set(uint8_t on)
{
    if (on) {
        PORTB |= LED_MASK;      /* bit 5 -> 1: pin driven HIGH, LED lights */
    } else {
        PORTB &= ~LED_MASK;     /* bit 5 -> 0: pin driven LOW, LED off */
    }
}

void gpio_led_toggle(void)
{
    /*
     * Datasheet "I/O-Ports", "Toggling the Pin": writing a 1 to a PINx bit
     * toggles the matching PORTx bit. We use plain '=' (not '|=') because
     * writing 0s to the other bits does nothing, so no read is needed.
     */
    PINB = LED_MASK;
}

/* Blink state (main loop only: no ISR touches it, so no volatile). */
static uint16_t blink_period;   /* ms; 0 = not blinking                  */
static uint32_t blink_last;     /* time of the last toggle (or the start) */
static uint8_t  blink_fresh;    /* 1 = start time not captured yet        */

void gpio_blink_start(uint16_t period_ms)
{
    /* gpio.c has no clock, so the start time is taken from the first
     * gpio_blink_update() after this call. */
    blink_period = period_ms;
    blink_fresh = 1;
}

void gpio_blink_update(uint32_t now_ms)
{
    if (blink_period == 0) {
        return;
    }
    if (blink_fresh) {
        blink_last = now_ms;
        blink_fresh = 0;
        return;
    }
    /* Unsigned subtraction stays correct when the 32-bit counter wraps:
     * e.g. 5 - 0xFFFFFFFB = 10 (mod 2^32). */
    if ((uint32_t)(now_ms - blink_last) >= blink_period) {
        gpio_led_toggle();
        blink_last += blink_period;     /* keep the rhythm, no drift */
    }
}

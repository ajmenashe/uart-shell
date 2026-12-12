/*
 * timer.c - Timer0 1 ms tick.
 *
 * Datasheet: section "8-bit Timer/Counter0 with PWM" (TCCR0A/B, OCR0A,
 * TIMSK0). 16 MHz / 64 prescaler = 250 kHz -> 250 counts = 1 ms.
 */
#include <avr/interrupt.h>
#include <avr/io.h>
#include <util/atomic.h>

#include "timer.h"

static volatile uint32_t ms_ticks;

void timer_init(void)
{
    /* TCCR0A bit WGM01 = 1 (WGM02 stays 0 in TCCR0B): CTC mode, the counter
     * restarts from 0 whenever it reaches OCR0A. */
    TCCR0A = _BV(WGM01);

    /* Counts 0..249 = 250 ticks. 250 ticks at 250 kHz (16 MHz / 64) = 1 ms. */
    OCR0A = 249;

    /* Interrupt on compare match A (TIMSK0.OCIE0A), once per millisecond. */
    TIMSK0 = _BV(OCIE0A);

    /* Last, because writing a clock-select value starts the timer.
     * CS02:0 = 011 -> clk/64 (datasheet "8-bit Timer/Counter0", table of
     * clock select bit descriptions). */
    TCCR0B = _BV(CS01) | _BV(CS00);
}

uint32_t millis(void)
{
    uint32_t copy;

    /* A 32-bit read is four byte loads on an 8-bit CPU; the tick ISR could
     * fire between them and give a torn value. Block interrupts for the copy
     * and restore the previous state afterwards. */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        copy = ms_ticks;
    }
    return copy;
}

ISR(TIMER0_COMPA_vect)
{
    ms_ticks++;     /* store data only; main loop decides what to do */
}

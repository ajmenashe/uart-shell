/*
 * main.c - init hardware, enable interrupts, run the main loop forever.
 *
 * Rule: interrupts only store data; all real work happens here.
 */
#include <avr/interrupt.h>

#include "gpio.h"
#include "shell.h"
#include "timer.h"
#include "uart.h"

int main(void)
{
    gpio_init();
    uart_init();   /* Milestone 2 */
    timer_init();  /* Milestone 4 */
    shell_init();  /* Milestone 3: prints banner and first prompt */

    sei();         /* Milestone 3: global interrupt enable */

    for (;;) {
        shell_poll();  /* consume received bytes, run complete commands */
        gpio_blink_update(millis());  /* Milestone 4: non-blocking blink */
    }
}

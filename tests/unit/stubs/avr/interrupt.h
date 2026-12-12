/* Host stand-in for <avr/interrupt.h>: an ISR is an ordinary function. */
#ifndef STUB_AVR_INTERRUPT_H
#define STUB_AVR_INTERRUPT_H

#define ISR(vector) void vector(void)
#define USART_RX_vect     isr_usart_rx
#define TIMER0_COMPA_vect isr_timer0_compa
#define sei() ((void)0)
#define cli() ((void)0)

#endif

/*
 * Host stand-in for <avr/io.h>: registers are plain variables, so tests can
 * set and inspect them. A test may #define a register name BEFORE including
 * this header (e.g. UDR0 as a logging expression) to replace the variable.
 */
#ifndef STUB_AVR_IO_H
#define STUB_AVR_IO_H

#include <stdint.h>

#define _BV(bit) (1 << (bit))

/* PORTB / LED */
#define PB5 5
volatile uint8_t DDRB, PORTB, PINB;

/* USART0 (datasheet bit positions) */
#define RXCIE0 7
#define RXEN0  4
#define TXEN0  3
#define UCSZ01 2
#define UCSZ00 1
#define UDRE0  5
#define RXC0   7
volatile uint8_t  UCSR0A, UCSR0B, UCSR0C;
volatile uint16_t UBRR0;
#ifndef UDR0
volatile uint8_t UDR0;
#endif

/* Timer0 */
#define WGM01  1
#define CS01   1
#define CS00   0
#define OCIE0A 1
volatile uint8_t TCCR0A, TCCR0B, OCR0A, TIMSK0;

#endif

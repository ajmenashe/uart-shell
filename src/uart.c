/*
 * uart.c - USART0 driver: 9600 baud 8N1, blocking TX, interrupt-driven RX.
 *
 * Datasheet: section "USART0" (UBRR0, UCSR0A/B/C, UDR0) and the table of
 * baud rate settings for fosc = 16 MHz.
 */
#include <avr/interrupt.h>
#include <avr/io.h>
#include <avr/pgmspace.h>

#include "ringbuf.h"
#include "uart.h"

/* Received bytes: written by the RX interrupt, read by the main loop. */
static ringbuf_t rx_ring;

void uart_init(void)
{
    /*
     * Baud rate register (datasheet "USART0", "Internal Clock Generation",
     * normal mode): UBRR0 = F_CPU / (16 * baud) - 1 = 16e6 / 153600 - 1
     * = 103 (truncated). Real rate 9615 baud, 0.2 % off 9600: fine.
     */
    UBRR0 = F_CPU / (16UL * UART_BAUD) - 1;

    /*
     * UCSR0C, "Frame Formats": UMSEL0 = 00 (asynchronous), UPM0 = 00 (no
     * parity), USBS0 = 0 (one stop bit), UCSZ0[1:0] = 11 (8 data bits).
     * That is 8N1.
     */
    UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);

    /* UCSR0B: TXEN0 = transmitter on (takes over PD1). */
    UCSR0B = _BV(TXEN0) | _BV(RXEN0) | _BV(RXCIE0);
    rb_init(&rx_ring);
    /* M3: RXEN0 turns the receiver on (takes over PD0); RXCIE0 raises
     * USART_RX_vect whenever a byte has arrived (UCSR0A bit RXC0). */
}

void uart_putc(char c)
{
    /*
     * UCSR0A bit UDRE0 ("Data Register Empty") is 1 when UDR0 can accept a
     * new byte. Spin until it is set, then write: the hardware shifts the
     * byte out at 9600 baud by itself.
     */
    while (!(UCSR0A & _BV(UDRE0))) {
    }
    UDR0 = c;
}

void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

void uart_puts_P(PGM_P s)
{
    /*
     * AVR has separate flash and RAM address spaces (Harvard), so a normal
     * '*s' would read RAM. pgm_read_byte (LPM instruction) reads flash.
     */
    char c;
    while ((c = (char)pgm_read_byte(s++)) != '\0') {
        uart_putc(c);
    }
}

uint8_t uart_getc(char *c)
{
    /* Main-loop side of the ring buffer. Never blocks: 0 means "nothing yet".
     * No cli()/sei() needed: see ringbuf.h (one writer per index). */
    uint8_t b;

    if (!rb_pop(&rx_ring, &b)) {
        return 0;
    }
    *c = (char)b;
    return 1;
}

ISR(USART_RX_vect)
{
    /* Reading UDR0 gives the byte and clears RXC0, which is what releases
     * the interrupt. If the ring is full rb_push drops it: ISRs only store
     * data and never wait. */
    rb_push(&rx_ring, UDR0);
}

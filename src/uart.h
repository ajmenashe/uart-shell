#ifndef UART_H
#define UART_H

#include <stdint.h>
#include <avr/pgmspace.h>

#define UART_BAUD 9600UL

void uart_init(void);

/* Transmit (blocking: waits for the data register to be empty). */
void uart_putc(char c);
void uart_puts(const char *s);      /* string in RAM   */
void uart_puts_P(PGM_P s);          /* string in flash: uart_puts_P(PSTR("hi")) */

/* Receive (filled by the RX interrupt). Returns 1 and stores a byte in *c
 * if one is waiting, else returns 0. Never blocks. */
uint8_t uart_getc(char *c);

#endif

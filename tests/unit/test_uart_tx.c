/* Host unit tests for the M2 transmit half of src/uart.c. */
#include <stdint.h>
#include <string.h>

/* Log every write to UDR0: each use of the name calls udr_slot() once. */
static uint8_t udr_log[256];
static int     udr_n;
static uint8_t *udr_slot(void) { return &udr_log[udr_n++]; }
#define UDR0 (*udr_slot())

#include "test.h"
#include "../../src/ringbuf.c"
#include "../../src/uart.c"

static void reset(void)
{
    UBRR0 = 0; UCSR0A = _BV(UDRE0); UCSR0B = 0; UCSR0C = 0;
    udr_n = 0;
}

static void test_init_baud_and_frame(void)
{
    reset();
    uart_init();
    CHECK_EQ(UBRR0, 103);                          /* 9600 baud @ 16 MHz */
    CHECK_EQ(UCSR0C, _BV(UCSZ01) | _BV(UCSZ00));   /* 8N1 */
    CHECK(UCSR0B & _BV(TXEN0));
}

static void test_putc_writes_udr0(void)
{
    reset();
    uart_putc('A');
    CHECK_EQ(udr_n, 1);
    CHECK_EQ(udr_log[0], 'A');
}

static void test_puts_sends_every_byte_in_order_without_nul(void)
{
    reset();
    uart_puts("hi\r\n");
    CHECK_EQ(udr_n, 4);
    CHECK(memcmp(udr_log, "hi\r\n", 4) == 0);
}

static void test_puts_P_sends_flash_string(void)
{
    reset();
    uart_puts_P(PSTR("LED on"));
    CHECK_EQ(udr_n, 6);
    CHECK(memcmp(udr_log, "LED on", 6) == 0);
}

static void test_puts_P_empty_string_sends_nothing(void)
{
    reset();
    uart_puts_P(PSTR(""));
    CHECK_EQ(udr_n, 0);
}

int main(void)
{
    RUN(test_init_baud_and_frame);
    RUN(test_putc_writes_udr0);
    RUN(test_puts_sends_every_byte_in_order_without_nul);
    RUN(test_puts_P_sends_flash_string);
    RUN(test_puts_P_empty_string_sends_nothing);
    TEST_REPORT();
}

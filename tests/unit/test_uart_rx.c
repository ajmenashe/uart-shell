/* Host unit tests for the M3 receive half of src/uart.c. */
#include "test.h"
#include "../../src/ringbuf.c"
#include "../../src/uart.c"

static void test_init_enables_receiver_and_rx_interrupt(void)
{
    UCSR0B = 0;
    uart_init();
    CHECK(UCSR0B & _BV(RXEN0));
    CHECK(UCSR0B & _BV(RXCIE0));
    CHECK(UCSR0B & _BV(TXEN0));
}

static void test_getc_on_empty_returns_zero(void)
{
    char c = 'z';
    uart_init();
    CHECK_EQ(uart_getc(&c), 0);
    CHECK_EQ(c, 'z');
}

static void test_isr_stores_byte_for_main_loop(void)
{
    char c = 0;
    uart_init();
    UDR0 = 'k';
    isr_usart_rx();
    CHECK_EQ(uart_getc(&c), 1);
    CHECK_EQ(c, 'k');
    CHECK_EQ(uart_getc(&c), 0);
}

static void test_isr_drops_bytes_when_full(void)
{
    char c;
    uart_init();
    for (int i = 0; i < 100; i++) { UDR0 = (uint8_t)i; isr_usart_rx(); }
    for (int i = 0; i < RB_SIZE - 1; i++) { CHECK_EQ(uart_getc(&c), 1); CHECK_EQ(c, i); }
    CHECK_EQ(uart_getc(&c), 0);
}

int main(void)
{
    RUN(test_init_enables_receiver_and_rx_interrupt);
    RUN(test_getc_on_empty_returns_zero);
    RUN(test_isr_stores_byte_for_main_loop);
    RUN(test_isr_drops_bytes_when_full);
    TEST_REPORT();
}

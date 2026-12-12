/* Host unit tests for src/timer.c. */
#include "test.h"
#include "../../src/timer.c"

static void test_init_configures_ctc_1ms(void)
{
    timer_init();
    CHECK_EQ(TCCR0A, _BV(WGM01));              /* CTC mode */
    CHECK_EQ(OCR0A, 249);                      /* 250 counts */
    CHECK_EQ(TCCR0B, _BV(CS01) | _BV(CS00));   /* clk/64 */
    CHECK(TIMSK0 & _BV(OCIE0A));
    /* 16 MHz / 64 / (249 + 1) = 1000 Hz */
    CHECK_EQ(F_CPU / 64 / (OCR0A + 1), 1000);
}

static void test_isr_increments_and_millis_reads(void)
{
    ms_ticks = 0;
    CHECK_EQ(millis(), 0);
    isr_timer0_compa();
    isr_timer0_compa();
    CHECK_EQ(millis(), 2);
}

static void test_ticks_wrap_at_32_bits(void)
{
    ms_ticks = 0xFFFFFFFFUL;
    isr_timer0_compa();
    CHECK_EQ(millis(), 0);
}

int main(void)
{
    RUN(test_init_configures_ctc_1ms);
    RUN(test_isr_increments_and_millis_reads);
    RUN(test_ticks_wrap_at_32_bits);
    TEST_REPORT();
}

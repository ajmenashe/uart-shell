/* Host unit tests for src/gpio.c (registers are fake variables). */
#include "test.h"
#include "../../src/gpio.c"

static void reset(void)
{
    DDRB = 0;
    PORTB = 0;
    PINB = 0;
}

static void test_init_sets_only_led_pin_as_output(void)
{
    reset();
    DDRB = 0x03;                      /* other pins already outputs */
    gpio_init();
    CHECK_EQ(DDRB, 0x03 | _BV(PB5));  /* PB5 added, rest untouched */
}

static void test_led_set_on_and_off(void)
{
    reset();
    PORTB = 0x01;                     /* an unrelated pin is high */
    gpio_led_set(1);
    CHECK_EQ(PORTB, 0x01 | _BV(PB5));
    gpio_led_set(0);
    CHECK_EQ(PORTB, 0x01);            /* unrelated pin untouched */
}

static void test_toggle_writes_only_the_led_bit_to_pinb(void)
{
    reset();
    gpio_led_toggle();
    CHECK_EQ(PINB, _BV(PB5));   /* hardware then flips PORTB bit 5 */
}

/* Run one update and report whether it toggled the LED (PINB written). */
static int toggled(uint32_t now)
{
    PINB = 0;
    gpio_blink_update(now);
    return PINB == _BV(PB5);
}

static void test_blink_waits_one_period_after_start(void)
{
    reset();
    gpio_blink_start(200);
    CHECK(!toggled(1000));       /* first update only captures the start time */
    CHECK(!toggled(1199));
    CHECK(toggled(1200));        /* exactly one period later */
    CHECK(!toggled(1201));
    CHECK(!toggled(1399));
    CHECK(toggled(1400));        /* rhythm kept: 200 ms after the last toggle */
}

static void test_blink_zero_stops(void)
{
    reset();
    gpio_blink_start(50);
    toggled(0);
    CHECK(toggled(50));
    gpio_blink_start(0);
    CHECK(!toggled(100));
    CHECK(!toggled(100000));
}

static void test_blink_restart_gets_a_fresh_start_time(void)
{
    reset();
    gpio_blink_start(100);
    toggled(0);
    gpio_blink_start(300);       /* new period, new start */
    CHECK(!toggled(5000));       /* captures start = 5000 */
    CHECK(!toggled(5299));
    CHECK(toggled(5300));
}

static void test_blink_survives_32_bit_wraparound(void)
{
    reset();
    gpio_blink_start(100);
    CHECK(!toggled(0xFFFFFFC0UL));            /* start, 64 ms before wrap  */
    CHECK(!toggled(0xFFFFFFFFUL));            /* 63 ms later               */
    CHECK(toggled(0x00000024UL));             /* 100 ms after start, wrapped */
    CHECK(!toggled(0x00000025UL));
    CHECK(toggled(0x00000088UL));             /* next one 100 ms later     */
}

int main(void)
{
    RUN(test_init_sets_only_led_pin_as_output);
    RUN(test_led_set_on_and_off);
    RUN(test_toggle_writes_only_the_led_bit_to_pinb);
    RUN(test_blink_waits_one_period_after_start);
    RUN(test_blink_zero_stops);
    RUN(test_blink_restart_gets_a_fresh_start_time);
    RUN(test_blink_survives_32_bit_wraparound);
    TEST_REPORT();
}

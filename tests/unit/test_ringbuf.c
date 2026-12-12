/* Host unit tests for src/ringbuf.c. */
#include <stdlib.h>

#include "test.h"
#include "../../src/ringbuf.c"

static void test_empty_pop_fails(void)
{
    ringbuf_t rb; uint8_t b = 0x55;
    rb_init(&rb);
    CHECK_EQ(rb_pop(&rb, &b), 0);
    CHECK_EQ(b, 0x55);                      /* untouched */
}

static void test_fifo_order(void)
{
    ringbuf_t rb; uint8_t b;
    rb_init(&rb);
    for (uint8_t i = 1; i <= 5; i++) CHECK_EQ(rb_push(&rb, i), 1);
    for (uint8_t i = 1; i <= 5; i++) { CHECK_EQ(rb_pop(&rb, &b), 1); CHECK_EQ(b, i); }
    CHECK_EQ(rb_pop(&rb, &b), 0);
}

static void test_holds_size_minus_one_then_drops_newest(void)
{
    ringbuf_t rb; uint8_t b;
    rb_init(&rb);
    for (int i = 0; i < RB_SIZE - 1; i++) CHECK_EQ(rb_push(&rb, (uint8_t)i), 1);
    CHECK_EQ(rb_push(&rb, 0xEE), 0);        /* full: rejected */
    CHECK_EQ(rb_push(&rb, 0xEF), 0);
    for (int i = 0; i < RB_SIZE - 1; i++) { CHECK_EQ(rb_pop(&rb, &b), 1); CHECK_EQ(b, i); }
    CHECK_EQ(rb_pop(&rb, &b), 0);           /* the dropped bytes never appear */
}

static void test_wraparound(void)
{
    ringbuf_t rb; uint8_t b;
    rb_init(&rb);
    for (int round = 0; round < 10; round++) {   /* 10 * 20 bytes > 32 slots */
        for (int i = 0; i < 20; i++) CHECK_EQ(rb_push(&rb, (uint8_t)(round * 20 + i)), 1);
        for (int i = 0; i < 20; i++) { CHECK_EQ(rb_pop(&rb, &b), 1); CHECK_EQ(b, (uint8_t)(round * 20 + i)); }
    }
}

static void test_random_ops_match_a_simple_model(void)
{
    ringbuf_t rb; uint8_t model[1024]; int mh = 0, mt = 0; uint8_t b;
    rb_init(&rb);
    srand(1);
    for (int i = 0; i < 10000; i++) {
        if (rand() % 2) {
            uint8_t v = (uint8_t)rand();
            int fits = (mh - mt) < RB_SIZE - 1;
            CHECK_EQ(rb_push(&rb, v), fits);
            if (fits) model[mh++ % 1024] = v;
        } else {
            int has = mh > mt;
            CHECK_EQ(rb_pop(&rb, &b), has);
            if (has) CHECK_EQ(b, model[mt++ % 1024]);
        }
    }
}

int main(void)
{
    RUN(test_empty_pop_fails);
    RUN(test_fifo_order);
    RUN(test_holds_size_minus_one_then_drops_newest);
    RUN(test_wraparound);
    RUN(test_random_ops_match_a_simple_model);
    TEST_REPORT();
}

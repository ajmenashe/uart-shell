#ifndef RINGBUF_H
#define RINGBUF_H

#include <stdint.h>

/*
 * Single-producer, single-consumer byte ring buffer.
 * The producer (the RX interrupt) only writes `head`; the consumer (the main
 * loop) only writes `tail`. Each index is one byte, so reads and writes of it
 * are atomic on AVR and no interrupt masking is needed.
 *
 * One slot is kept empty to tell "full" from "empty", so it holds
 * RB_SIZE - 1 = 31 bytes.
 */
#define RB_SIZE 32                 /* must be a power of two */
#define RB_MASK (RB_SIZE - 1)

typedef struct {
    volatile uint8_t buf[RB_SIZE];
    volatile uint8_t head;         /* next slot to write (producer only) */
    volatile uint8_t tail;         /* next slot to read  (consumer only) */
} ringbuf_t;

void    rb_init(ringbuf_t *rb);
uint8_t rb_push(ringbuf_t *rb, uint8_t byte);   /* 1 = stored, 0 = full, byte dropped */
uint8_t rb_pop(ringbuf_t *rb, uint8_t *byte);   /* 1 = got one, 0 = empty */

#endif

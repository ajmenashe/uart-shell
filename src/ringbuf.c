/*
 * ringbuf.c - fixed-size byte ring buffer, no hardware access.
 * Kept separate from uart.c so it can be unit-tested on the host.
 */
#include "ringbuf.h"

void rb_init(ringbuf_t *rb)
{
    rb->head = 0;
    rb->tail = 0;
}

uint8_t rb_push(ringbuf_t *rb, uint8_t byte)
{
    uint8_t next = (rb->head + 1) & RB_MASK;   /* & MASK wraps 32 -> 0 */

    if (next == rb->tail) {
        return 0;                              /* full: drop the new byte */
    }
    rb->buf[rb->head] = byte;                  /* write data first ...    */
    rb->head = next;                           /* ... then publish it     */
    return 1;
}

uint8_t rb_pop(ringbuf_t *rb, uint8_t *byte)
{
    if (rb->head == rb->tail) {
        return 0;                              /* empty */
    }
    *byte = rb->buf[rb->tail];
    rb->tail = (rb->tail + 1) & RB_MASK;
    return 1;
}

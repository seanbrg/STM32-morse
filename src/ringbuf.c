/*
 * ringbuf.c — single-producer / single-consumer circular buffer.
 *
 * This file has no hardware dependencies, so you could compile and unit-test
 * it on your PC with plain gcc (see the stretch goals in Milestone 8).
 */
#include "ringbuf.h"

bool ringbuf_put(ringbuf_t *rb, uint8_t byte)
{
    uint32_t head = rb->head;
    uint32_t next = (head + 1u) & RINGBUF_MASK;   /* wrap: 63 + 1 -> 0 */

    if (next == rb->tail) {
        return false;            /* full: drop the byte rather than overwrite unread data */
    }

    /* ORDER MATTERS: store the byte FIRST, then publish it by moving head.
     * If head moved first, main could read the slot before the byte was in it.
     * Both are volatile accesses, so the compiler keeps them in this order. */
    rb->data[head] = byte;
    rb->head = next;
    return true;
}

bool ringbuf_get(ringbuf_t *rb, uint8_t *byte)
{
    uint32_t tail = rb->tail;

    if (tail == rb->head) {
        return false;            /* empty */
    }

    /* Same idea in reverse: take the byte FIRST, then free the slot by moving tail. */
    *byte = rb->data[tail];
    rb->tail = (tail + 1u) & RINGBUF_MASK;
    return true;
}

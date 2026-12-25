/*
 * ringbuf.h — a fixed-size circular byte buffer (FIFO) that is safe to share
 * between ONE interrupt handler (the writer) and main (the reader).
 *
 *            write at head ──►            read at tail ──►
 *   buf:  [ . | . | H | E | L | L | O | . ]
 *                   ^tail             ^head
 *   - head == tail             -> empty
 *   - (head + 1) % SIZE == tail -> full (one slot is always left unused, so
 *                                  "full" and "empty" can be told apart)
 *   - when an index reaches the end it wraps to 0: the "ring"
 *
 * WHY THIS NEEDS NO LOCKS (single producer, single consumer):
 *   Only the ISR ever writes `head`, and only main ever writes `tail`. Each side
 *   just READS the other's index. On a 32-bit CPU, reading or writing an aligned
 *   32-bit value is a single instruction, so a partial update is never visible.
 *   If both sides wrote the same index, interrupts would have to be disabled around
 *   the update (cpsid i / cpsie i). The M0+ has no LDREX/STREX atomic instructions.
 */
#ifndef RINGBUF_H
#define RINGBUF_H

#include <stdbool.h>
#include <stdint.h>

/* Must be a power of two, so `& (SIZE - 1)` can replace `% SIZE`.
 * (The M0+ has no divide instruction, so % would call a slow library routine.) */
#define RINGBUF_SIZE 64u
#define RINGBUF_MASK (RINGBUF_SIZE - 1u)

typedef struct {
    /* All volatile: the ISR changes these "behind main's back". Without volatile,
     * main could keep `head` in a CPU register and never notice new data, and
     * the compiler could reorder the data write after the head update. */
    volatile uint8_t data[RINGBUF_SIZE];
    volatile uint32_t head;   /* next slot to WRITE: only the producer (ISR) changes it */
    volatile uint32_t tail;   /* next slot to READ: only the consumer (main) changes it */
} ringbuf_t;

bool ringbuf_put(ringbuf_t *rb, uint8_t byte);   /* false if full (byte dropped) */
bool ringbuf_get(ringbuf_t *rb, uint8_t *byte);  /* false if empty               */

#endif /* RINGBUF_H */

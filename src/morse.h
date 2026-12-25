/*
 * morse.h — Morse code encoder and interrupt-driven sender.
 *
 * TIMING (everything is a multiple of one "unit", the length of a dot)
 *   dot  .   LED on   1 unit         gap inside a letter     LED off 1 unit
 *   dash -   LED on   3 units        gap between letters     LED off 3 units
 *                                    gap between words       LED off 7 units
 *   unit = 1200 / WPM milliseconds   (12 WPM → 100 ms; the standard "PARIS" timing)
 *
 * HOW IT FITS TOGETHER
 *   main ──morse_send('S')──► morse queue ──► TIM3 interrupt ──► LED
 *                             (ring buffer)   morse_timer_tick() runs the
 *                                             state machine and restarts the
 *                                             timer for the next element
 */
#ifndef MORSE_H
#define MORSE_H

#include <stdbool.h>
#include <stdint.h>

#define MORSE_DEFAULT_WPM 12u

void morse_init(void);                 /* LED off, idle, default speed        */
void morse_set_wpm(uint32_t wpm);      /* speed in words per minute (1..60)   */

/* Queue one character for sending. Returns false if the queue is full.
 * Never waits: the timer interrupt does the actual sending in the background. */
bool morse_send(char c);

bool morse_busy(void);                 /* true while anything is still sending */

/* The pattern for a character, e.g. 'S' → "...", 'a' → ".-".
 * Returns NULL (0) for characters Morse has no code for (they're skipped). */
const char *morse_lookup(char c);

/* Called ONLY by TIM3_IRQHandler when the current element's time is up. */
void morse_timer_tick(void);

#endif /* MORSE_H */

/*
 * morse.c — turns queued characters into LED on/off timing, driven entirely
 * by the TIM3 interrupt.
 *
 * PRINCIPLE OF OPERATION
 * Every timer interrupt signals that the previously started element has ended.
 * morse_timer_tick() then decides what comes next, sets the LED, and restarts
 * the timer for that element's length. Nothing ever waits or loops on time.
 *
 * Example: "SO" at 12 WPM (unit = 100 ms). Each row is one interrupt:
 *
 *   tick  what just finished    decision                     LED   restart for
 *   ----  --------------------  ---------------------------  ----  -----------
 *   kick  (idle)                get 'S' → "...", 1st symbol   ON    1 unit
 *   1     dot                   more symbols → intra gap      off   1 unit
 *   2     gap                   2nd '.'                       ON    1 unit
 *   3     dot                   intra gap                     off   1 unit
 *   4     gap                   3rd '.'                       ON    1 unit
 *   5     dot                   letter done → letter gap      off   3 units
 *   6     gap                   get 'O' → "---", '-'          ON    3 units
 *   ...
 *   n     gap                   queue empty → stop, go idle   off   (stopped)
 */
#include "morse.h"
#include "gpio.h"
#include "ringbuf.h"
#include "timer.h"

/* ---- The code table ----------------------------------------------------
 * International Morse code. `const` places it in flash (.rodata), so it
 * uses no RAM. Index 0 = 'A', 1 = 'B', and so on. */
static const char *const letters[26] = {
    ".-",   "-...", "-.-.", "-..",  ".",    "..-.", "--.",  "....", "..",   /* A-I */
    ".---", "-.-",  ".-..", "--",   "-.",   "---",  ".--.", "--.-", ".-.",  /* J-R */
    "...",  "-",    "..-",  "...-", ".--",  "-..-", "-.--", "--..",         /* S-Z */
};

static const char *const digits[10] = {
    "-----", ".----", "..---", "...--", "....-",                            /* 0-4 */
    ".....", "-....", "--...", "---..", "----.",                            /* 5-9 */
};

const char *morse_lookup(char c)
{
    if (c >= 'a' && c <= 'z') {
        c = (char)(c - 'a' + 'A');      /* lowercase → uppercase: Morse has no case */
    }
    if (c >= 'A' && c <= 'Z') {
        return letters[c - 'A'];        /* 'A' - 'A' = 0, 'B' - 'A' = 1, ...        */
    }
    if (c >= '0' && c <= '9') {
        return digits[c - '0'];
    }
    return 0;                           /* no Morse code for this character         */
}

/* ---- Sender state ------------------------------------------------------
 * Shared between main (morse_send) and the timer interrupt (morse_timer_tick),
 * so all of it is volatile.
 *
 * The queue reverses the roles of the UART receive buffer:
 *   producer = main (morse_send)    consumer = timer interrupt (morse_timer_tick)
 */
static ringbuf_t queue;

static volatile bool idle = true;          /* true = timer stopped, nothing sending   */
static volatile bool led_is_on = false;    /* what the element that just ended was    */
static const char *volatile symbol = 0;    /* next '.' or '-' of the current letter,
                                              or 0 when no letter is in progress     */

/* Length of one unit. It is computed here, in main's context, because division is
 * slow on the M0+ (no divide instruction). The interrupt only multiplies,
 * which IS a single instruction. */
static volatile uint32_t unit_ms = 1200u / MORSE_DEFAULT_WPM;

/* Morse elements in units */
#define DOT_UNITS          1u
#define DASH_UNITS         3u
#define SYMBOL_GAP_UNITS   1u   /* between the dots/dashes of one letter        */
#define LETTER_GAP_UNITS   3u   /* between letters                             */
#define WORD_GAP_EXTRA     4u   /* a space adds 4 to the 3 already waited = 7   */

/* Briefly hold off interrupts (see the race explained in morse_send). */
static inline void interrupts_off(void) { __asm volatile("cpsid i" ::: "memory"); }
static inline void interrupts_on(void)  { __asm volatile("cpsie i" ::: "memory"); }

void morse_init(void)
{
    gpio_clear(LED_PIN);
    led_is_on = false;
    symbol = 0;
    idle = true;
}

void morse_set_wpm(uint32_t wpm)
{
    if (wpm < 1u)  { wpm = 1u; }
    if (wpm > 60u) { wpm = 60u; }        /* 20 ms units: still visible        */
    unit_ms = 1200u / wpm;               /* a single 32-bit write: atomic     */
}

bool morse_busy(void)
{
    return !idle;
}

bool morse_send(char c)
{
    /* 1. Put the character in the queue. If the queue is full, tell the caller. */
    if (!ringbuf_put(&queue, (uint8_t)c)) {
        return false;
    }

    /* 2. If the sender is idle (timer stopped), kick it off.
     *
     * `idle` is shared with the timer interrupt, which sets it to true when
     * the queue runs dry. Checking `idle` and then starting the timer is two
     * steps, and an interrupt landing between them could change `idle`
     * in between. Switching interrupts off for these few instructions makes
     * the check-and-start one indivisible (atomic) step. (The character is put
     * in the queue BEFORE the check, so the interrupt can never stop with it
     * still waiting.)
     *
     * The kick: start the timer for 2 ms (the minimum, see timer_start_ms).
     * When it fires, morse_timer_tick() finds no letter in progress, takes this
     * character from the queue and starts sending, so all sending logic stays
     * in one place. */
    interrupts_off();
    if (idle) {
        idle = false;
        timer_start_ms(2u);
    }
    interrupts_on();
    return true;
}

/* Restart the timer for `units` Morse units. */
static void wait_units(uint32_t units)
{
    timer_start_ms(units * unit_ms);
}

/* Turn the LED on for one symbol ('.' or '-') and time it. */
static void start_symbol(char s)
{
    gpio_set(LED_PIN);
    led_is_on = true;
    wait_units(s == '-' ? DASH_UNITS : DOT_UNITS);
}

/* ---- The state machine: runs inside TIM3_IRQHandler --------------------
 * Short and fast: no printing, no division, no waiting. */
void morse_timer_tick(void)
{
    /* CASE 1: a dot or dash just finished, so the LED goes off for a gap. */
    if (led_is_on) {
        gpio_clear(LED_PIN);
        led_is_on = false;

        if (symbol != 0 && *symbol != '\0') {
            wait_units(SYMBOL_GAP_UNITS);   /* more symbols in this letter */
        } else {
            symbol = 0;                     /* letter finished             */
            wait_units(LETTER_GAP_UNITS);
        }
        return;
    }

    /* CASE 2: a gap just finished, and the current letter has more symbols. */
    if (symbol != 0 && *symbol != '\0') {
        start_symbol(*symbol++);            /* send this one, move to the next */
        return;
    }

    /* CASE 3: no letter in progress, so take the next character from the queue.
     * The loop skips characters that have no Morse code. */
    uint8_t c;
    while (ringbuf_get(&queue, &c)) {
        if (c == ' ') {
            /* Word gap. The letter gap (3 units) has already passed,
             * so 4 more make the 7 that Morse requires. */
            wait_units(WORD_GAP_EXTRA);
            return;
        }

        const char *pattern = morse_lookup((char)c);
        if (pattern != 0) {
            symbol = pattern;
            start_symbol(*symbol++);        /* first symbol of the new letter */
            return;
        }
        /* unknown character (e.g. '!'): skip it and try the next one */
    }

    /* CASE 4: the queue is empty, so everything has been sent. Stop the timer. */
    timer_stop();
    idle = true;
}

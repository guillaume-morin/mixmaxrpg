/* sim/events.c -- fixed-size ring buffer. See events.h. */

#include "sim/events.h"

void events_clear(EventQueue *q) {
    q->head  = 0;
    q->count = 0;
}

void events_push(EventQueue *q, const SimEvent *ev) {
    if (q->count == EVENT_QUEUE_CAP) {
        /* Drop the oldest: the view prefers fresh feedback. */
        q->head = (q->head + 1) % EVENT_QUEUE_CAP;
        q->count--;
    }
    const int tail = (q->head + q->count) % EVENT_QUEUE_CAP;
    q->items[tail] = *ev;
    q->count++;
}

bool events_pop(EventQueue *q, SimEvent *out) {
    if (q->count == 0) return false;
    *out    = q->items[q->head];
    q->head = (q->head + 1) % EVENT_QUEUE_CAP;
    q->count--;
    return true;
}

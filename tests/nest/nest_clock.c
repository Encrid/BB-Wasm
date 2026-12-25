/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The clock of the nest rule: a thread that sleeps and wakes as the watchdog
** of the backend does. A call is late when this thread woke NEST_LATE times
** after the deadline of the call and the call still runs. A machine that is
** slow to wake the watchdog is as slow to wake this thread, so a fixed time
** is not the measure. A stop with fewer beats passes: the rule prints the latest
** stop, and claims no bound of its time.
*/
#include <string.h>

#include "nest.h"

static void beat(void *arg)
{
    nest_t *n = arg;

    while (!atomic_load(&n->quit)) {
        os_event_wait(n->wake, NEST_MS);
        atomic_fetch_add(&n->beats, 1);
    }
}

int nest_clock_start(nest_t *n)
{
    n->wake = os_event_create();
    if (n->wake)
        n->clock = os_thread_start(beat, n, NEST_CLOCK_STACK);
    return (n->clock == nullptr);
}

void nest_clock_stop(nest_t *n)
{
    atomic_store(&n->quit, true);
    if (n->clock) {
        os_event_set(n->wake);
        os_thread_join(n->clock);
    }
    if (n->wake)
        os_event_free(n->wake);
}

/*
** Says if a call that still runs is late. The first look after the deadline
** keeps the count of the clock.
*/
bool nest_is_late(nest_t *n, nest_end_t *end)
{
    uint32_t beats = atomic_load(&n->beats);

    if (!end->past && os_get_now() < end->deadline)
        return (false);
    if (!end->past)
        end->from = beats;
    end->past = true;
    return (beats - end->from >= n->late);
}

/*
** Keeps the latest stop of a timed outer call: the time and the beats of the
** clock after its deadline.
*/
void nest_note_stop(nest_t *n, int failed)
{
    uint32_t beats = n->end.past ? atomic_load(&n->beats) - n->end.from : 0;
    bool stopped = failed > 0 && n->step.limit == NEST_TIME
        && strstr(n->err.text, "interrupt") && n->spent >= n->step.amount;

    if (stopped && n->spent - n->step.amount > n->latest)
        n->latest = n->spent - n->step.amount;
    if (stopped && beats > n->latest_beats)
        n->latest_beats = beats;
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The thread inputs of the nest rule: a timed call on a second thread, on its
** own instance of the same module, while the main thread makes a timed call.
** The watchdog adds a tick to the whole engine, so the call of the other
** thread must go on past a tick that was not for it, and must still stop at
** its own end after a call of the main thread with a later end. An earlier
** timed call of its instance leaves no deadline to the call.
*/
#include <stdio.h>
#include <string.h>

#include "nest.h"
#include "os.h"

int nest_thread_late(void *ud, const uint64_t *args, uint64_t *results);

/*
** The late entry of the instance of the second thread: it tells the main
** thread that the call runs, and gives 1 when the main thread is done, or
** when the call is late by the clock of the rule.
*/
int nest_thread_late(void *ud, [[maybe_unused]] const uint64_t *args,
    uint64_t *results)
{
    nest_t *n = ud;

    atomic_store(&n->t_inside, true);
    results[0] = atomic_load(&n->t_stop)
        || nest_is_late(n, &n->t_end);
    return (0);
}

static void second(void *arg)
{
    nest_t *n = arg;
    backend_err_t err = {};

    n->api.instance_set_timeout(n->t_i, NEST_MS);
    (void)n->api.call(n->t_first, &n->t_status, &err);
    n->t_status = -1;
    n->t_start = os_get_now();
    n->t_end = (nest_end_t){ .deadline = n->t_start + n->t_timeout };
    n->api.instance_set_timeout(n->t_i, n->t_timeout);
    n->t_failed = n->api.call(n->t_f, &n->t_status, &err);
    n->t_spent = os_get_now() - n->t_start;
    snprintf(n->t_text, sizeof(n->t_text), "%s", n->t_failed ? err.text : "");
    atomic_store(&n->t_over, true);
}

/*
** Runs the call of the second thread with a timeout, and the call f of the
** main thread with a timeout once the second call runs. Then the second call
** ends if release is set, else at its own timeout or when it is late.
** Gives the result of the main call.
*/
static int both(nest_t *n, uint64_t timeout, enum nest_func f,
    uint64_t own, bool release)
{
    backend_err_t err = {};
    int32_t status = -1;
    os_thread_t *t = nullptr;
    int failed = -1;

    n->t_timeout = timeout;
    atomic_store(&n->t_inside, false);
    atomic_store(&n->t_stop, false);
    atomic_store(&n->t_over, false);
    t = os_thread_start(second, n, NEST_THREAD_STACK);
    if (!t)
        return (NEST_NO_THREAD);
    while (!atomic_load(&n->t_inside) && !atomic_load(&n->t_over))
        ;
    n->step.count = 0;
    n->start = os_get_now();
    n->end = (nest_end_t){ .deadline = n->start + own };
    n->api.instance_set_timeout(n->i, own);
    failed = n->api.call(n->f[f], &status, &err);
    atomic_store(&n->t_stop, release);
    os_thread_join(t);
    return (failed);
}

static const char *long_fault(nest_t *n)
{
    int failed = both(n, NEST_THREAD_LONG, NEST_SPIN_TIME, 2 * NEST_MS,
        true);

    if (failed == NEST_NO_THREAD)
        return ("the system gave no second thread");
    if (failed <= 0)
        return ("a timed call of the main thread did not stop");
    if (n->t_failed && n->t_spent < NEST_THREAD_LONG)
        return ("a call stopped before its own deadline by the timeout of a "
            "call on another thread");
    if (!n->t_failed && n->t_status != 0)
        return ("a call on another thread gave a wrong result");
    return (nullptr);
}

static const char *short_fault(nest_t *n)
{
    int failed = both(n, NEST_THREAD_SHORT, NEST_JUST, NEST_THREAD_LONG,
        false);

    if (failed == NEST_NO_THREAD)
        return ("the system gave no second thread");
    if (failed)
        return ("a call of the main thread with room failed");
    if (n->t_failed <= 0 || !strstr(n->t_text, "interrupt"))
        return ("a call ran past its timeout after a call on another thread");
    if (n->t_spent < NEST_THREAD_SHORT)
        return ("a call on another thread stopped before its own timeout");
    return (nullptr);
}

/*
** Checks the 2 thread inputs. With a cut, at most 1 call here ends late, and
** the other cuts need the watchdog to be in time, so a call has more beats than
** in the seeds. Gives 1 and prints "threads: " on a fault.
*/
int nest_threads(nest_t *n)
{
    const char *fault = "the second thread has no instance";

    if (n->late < NEST_LATE_THREADS)
        n->late = NEST_LATE_THREADS;
    if (nest_make_instance(n))
        return (1);
    n->t_i = nest_instance(n, n->m, true);
    n->t_f = n->t_i ? n->api.instance_get_func(n->t_i, "spin_time", &n->err)
        : nullptr;
    n->t_first = n->t_f ? n->api.instance_get_func(n->t_i, "inner", &n->err)
        : nullptr;
    if (n->t_first)
        fault = long_fault(n);
    if (n->t_first && !fault)
        fault = short_fault(n);
    if (n->t_i)
        n->api.instance_destroy(n->t_i);
    n->t_i = nullptr;
    if (fault)
        printf("threads: %s: %s\n", fault, n->t_text);
    return (fault != nullptr);
}

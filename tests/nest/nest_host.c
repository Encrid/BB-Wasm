/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "nest.h"
#include "os.h"

int nest_host(void *ud, const uint64_t *args, uint64_t *results);
int nest_late(void *ud, const uint64_t *args, uint64_t *results);
int nest_via(void *ud, const uint64_t *args, uint64_t *results);

static void direct(nest_t *n, nest_inner_t *in)
{
    backend_err_t err = {};
    int32_t status = -1;

    in->ran = true;
    if (in->time && n->step.limit != NEST_TIME)
        n->end = (nest_end_t){ .deadline = os_get_now() + in->time };
    if (in->time)
        n->api.instance_set_timeout(n->cur_at, in->time);
    if (in->work)
        n->api.instance_set_work_limit(n->cur_at, in->work);
    in->failed = n->api.call(n->cur_f, &status, &err);
    if (!in->failed && status != 0)
        in->failed = -1;
    snprintf(in->text, sizeof(in->text), "%s", err.text);
}

/*
** Makes 1 inner call: on the instance of the outer call, on another instance
** of the same module, or on that first instance through a call of the plain
** module, which has no work limit. The limits of the inner call are set
** just before it, so a call of the plain module that never makes it leaves
** none behind.
*/
static void inner_call(nest_t *n, nest_inner_t *in)
{
    backend_err_t err = {};
    int32_t status = -1;
    enum nest_func f = NEST_JUST;

    if (in->spin)
        f = n->step.limit == NEST_TIME || in->time ? NEST_SPIN_TIME
            : NEST_SPIN_WORK;
    n->cur = in;
    n->cur_at = in->via == NEST_OTHER ? n->other : n->i;
    n->cur_f = in->via == NEST_OTHER ? n->f_other[f] : n->f[f];
    if (in->via == NEST_THROUGH)
        (void)n->api.call(n->f_pass, &status, &err);
    else
        direct(n, in);
}

/*
** The host entry of the outer call: it makes the inner calls of the step on
** the instance of the outer call or others, then gives 0.
*/
int nest_host(void *ud, [[maybe_unused]] const uint64_t *args,
    uint64_t *results)
{
    nest_t *n = ud;
    uint32_t k = 0;

    while (k < n->step.count)
        inner_call(n, &n->step.inner[k++]);
    results[0] = 0;
    return (0);
}

/*
** The host entry of the plain module: it makes the inner call that
** inner_call kept.
*/
int nest_via(void *ud, [[maybe_unused]] const uint64_t *args,
    uint64_t *results)
{
    nest_t *n = ud;

    direct(n, n->cur);
    results[0] = 0;
    return (0);
}

/*
** Gives 1 when the call is late by the clock of the rule: a spin then ends, and
** the rule sees a call that ran past its limits.
*/
int nest_late(void *ud, [[maybe_unused]] const uint64_t *args,
    uint64_t *results)
{
    nest_t *n = ud;

    results[0] = nest_is_late(n, &n->end);
    return (0);
}

bool nest_set(const nest_step_t *s)
{
    uint32_t k = 0;

    while (k < s->count && !s->inner[k].work)
        k++;
    return (k < s->count);
}

bool nest_timed(const nest_step_t *s)
{
    uint32_t k = 0;

    while (k < s->count && !s->inner[k].time)
        k++;
    return (k < s->count);
}

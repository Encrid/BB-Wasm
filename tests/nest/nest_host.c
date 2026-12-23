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

static void inner_call(nest_t *n, nest_inner_t *in)
{
    backend_err_t err = {};
    int32_t status = -1;
    enum nest_func f = NEST_JUST;

    if (in->spin)
        f = n->step.limit == NEST_TIME || in->time ? NEST_SPIN_TIME
            : NEST_SPIN_WORK;
    in->ran = true;
    if (in->time)
        n->api.instance_set_timeout(n->i, in->time);
    if (in->work)
        n->api.instance_set_work_limit(n->i, in->work);
    in->failed = n->api.call(n->f[f], &status, &err);
    if (!in->failed && status != 0)
        in->failed = -1;
    snprintf(in->text, sizeof(in->text), "%s", err.text);
}

/*
** The host entry of the outer call: it makes the inner calls of the step on
** the same instance, then gives 0.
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
** Gives 1 when NEST_LATE has passed since the outer call started: a spin then
** ends, and the rule sees a call that ran past its limits.
*/
int nest_late(void *ud, [[maybe_unused]] const uint64_t *args,
    uint64_t *results)
{
    const nest_t *n = ud;

    results[0] = os_get_now() - n->start > NEST_LATE;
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

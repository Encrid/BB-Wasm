/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "nest.h"

static const char *past(const nest_step_t *s, bool drained)
{
    if (s->fits && drained)
        return ("an outer call kept the work that an inner call spent");
    if (s->limit == NEST_WORK && nest_set(s))
        return ("an outer call ran past its work limit after a host entry set "
            "the work limit of an inner call");
    if (s->limit == NEST_WORK)
        return (s->count ? "an outer call ran past its work limit after an "
            "inner call" : "an outer call ran past its work limit");
    return (s->count ? "an outer call ran past its timeout after an inner "
        "call" : "an outer call ran past its timeout");
}

static const char *outer_fault(const nest_step_t *s, int failed,
    const char *text, bool drained, uint64_t elapsed)
{
    bool stops = s->limit == NEST_TIME || (s->limit == NEST_WORK
        && (!s->fits || drained));
    bool spent = failed > 0 && strstr(text, "all fuel consumed");

    if (failed > 0 && strstr(text, "interrupt") && s->limit == NEST_TIME
        && elapsed < s->amount)
        return ("an outer call stopped before its own timeout");
    if (failed > 0 && strstr(text, "interrupt") && s->limit != NEST_TIME
        && nest_timed(s))
        return ("an outer call with no timeout stopped by the timeout of an "
            "inner call");
    if (spent && nest_set(s) && (s->limit == NEST_TIME || !stops))
        return ("an outer call ran out of the work it had left after a host "
            "entry set the work limit of an inner call");
    if (!stops)
        return (failed ? "an outer call that fits its limits failed" : nullptr);
    if (!failed)
        return (past(s, drained));
    return (strstr(text, s->limit == NEST_TIME ? "interrupt"
        : "all fuel consumed") ? nullptr : "an outer call failed for another "
        "cause");
}

static const char *inner_fault(const nest_step_t *s, const nest_inner_t *in,
    bool after_set, bool cut_short)
{
    bool late = strstr(in->text, "interrupt") != nullptr;

    if (!in->ran)
        return (cut_short ? nullptr : "an inner call did not run");
    if (in->work == NEST_TIGHT)
        return (in->failed > 0 ? nullptr : "an inner call with too little "
            "fuel did not stop");
    if (in->spin && !in->failed && s->limit == NEST_TIME)
        return ("an inner call ran past the timeout of the call around it");
    if (in->spin && !in->failed && s->limit == NEST_WORK)
        return ("an inner call ran past the work of the call around it");
    if (in->spin)
        return (in->failed > 0 ? nullptr : "an inner call ran past its own "
            "limit");
    if (!in->failed || (late && (s->limit == NEST_TIME || in->time)))
        return (nullptr);
    return (after_set ? "an inner call ran out of the work it had left after "
        "a host entry set the work limit of an inner call" : "an inner call "
        "with room failed");
}

/*
** Checks 1 step against the rule: each call stops by the nearest limit of its
** own and of the calls around it, an inner call spends the work of the call
** around it, and each outer call has its own limits again after its inner
** calls. An inner call that never ran holds only if the timeout of the outer
** call stopped it first, as a loaded machine can. Gives 1 and prints
** "seed <n>: " on a fault.
*/
int nest_check(nest_t *n, uint64_t seed, uint32_t k, int failed)
{
    const nest_step_t *s = &n->step;
    const nest_inner_t *last = &s->inner[s->count ? s->count - 1 : 0];
    bool drained = s->count && last->spin && last->work != NEST_TIGHT;
    const char *fault = nullptr;
    const char *text = "it gave its result";
    bool cut_short = failed > 0 && s->limit == NEST_TIME
        && strstr(n->err.text, "interrupt");
    uint32_t j = 0;
    nest_step_t before = *s;

    nest_reach(n);
    while (!fault && j < s->count) {
        before.count = j;
        fault = inner_fault(s, &s->inner[j], nest_set(&before), cut_short);
        text = s->inner[j++].text;
    }
    if (!fault) {
        fault = outer_fault(s, failed, n->err.text, drained, n->spent);
        text = failed ? n->err.text : "it gave its result";
    }
    if (fault)
        printf("seed %llu: input %u: %s: %s\n", (unsigned long long)seed, k,
            fault, text);
    return (fault != nullptr);
}

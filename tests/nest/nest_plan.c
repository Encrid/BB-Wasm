/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "nest.h"

static uint64_t next(uint64_t *rng)
{
    uint64_t z = (*rng += 0x9E37'79B9'7F4A'7C15ull);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBull;
    return (z ^ (z >> 31));
}

/*
** The forced edges, 1 for each seed in turn: an inner call that spins past the
** timeout of the call around it, past its work, past its work when the outer
** call fits its limit, an inner timeout in a call with no limit, a short inner
** timeout in a timed call, and a tight limit set before an inner call.
*/
static void force(nest_step_t *s, uint32_t forced)
{
    static const nest_step_t edges[NEST_FORCED] = {
        { .limit = NEST_TIME, .amount = 2 * NEST_MS, .count = 1,
            .inner = { { .spin = true } } },
        { .limit = NEST_WORK, .amount = 200'000, .count = 1,
            .inner = { { .spin = true } } },
        { .limit = NEST_WORK, .amount = 200'000, .count = 1, .fits = true,
            .inner = { { .spin = true } } },
        { .limit = NEST_NONE, .count = 1,
            .inner = { { .time = 2 * NEST_MS, .spin = true } } },
        { .limit = NEST_TIME, .amount = 4 * NEST_MS, .count = 1,
            .inner = { { .time = NEST_MS } } },
        { .limit = NEST_WORK, .amount = 200'000, .count = 1, .fits = true,
            .inner = { { .work = NEST_TIGHT } } },
        { .limit = NEST_WORK, .amount = 200'000, .count = 1,
            .inner = { { .spin = true, .via = NEST_THROUGH } } },
        { .limit = NEST_TIME, .amount = 4 * NEST_MS, .count = 1,
            .inner = { { .time = NEST_MS, .spin = true, .via = NEST_OTHER } } },
        { .limit = NEST_TIME, .amount = 4 * NEST_MS, .count = 1,
            .inner = { { .time = NEST_MS, .spin = true,
                .via = NEST_THROUGH } } }
    };

    *s = edges[forced % NEST_FORCED];
}

static void inner(nest_inner_t *in, uint64_t *rng)
{
    uint64_t pick = next(rng) % 3;

    in->work = pick == 0 ? 0 : (pick == 1 ? NEST_TIGHT : NEST_ROOM);
    in->time = next(rng) % 2 ? (1 + next(rng) % 4) * NEST_MS : 0;
    in->via = (enum nest_via)(next(rng) % NEST_VIAS);
}

/*
** Makes 1 step: the forced edge of the seed, or the limit of the outer call
** and up to NEST_INNER inner calls that its host entry makes. Only the last
** inner call may spin, and only with a limit to stop it. A spin in a call with
** a work limit has no timeout of its own, so it spends all the work left.
*/
void nest_plan(nest_step_t *s, uint64_t *rng, uint32_t forced)
{
    uint32_t k = 0;
    nest_inner_t *last;

    memset(s, 0, sizeof(*s));
    if (forced < UINT32_MAX) {
        force(s, forced);
        return;
    }
    s->limit = (enum nest_limit)(next(rng) % NEST_LIMITS);
    s->amount = s->limit == NEST_TIME ? (1 + next(rng) % 4) * NEST_MS
        : 100'000 + next(rng) % 900'000;
    s->fits = s->limit == NEST_WORK && next(rng) % 2;
    s->count = (uint32_t)(next(rng) % (NEST_INNER + 1));
    while (k < s->count)
        inner(&s->inner[k++], rng);
    last = &s->inner[s->count ? s->count - 1 : 0];
    last->spin = s->count && next(rng) % 2 && (s->limit != NEST_NONE
        || last->work || last->time);
    last->time = s->limit == NEST_WORK && last->spin ? 0 : last->time;
}

void nest_reach(nest_t *n)
{
    const nest_step_t *s = &n->step;
    const nest_inner_t *last = &s->inner[s->count ? s->count - 1 : 0];
    bool spin = s->count && last->spin;
    uint32_t k = 0;

    for (; k < s->count; k++) {
        n->reach[NEST_INNER_SPENT] += s->inner[k].work == NEST_TIGHT;
        n->reach[NEST_OTHER_SEEN] += s->inner[k].via == NEST_OTHER;
    }
    n->reach[NEST_THROUGH_SPIN] += s->limit == NEST_WORK && spin && !s->fits
        && last->via == NEST_THROUGH;
    n->reach[NEST_TIME_OTHER] += s->limit == NEST_TIME && spin && last->time
        && last->time < s->amount && last->via == NEST_OTHER;
    n->reach[NEST_TIME_THROUGH] += s->limit == NEST_TIME && spin && last->time
        && last->time < s->amount && last->via == NEST_THROUGH;
    n->reach[NEST_TIME_INNER] += s->limit == NEST_TIME && s->count && !spin;
    n->reach[NEST_TIME_SPIN] += s->limit == NEST_TIME && spin;
    n->reach[NEST_WORK_SET] += s->limit == NEST_WORK && nest_set(s);
    n->reach[NEST_WORK_SPIN] += s->limit == NEST_WORK && spin && !s->fits;
    n->reach[NEST_FITS_DRAINED] += s->fits && spin && last->work != NEST_TIGHT;
    n->reach[NEST_FREE_TIMED] += s->limit == NEST_NONE && nest_timed(s);
    n->reach[NEST_ALONE] += !s->count;
}

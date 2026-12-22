/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "twin_gen.h"
#include "twin_host.h"

static const char *const TEST_SLICEGEN_PHASES[] = { "act", "walk" };

constexpr uint32_t TEST_SLICES_MAX = 16;

static uint32_t slice_bounds[TEST_SLICES_MAX][2];

static uint32_t slice_count;

static void slice_hear([[maybe_unused]] void *ud, const bridge_record_t *r)
{
    if (r->len == 10 && !memcmp(r->text, "slice rows", 10)
        && slice_count < TEST_SLICES_MAX) {
        slice_bounds[slice_count][0] = r->arg[0];
        slice_bounds[slice_count++][1] = r->arg[1];
    }
}

static uint32_t slice_next(uint32_t from)
{
    uint32_t best = slice_count;

    for (uint32_t k = 0; k < slice_count; k++)
        if (slice_bounds[k][0] == from && (best == slice_count
            || slice_bounds[k][1] < slice_bounds[best][1]))
            best = k;
    return (best);
}

/*
** The rule of the slices: the slices of a split of K, or 1 for 0, cover the
** rows from 0 to the count, each row in one slice and the slices in order.
*/
static bool slice_rule(uint32_t split, uint32_t rows)
{
    uint32_t at = 0;
    uint32_t k;
    uint32_t walked = 0;

    while (walked < slice_count) {
        k = slice_next(at);
        if (k == slice_count || slice_bounds[k][1] < at)
            return (false);
        slice_bounds[k][0] = TWIN_GEN_FAR;
        at = slice_bounds[k][1];
        walked++;
    }
    return (at == rows && slice_count == (split ? split : 1u));
}

static void slice_load(twin_t *h, uint32_t split, uint32_t rows)
{
    bridge_artifact_t a;
    bridge_setting_t given = { .key = "rows", .kind = BRIDGE_INT,
        .v = { .i = rows } };

    twin_state(&a, "game:slices@0.1.0", "twin-slices");
    a.cfg.spawns = 32;
    a.cfg.split = (uint8_t)split;
    a.cfg.settings = &given;
    a.cfg.setting_count = 1;
    twin_load(h, &a);
}

void test_run_slicegen(twin_t *h, uint64_t seed)
{
    uint64_t s = seed;
    uint32_t split = twin_gen_next(&s) % 7;
    uint32_t rows = 1u + twin_gen_next(&s) % 20;

    slice_count = 0;
    h->cfg.phases = TEST_SLICEGEN_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.threads = 4;
    h->sink = slice_hear;
    if (twin_open(h))
        return;
    slice_load(h, split, rows);
    test_run_phases(h, TEST_SLICEGEN_PHASES, 2);
    twin_close(h);
    printf("the slice rule %s for seed %llu: split %u, rows %u, %u slices\n",
        slice_rule(split, rows) ? "held" : "failed",
        (unsigned long long)seed, split, rows, slice_count);
}

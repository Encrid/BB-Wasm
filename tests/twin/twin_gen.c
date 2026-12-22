/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "twin_gen.h"
#include "twin_host.h"

static const char *const TEST_GEN_PHASES[] = { "gen" };

static bool gen_passed[TWIN_GEN_CALLS + 1];

static uint32_t gen_faults;

static void gen_hear(void *ud, const bridge_record_t *r)
{
    if (r->len == 6 && !memcmp(r->text, "gen ok", 6)
        && r->arg[0] <= TWIN_GEN_CALLS)
        gen_passed[r->arg[0]] = true;
    else if (twin_fault_at(r->text, (int)r->len) >= 0)
        gen_faults++;
    else
        twin_hear(ud, r);
}

static uint32_t gen_compare(uint64_t seed)
{
    twin_call_t c;
    uint32_t wrong = 0;

    for (uint32_t i = 1; i <= TWIN_GEN_CALLS; i++) {
        c = twin_gen_call(seed, i);
        if (twin_gen_passes(&c) == gen_passed[i])
            continue;
        wrong++;
        printf("seed %llu call %u: op %u slot %u table %u field %u first %u "
            "count %u: the rule says %s, the backend says %s\n",
            (unsigned long long)seed, i, c.op, c.slot, c.table, c.field,
            c.first, c.count, gen_passed[i] ? "fault" : "pass",
            gen_passed[i] ? "pass" : "fault");
    }
    return (wrong);
}

static uint32_t gen_silent(void)
{
    uint32_t passed = 0;

    for (uint32_t i = 1; i <= TWIN_GEN_CALLS; i++)
        passed += gen_passed[i];
    return (TWIN_GEN_CALLS - passed - gen_faults);
}

static void gen_load(host_t *h, uint64_t seed, bool blind)
{
    bridge_artifact_t a;
    bridge_setting_t given = { .key = "seed", .kind = BRIDGE_INT,
        .v = { .i = (int64_t)seed } };

    twin_state(&a, "game:gen@0.1.0", blind ? "twin-gen-blind" : "twin-gen");
    a.cfg.spawns = 16;
    a.cfg.settings = &given;
    a.cfg.setting_count = 1;
    a.cfg.max_system_failures = TWIN_GEN_CALLS;
    host_load(h, &a);
}

/*
** Runs the calls that the seed of the argument gives, one in each frame, and
** checks each outcome against the rule of twin_gen.h. A letter b after the
** seed loads the module that is built with the row check of a cell removed.
*/
void test_run_gen(host_t *h)
{
    char *end;
    uint64_t seed = strtoull(h->arg, &end, 10);
    uint32_t wrong;

    memset(gen_passed, 0, sizeof(gen_passed));
    gen_faults = 0;
    h->cfg.phases = TEST_GEN_PHASES;
    h->cfg.phase_count = 1;
    h->cfg.budget.sparse_sets = 1;
    h->sink = gen_hear;
    if (host_open(h))
        return;
    gen_load(h, seed, *end == 'b');
    for (uint32_t i = 0; i < TWIN_GEN_CALLS; i++)
        (void)bridge_run_phase(h->w, "gen");
    host_close(h);
    wrong = gen_compare(seed) + gen_silent();
    printf("the rule %s for seed %llu: %u calls, %u faults\n",
        wrong ? "failed" : "held", (unsigned long long)seed, TWIN_GEN_CALLS,
        gen_faults);
    test_run_slicegen(h, seed);
}

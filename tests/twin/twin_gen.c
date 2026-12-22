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

static const char *const TEST_GEN_PHASES[] = { "gen", "dump" };

/* What the module logged: the calls that passed, and the sums they read. */
typedef struct {
    bool passed[TWIN_GEN_CALLS + 1];
    uint32_t sum[TWIN_GEN_CALLS + 1];
    uint32_t faults;
    uint32_t dump;
    bool dumped;
} gen_log_t;

/* The model of the cells of the span: 8 bytes of x and y, and 4 of by. */
typedef struct {
    uint8_t spot[TWIN_GEN_ROWS][8];
    uint8_t lit[TWIN_GEN_ROWS][4];
} gen_model_t;

static gen_log_t gen_log;

static void gen_hear(void *ud, const bridge_record_t *r)
{
    if (r->len == 6 && !memcmp(r->text, "gen ok", 6)
        && r->arg[0] <= TWIN_GEN_CALLS) {
        gen_log.passed[r->arg[0]] = true;
        gen_log.sum[r->arg[0]] = r->arg[1];
    } else if (r->len == 8 && !memcmp(r->text, "gen dump", 8)) {
        gen_log.dump = r->arg[1];
        gen_log.dumped = true;
    } else if (twin_fault_at(r->text, (int)r->len) >= 0)
        gen_log.faults++;
    else
        twin_hear(ud, r);
}

static void put(uint8_t *to, uint32_t v, bool real)
{
    float f = (float)v;

    memcpy(to, real ? (const void *)&f : &v, 4);
}

static void model_start(gen_model_t *m, uint64_t seed)
{
    for (uint32_t i = 0; i < TWIN_GEN_ROWS; i++) {
        put(m->spot[i], twin_gen_start(seed, i, 0), true);
        put(m->spot[i] + 4, twin_gen_start(seed, i, 1), true);
        put(m->lit[i], twin_gen_start(seed, i, 2), false);
    }
}

static uint8_t *model_cell(gen_model_t *m, uint32_t slot, uint32_t row)
{
    return (slot == 0 ? m->spot[row] : m->lit[row]);
}

/* Gives the sum that a call that passes reads, and makes its writes. */
static uint32_t model_call(gen_model_t *m, const twin_call_t *c,
    uint32_t frame)
{
    uint32_t sum = TWIN_GEN_BASIS;
    uint32_t offset = TWIN_GEN_OFFSET[c->field];
    uint32_t count = c->op < 2 ? 1 : c->count;
    uint8_t *cell;

    for (uint32_t k = 0; k < count; k++) {
        cell = model_cell(m, c->slot, c->first + k);
        if (c->op == 0 || c->op == 2)
            sum = twin_gen_mix(sum, cell + offset, 4);
        else if (c->op == 4)
            sum = twin_gen_mix(sum, cell, c->field < 2 ? 8 : 4);
        else if (c->op == 5 && c->field < 2) {
            put(cell, twin_gen_value(frame, k, 0), true);
            put(cell + 4, twin_gen_value(frame, k, 1), true);
        } else
            put(cell + (c->op == 5 ? 0 : offset),
                twin_gen_value(frame, k, c->field), c->field < 2);
    }
    return (sum);
}

static void print_call(uint64_t seed, uint32_t i, const twin_call_t *c,
    const char *what)
{
    printf("seed %llu call %u: op %u slot %u table %u field %u first %u "
        "count %u: %s\n", (unsigned long long)seed, i, c->op, c->slot,
        c->table, c->field, c->first, c->count, what);
}

/*
** Compares each call with the rule of twin_gen.h and with the model: a call
** passes when the rule says so, and reads the bytes that the model holds.
*/
static uint32_t gen_compare(uint64_t seed)
{
    static gen_model_t m;
    static char what[96];
    twin_call_t c;
    uint32_t wrong = 0;
    uint32_t sum;

    model_start(&m, seed);
    for (uint32_t i = 1; i <= TWIN_GEN_CALLS; i++) {
        c = twin_gen_call(seed, i);
        if (twin_gen_passes(&c) != gen_log.passed[i]) {
            wrong++;
            print_call(seed, i, &c, gen_log.passed[i]
                ? "the rule says fault, the backend says pass"
                : "the rule says pass, the backend says fault");
            continue;
        }
        if (!gen_log.passed[i])
            continue;
        sum = model_call(&m, &c, i);
        if (sum == gen_log.sum[i])
            continue;
        wrong++;
        snprintf(what, sizeof(what), "the model reads the sum %u, the "
            "backend reads %u", sum, gen_log.sum[i]);
        print_call(seed, i, &c, what);
    }
    sum = twin_gen_mix(TWIN_GEN_BASIS, m.spot, sizeof(m.spot));
    sum = twin_gen_mix(sum, m.lit, sizeof(m.lit));
    if (!gen_log.dumped || sum != gen_log.dump) {
        wrong++;
        printf("seed %llu: the model holds the cells of the sum %u, the "
            "backend holds %u\n", (unsigned long long)seed, sum,
            gen_log.dump);
    }
    return (wrong);
}

/*
** Gives 1 for each call that neither passed nor failed, and 1 when less than a
** quarter of the calls passed.
*/
static uint32_t gen_silent(void)
{
    uint32_t passed = 0;

    for (uint32_t i = 1; i <= TWIN_GEN_CALLS; i++)
        passed += gen_log.passed[i];
    return (TWIN_GEN_CALLS - passed - gen_log.faults
        + (passed * 4 < TWIN_GEN_CALLS));
}

static void gen_load(twin_t *h, uint64_t seed, bool blind)
{
    bridge_artifact_t a;
    bridge_setting_t given = { .key = "seed", .kind = BRIDGE_INT,
        .v = { .i = (int64_t)seed } };

    twin_state(&a, "game:gen@0.1.0", blind ? "twin-gen-blind" : "twin-gen");
    a.cfg.spawns = 16;
    a.cfg.settings = &given;
    a.cfg.setting_count = 1;
    a.cfg.max_system_failures = TWIN_GEN_CALLS;
    twin_load(h, &a);
}

/*
** Runs the calls that the seed of the argument gives, one in each frame, then
** the dump of the cells. It checks each outcome against the rule of
** twin_gen.h, and each value read against the model. A letter b after the
** seed loads the module that is built with the row check of a cell removed.
*/
void test_run_gen(twin_t *h)
{
    char *end;
    uint64_t seed = strtoull(h->arg, &end, 10);
    uint32_t wrong;

    memset(&gen_log, 0, sizeof(gen_log));
    h->cfg.phases = TEST_GEN_PHASES;
    h->cfg.phase_count = 2;
    h->cfg.budget.sparse_sets = 1;
    h->sink = gen_hear;
    twin_backend(h, *end == 'b');
    if (twin_open(h))
        return;
    gen_load(h, seed, *end == 'b');
    for (uint32_t i = 0; i < TWIN_GEN_CALLS; i++)
        (void)bridge_run_phase(h->w, "gen");
    (void)bridge_run_phase(h->w, "dump");
    twin_close(h);
    wrong = gen_compare(seed) + gen_silent();
    printf("the rule %s for seed %llu: %u calls, %u faults\n",
        wrong ? "failed" : "held", (unsigned long long)seed, TWIN_GEN_CALLS,
        gen_log.faults);
    twin_backend(h, false);
    test_run_slicegen(h, seed);
}

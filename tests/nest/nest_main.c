/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The nest rule: for each seed, generated outer calls with a timeout, a work
** limit or no limit, whose host entry makes inner calls on the same instance,
** on another instance, or through a call with no work limit, each with or
** without a timeout and a work limit of its own. Each seed starts
** with 1 forced edge. The rule: each call stops by the nearest limit of its own
** and of the calls around it, an inner call spends the work of the call around
** it, and an outer call has its own limits again after its inner calls. The
** first row word is whole, or the name of a cut of tests/cuts/wasm_cut.c. Each seed
** runs, and stops at its first fault. Then the thread inputs run:
** tests/nest/nest_thread.c. With a cut, NEST_FAILS_CUT seeds that fail are
** enough: no more seed runs then. The thread inputs run for each cut, since the
** claim of 3 cuts comes from them only.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nest.h"
#include "os.h"
#include "rows.h"

static const char *const NEST_REACH_NAMES[NEST_KINDS] = {
    "a timed outer call with an inner call that does not spin",
    "a timed outer call with an inner call that spins",
    "an outer call with a work limit and a limit set for an inner call",
    "an outer call with a work limit and an inner call that spins",
    "an outer call that fits its work, with an inner call that spins",
    "an outer call with no limit and a timed inner call",
    "an inner call that spends all of its fuel",
    "an outer call with no inner call",
    "an inner call on another instance",
    "an inner call that spins through a call with no work limit, in an outer "
        "call with a work limit",
    "a timed outer call with a spinning inner call on another instance with a "
        "shorter timeout",
    "a timed outer call with a spinning inner call through a call with no "
        "work limit, with a shorter timeout"
};

static uint64_t nest_seeds[NEST_SEEDS];
static uint32_t nest_seed_count;

static int run_seed(nest_t *n, uint64_t seed)
{
    static const enum nest_func outer[NEST_LIMITS] = { NEST_SHORT,
        NEST_OUTER_TIME, NEST_OUTER_WORK };
    uint64_t rng = seed;
    int32_t status = -1;
    uint32_t k = 0;
    int failed = nest_make_instance(n);

    while (!failed && k < NEST_STEPS) {
        nest_plan(&n->step, &rng, k ? UINT32_MAX : (uint32_t)seed);
        n->err.text[0] = '\0';
        if (n->step.limit == NEST_TIME)
            n->api.instance_set_timeout(n->i, n->step.amount);
        if (n->step.limit == NEST_WORK)
            n->api.instance_set_work_limit(n->i, n->step.amount);
        n->start = os_get_now();
        n->end = (nest_end_t){ .deadline = n->start + (n->step.limit
            == NEST_TIME ? n->step.amount : 0) };
        failed = n->api.call(n->f[n->step.fits ? NEST_SHORT
            : outer[n->step.limit]], &status, &n->err);
        n->spent = os_get_now() - n->start;
        nest_note_stop(n, failed);
        failed = !failed && status != 1 ? -1 : failed;
        failed = nest_check(n, seed, k++, failed);
    }
    return (failed);
}

static void say_reach(const nest_t *n)
{
    uint32_t k = 0;

    while (k < NEST_KINDS && n->reach[k])
        k++;
    if (k == NEST_KINDS)
        printf("the nest rule reached each kind of input\n");
    else
        printf("the nest rule reached no input: %s\n", NEST_REACH_NAMES[k]);
}

static int run(int argc, char **argv)
{
    nest_t n = {};
    uint32_t held = 0;
    uint32_t k = 0;

    if (argc < 2 || nest_open(&n, argv[1]))
        return (nest_close(&n), 1);
    bool threads = false;
    uint32_t fails = strcmp(argv[1], "whole") ? NEST_FAILS_CUT : UINT32_MAX;

    while (k < nest_seed_count && k - held < fails)
        held += !run_seed(&n, nest_seeds[k++]);
    say_reach(&n);
    printf("the latest stop: %llu us and %u beats after its deadline\n",
        (unsigned long long)(n.latest / 1'000), n.latest_beats);
    threads = !nest_threads(&n);
    printf("the nest rule %s for the %s build: %u seeds hold of %u\n",
        held == nest_seed_count && threads ? "held" : "failed", argv[1], held,
        k);
    nest_close(&n);
    return (held != nest_seed_count || !threads);
}

static bool read_seeds(const char *path)
{
    FILE *f = fopen(path, "r");
    char word[32];
    char *end = nullptr;
    bool good = f != nullptr;

    while (good && fscanf(f, "%31s", word) == 1) {
        good = nest_seed_count < NEST_SEEDS && *word >= '0' && *word <= '9';
        if (good)
            nest_seeds[nest_seed_count++] = strtoull(word, &end, 10);
        good = good && !*end;
    }
    if (f)
        (void)fclose(f);
    return (good && nest_seed_count > 0);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc < 2 || !read_seeds(argv[1]))
        return (printf("FAIL: give the file of the seeds, then a build or "
            "none\n"), 1);
    return (argc > 2 ? run(argc - 1, argv + 1) : rows_run(run));
}

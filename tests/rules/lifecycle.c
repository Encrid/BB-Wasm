/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: a seeded run of load, unload, refused load and frames over a few
** modules keeps each invariant after each step:
** - each module is in 1 state, and the list of the world agrees with the model;
** - a stopped module runs no system;
** - a module stops exactly at its max_system_failures, never before or after;
** - a refused load leaves nothing;
** - an unload gives back the whole share, so the next load of the whole share
**   is not refused.
** Each seed starts with the steps that the random steps can miss: a refused
** load, a load of flaky, its frames up to its stop, a frame while it stops,
** and a load and an unload of namer. Each kind of step must be reached across
** the seeds, else the rule fails.
** The false input "late-stop" gives the module 1 failure more than the model
** expects. Then the module stops 1 frame late, and the rule fails by its claim.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

static const char *const FLAKY = "test:flaky@0.1.0";
static const char *const NAMER = "game:namer@0.1.0";
static const char *const BAD = "game:badterm@0.1.0";

enum sim_state : uint8_t { SIM_ABSENT = 0, SIM_RUNNING = 1, SIM_STOPPED = 2 };

enum sim_reach : uint8_t {
    REACH_LOAD = 0,
    REACH_UNLOAD,
    REACH_NAMER_LOAD,
    REACH_NAMER_UNLOAD,
    REACH_REFUSED,
    REACH_RUNNING_FRAME,
    REACH_STOPPED_FRAME,
    REACH_STOP,
    REACH_COUNT
};

static const char *const SIM_REACH_NAMES[REACH_COUNT] = {
    "load", "unload", "namer-load", "namer-unload", "refused",
    "running-frame", "stopped-frame", "stop"
};

static uint32_t sim_reach[REACH_COUNT];

typedef struct {
    uint64_t rng;
    bool late;
    enum sim_state flaky;
    enum sim_state namer;
    int64_t max;
    int64_t failures;
    uint32_t trips;
    char fault[160];
} sim_t;

static uint64_t sim_next(sim_t *s)
{
    s->rng ^= s->rng << 13;
    s->rng ^= s->rng >> 7;
    s->rng ^= s->rng << 17;
    return (s->rng);
}

static void sim_hear(void *ud, const bridge_record_t *r)
{
    sim_t *s = ud;

    if (r->identity && !strcmp(r->identity, FLAKY) && r->len >= 4
        && !memcmp(r->text, "trip", 4))
        s->trips++;
}

static void state_flaky(const sim_t *s, bridge_artifact_t *a)
{
    host_state_wasm(a, FLAKY, "flaky-always");
    a->cfg.spawns = BRIDGE_NONE;
    a->cfg.on_error = BRIDGE_SKIP;
    a->cfg.max_system_failures = s->late ? s->max + 1 : s->max;
}

static void state_namer(bridge_artifact_t *a)
{
    host_state_wasm(a, NAMER, "namer");
    a->cfg.spawns = 32;
    a->cfg.persistent = 64;
}

static int sim_fail(sim_t *s, const char *what)
{
    if (!s->fault[0])
        snprintf(s->fault, sizeof(s->fault), "%s", what);
    return (1);
}

static enum sim_state seen_state(const bridge_module_info_t *info, int n,
    const char *identity)
{
    int i = 0;

    while (i < n && strcmp(info[i].identity, identity))
        i++;
    if (i == n)
        return (SIM_ABSENT);
    return (info[i].state == BRIDGE_STOPPED ? SIM_STOPPED : SIM_RUNNING);
}

static int sim_check(sim_t *s, bridge_world_t *w)
{
    bridge_module_info_t info[8];
    int n = bridge_list_modules(w, info, 8);
    int want = (s->flaky != SIM_ABSENT) + (s->namer != SIM_ABSENT);

    if (n != want)
        return (sim_fail(s, "the list holds another count of modules"));
    if (seen_state(info, n, FLAKY) != s->flaky)
        return (sim_fail(s, "flaky is in another state than the model"));
    if (seen_state(info, n, NAMER) != s->namer)
        return (sim_fail(s, "namer is in another state than the model"));
    if (seen_state(info, n, BAD) != SIM_ABSENT)
        return (sim_fail(s, "a refused load left its module"));
    return (0);
}

static int sim_frame(sim_t *s, bridge_world_t *w)
{
    uint32_t before = s->trips;

    if (bridge_run_phase(w, "update") || bridge_run_phase(w, "present"))
        return (sim_fail(s, "a frame was refused"));
    if (s->flaky == SIM_STOPPED && s->trips != before)
        return (sim_fail(s, "a stopped module ran a system"));
    if (s->flaky == SIM_RUNNING && s->trips == before)
        return (sim_fail(s, "a running module ran no system"));
    sim_reach[s->flaky == SIM_STOPPED ? REACH_STOPPED_FRAME
        : REACH_RUNNING_FRAME] += s->flaky != SIM_ABSENT;
    if (s->flaky == SIM_RUNNING && ++s->failures == s->max) {
        s->flaky = SIM_STOPPED;
        sim_reach[REACH_STOP]++;
    }
    return (0);
}

static int sim_step_flaky(sim_t *s, bridge_world_t *w)
{
    bridge_artifact_t a;

    state_flaky(s, &a);
    if (s->flaky == SIM_ABSENT) {
        if (bridge_load(w, &a))
            return (sim_fail(s, "the load of flaky was refused"));
        s->flaky = SIM_RUNNING;
        s->failures = 0;
        sim_reach[REACH_LOAD]++;
    } else {
        if (bridge_unload(w, FLAKY))
            return (sim_fail(s, "the unload of flaky was refused"));
        s->flaky = SIM_ABSENT;
        sim_reach[REACH_UNLOAD]++;
    }
    return (0);
}

static int sim_step_namer(sim_t *s, bridge_world_t *w)
{
    bridge_artifact_t a;

    if (s->namer != SIM_ABSENT) {
        if (bridge_unload(w, NAMER))
            return (sim_fail(s, "the unload of namer was refused"));
        s->namer = SIM_ABSENT;
        sim_reach[REACH_NAMER_UNLOAD]++;
        return (0);
    }
    state_namer(&a);
    if (bridge_load(w, &a))
        return (sim_fail(s, "the whole share was not given back"));
    s->namer = SIM_RUNNING;
    sim_reach[REACH_NAMER_LOAD]++;
    return (0);
}

static int sim_refused(sim_t *s, bridge_world_t *w)
{
    bridge_artifact_t a;

    host_state_wasm(&a, BAD, "badterm");
    if (!bridge_load(w, &a))
        return (sim_fail(s, "a bad module was loaded"));
    sim_reach[REACH_REFUSED]++;
    return (0);
}

static int sim_step(sim_t *s, bridge_world_t *w)
{
    uint64_t op = sim_next(s);

    switch (op % 4) {
    case 0:
        return (sim_step_flaky(s, w));
    case 1:
        return (sim_step_namer(s, w));
    case 2:
        return (sim_refused(s, w));
    default:
        return (sim_frame(s, w));
    }
}

/* The steps that the random steps can miss, each checked as a step. */
static int sim_start(sim_t *s, bridge_world_t *w)
{
    int bad = sim_refused(s, w) || sim_check(s, w)
        || sim_step_flaky(s, w) || sim_check(s, w);

    for (int64_t f = 0; f <= s->max && !bad; f++)
        bad = sim_frame(s, w) || sim_check(s, w);
    for (int n = 0; n < 2 && !bad; n++)
        bad = sim_step_namer(s, w) || sim_check(s, w);
    return (bad);
}

static int sim_run(host_t *h, uint64_t seed, bool late)
{
    sim_t s = { .rng = seed ? seed : 1, .late = late };
    int steps = 0;
    int bad = 0;

    s.max = 1 + (int64_t)(sim_next(&s) % 4);
    h->cfg.budget.persistent = 64;
    h->w = bridge_create(&h->cfg, sim_hear, &s);
    if (!h->w) {
        printf("seed %llu: bridge_create refused\n", (unsigned long long)seed);
        return (1);
    }
    bad = sim_start(&s, h->w);
    while (steps < 40 && !bad) {
        bad = sim_step(&s, h->w);
        bad = bad || sim_check(&s, h->w);
        steps++;
    }
    if (bridge_destroy(h->w))
        bad = sim_fail(&s, "bridge_destroy refused");
    h->w = nullptr;
    if (bad)
        printf("seed %llu: step %d: %s\n", (unsigned long long)seed, steps,
            s.fault);
    return (bad);
}

int main(int argc, char **argv)
{
    host_t h;
    FILE *f;
    unsigned long long seed;
    int seeds = 0;
    int failed = 0;
    bool late;

    setvbuf(stdout, nullptr, _IONBF, 0);
    if (argc != 3 || (strcmp(argv[1], "sim") && strcmp(argv[1], "late-stop")))
        return (printf("use: lifecycle-rules sim|late-stop <seeds>\n"), 2);
    late = !strcmp(argv[1], "late-stop");
    f = fopen(argv[2], "r");
    if (!f)
        return (printf("cannot open the seed file\n"), 2);
    while (fscanf(f, "%llu", &seed) == 1) {
        host_init(&h, 1, argv);
        failed += sim_run(&h, seed, late);
        seeds++;
    }
    fclose(f);
    host_free_modules();
    printf("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        printf(" %s %u", SIM_REACH_NAMES[r], sim_reach[r]);
    printf("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!sim_reach[r]) {
            printf("the seeds did not reach %s\n", SIM_REACH_NAMES[r]);
            failed++;
        }
    }
    printf("the lifecycle: %d seeds, %d fail\n", seeds, failed);
    return (failed ? 1 : 0);
}

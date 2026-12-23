/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: in each frame, each observer of a module reads through
** include/bridge_wasm_observer.h each trigger that the steps of the frame
** make for it, and no other: the count, the entity of each id, the events of
** each trigger, and, through bridge_has_column, whether the table of the
** entity holds the type. A trigger at the count and a list past the last
** observer trap.
** Usage: triggers-rules <seeds>, then 1 row a line on the input: the name of
** the module to load, wtrig or a module of a cut.
** For each seed, 1 load runs 8 frames of steps over 16 entities, at most 1
** step for an entity in a frame. The first 3 frames force each kind of step:
** a first attach, an attach again, a detach, the destroy of a holder, an
** attach after a detach, and the destroy of an entity that holds nothing.
** The 5 frames after them take 2 to 4 entities that live, and a step that the
** state of each allows. The model of Bridge for 1 step of an entity in a
** barrier: an attach to an entity that does not hold the type tells 'all'
** ENTER | ATTACH, an attach again tells it ATTACH, and a detach or the destroy
** of a holder tells 'all' and 'left' LEAVE. The destroy of an entity that
** holds nothing tells no observer.
** Then 2 loads probe the traps, each with 1 frame: the trigger at the count,
** and the list past the last observer.
** Each kind of step, a frame of 2 triggers or more, a told last observer, and
** each trap must be reached across the seeds, else the rule fails. A module
** built with a check of the header cut out must fail by this claim.
*/
#include <stdio.h>
#include <string.h>

#include "host.h"
#include "memo.h"
#include "rows.h"

constexpr uint32_t TRIG_FRAMES = 8;
constexpr uint32_t TRIG_ENTITIES = 16;
constexpr uint32_t TRIG_STEPS = TRIG_FRAMES * TRIG_ENTITIES;

enum trig_step : uint8_t {
    STEP_ATTACH = 1,
    STEP_DETACH = 2,
    STEP_DESTROY = 3
};

enum trig_state : uint8_t {
    STATE_BARE = 0,
    STATE_HELD = 1,
    STATE_DEAD = 2
};

enum trig_reach : uint8_t {
    REACH_ENTER = 0,
    REACH_AGAIN,
    REACH_DETACH,
    REACH_DESTROY_HELD,
    REACH_REENTER,
    REACH_DESTROY_BARE,
    REACH_MANY,
    REACH_LAST,
    REACH_TRAP_TRIGGER,
    REACH_TRAP_LIST,
    REACH_COUNT
};

static const char *const TRIG_REACH_NAMES[REACH_COUNT] = {
    "enter", "again", "detach", "destroy-held", "reenter", "destroy-bare",
    "many", "last-observer", "trap-trigger", "trap-list"
};

static const char *const TRIG_OBSERVERS[2] = { "all", "left" };

static uint32_t trig_reach[REACH_COUNT];

typedef struct {
    uint32_t count;
    uint32_t sum;
} trig_seen_t;

typedef struct {
    trig_seen_t got[2];
    bool untrapped;
    bool trapped;
} trig_heard_t;

typedef struct {
    bridge_value_t items[TRIG_STEPS];
    uint32_t count;
    trig_seen_t want[TRIG_FRAMES][2];
    enum trig_state state[TRIG_ENTITIES];
    bool held_once[TRIG_ENTITIES];
} trig_input_t;

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static uint32_t mix(uint32_t h, uint32_t v)
{
    for (uint32_t i = 0; i < 4; i++)
        h = (h ^ ((v >> (8 * i)) & 0xffu)) * 16777619u;
    return (h);
}

/* Adds a trigger to what an observer must read: as the module sums it. */
static void add_trigger(trig_seen_t *seen, uint32_t e, uint32_t events,
    uint32_t held)
{
    seen->count++;
    seen->sum += mix(mix(mix(2166136261u, e), events), held);
}

static void add_attach(trig_input_t *in, uint32_t f, uint32_t e)
{
    bool held = in->state[e] == STATE_HELD;

    if (held)
        trig_reach[REACH_AGAIN]++;
    else
        trig_reach[in->held_once[e] ? REACH_REENTER : REACH_ENTER]++;
    add_trigger(&in->want[f][0], e, held ? (uint32_t)BRIDGE_ON_ATTACH
        : (uint32_t)(BRIDGE_ON_ENTER | BRIDGE_ON_ATTACH), 1);
    in->state[e] = STATE_HELD;
    in->held_once[e] = true;
}

/* A step in the list of the module, and its triggers in the model. */
static void add_step(trig_input_t *in, uint32_t f, uint32_t e,
    enum trig_step kind)
{
    uint32_t held = kind == STEP_DETACH ? 0 : 2;

    in->items[in->count++].i = (int64_t)(f * 256u + e * 4u + kind);
    if (kind == STEP_ATTACH) {
        add_attach(in, f, e);
        return;
    }
    if (in->state[e] != STATE_HELD) {
        trig_reach[REACH_DESTROY_BARE]++;
        in->state[e] = STATE_DEAD;
        return;
    }
    trig_reach[kind == STEP_DETACH ? REACH_DETACH : REACH_DESTROY_HELD]++;
    add_trigger(&in->want[f][0], e, BRIDGE_ON_LEAVE, held);
    add_trigger(&in->want[f][1], e, BRIDGE_ON_LEAVE, held);
    in->state[e] = kind == STEP_DETACH ? STATE_BARE : STATE_DEAD;
}

/* A step that the state of the entity allows. */
static enum trig_step pick_step(uint64_t *x, enum trig_state state)
{
    uint64_t r = next(x) % 8;

    if (state == STATE_BARE)
        return (r == 0 ? STEP_DESTROY : STEP_ATTACH);
    if (r < 4)
        return (STEP_ATTACH);
    return (r < 6 ? STEP_DETACH : STEP_DESTROY);
}

static void make_frame(uint64_t *x, trig_input_t *in, uint32_t f)
{
    uint32_t want = 2 + (uint32_t)(next(x) % 3);
    uint32_t start = (uint32_t)(next(x) % TRIG_ENTITIES);
    uint32_t taken = 0;
    uint32_t e;

    for (uint32_t j = 0; j < TRIG_ENTITIES && taken < want; j++) {
        e = (start + j * 7u) % TRIG_ENTITIES;
        if (in->state[e] == STATE_DEAD)
            continue;
        add_step(in, f, e, pick_step(x, in->state[e]));
        taken++;
    }
}

/* The 3 forced frames, then the frames of the seed. */
static void make_input(uint64_t *x, trig_input_t *in)
{
    *in = (trig_input_t){};
    add_step(in, 0, 0, STEP_ATTACH);
    add_step(in, 0, 1, STEP_ATTACH);
    add_step(in, 1, 0, STEP_ATTACH);
    add_step(in, 1, 1, STEP_DETACH);
    add_step(in, 2, 0, STEP_DESTROY);
    add_step(in, 2, 1, STEP_ATTACH);
    add_step(in, 2, 2, STEP_DESTROY);
    for (uint32_t f = 3; f < TRIG_FRAMES; f++)
        make_frame(x, in, f);
    for (uint32_t f = 0; f < TRIG_FRAMES; f++) {
        trig_reach[REACH_MANY] += in->want[f][0].count >= 2;
        trig_reach[REACH_LAST] += in->want[f][1].count >= 1;
    }
}

static bool has_text(const bridge_record_t *r, const char *text)
{
    uint32_t len = (uint32_t)strlen(text);

    for (uint32_t i = 0; r->text && i + len <= r->len; i++) {
        if (!memcmp(r->text + i, text, len))
            return (true);
    }
    return (false);
}

static void hear(void *ud, const bridge_record_t *r)
{
    trig_heard_t *got = ud;

    for (int o = 0; o < 2; o++) {
        if (r->system && !strcmp(r->system, TRIG_OBSERVERS[o]) && r->len == 4
            && !memcmp(r->text, "seen", 4)) {
            got->got[o].count += r->arg[0];
            got->got[o].sum += r->arg[1];
        }
    }
    if (r->len == 9 && !memcmp(r->text, "untrapped", 9))
        got->untrapped = true;
    if (has_text(r, "'all' failed"))
        got->trapped = true;
}

static bridge_world_t *load(host_t *h, const char *module,
    const trig_input_t *in, int64_t probe, trig_heard_t *got)
{
    bridge_setting_list_t list = { .item = BRIDGE_INT, .count = in->count,
        .items = in->items };
    bridge_setting_t s[2] = {
        { .key = "steps", .kind = BRIDGE_LIST, .v = { .l = &list } },
        { .key = "probe", .kind = BRIDGE_INT, .v = { .i = probe } }
    };
    bridge_artifact_t a;
    bridge_world_t *w = bridge_create(&h->cfg, hear, got);

    if (!w)
        return (nullptr);
    host_state_wasm(&a, "game:trig@0.1.0", module);
    a.cfg.spawns = 32;
    a.cfg.settings = s;
    a.cfg.setting_count = 2;
    if (!bridge_load(w, &a))
        return (w);
    (void)bridge_destroy(w);
    return (nullptr);
}

static int run_frame(bridge_world_t *w, uint64_t seed, uint32_t f,
    const trig_input_t *in, trig_heard_t *got)
{
    const trig_seen_t *want = in->want[f];

    memset(got->got, 0, sizeof(got->got));
    (void)bridge_run_phase(w, "update");
    (void)bridge_run_phase(w, "present");
    for (int o = 0; o < 2; o++) {
        if (got->got[o].count != want[o].count
            || got->got[o].sum != want[o].sum)
            return (memo_say("seed %llu: frame %u: '%s' read %u triggers "
                "(sum %08x), and the model makes %u (sum %08x)\n",
                (unsigned long long)seed, f, TRIG_OBSERVERS[o],
                got->got[o].count, got->got[o].sum, want[o].count,
                want[o].sum), 1);
    }
    return (0);
}

static int run_frames(host_t *h, const char *module, uint64_t seed,
    const trig_input_t *in)
{
    trig_heard_t got = {};
    bridge_world_t *w = load(h, module, in, 0, &got);
    int bad = 0;

    if (!w)
        return (memo_say("seed %llu: the load was refused\n",
            (unsigned long long)seed), 1);
    for (uint32_t f = 0; f < TRIG_FRAMES && !bad; f++)
        bad = run_frame(w, seed, f, in, &got);
    (void)bridge_destroy(w);
    return (bad);
}

/* A probe must trap in its first frame, and never say 'untrapped'. */
static int run_probe(host_t *h, const char *module, uint64_t seed,
    const trig_input_t *in, int64_t probe)
{
    trig_heard_t got = {};
    bridge_world_t *w = load(h, module, in, probe, &got);

    if (!w)
        return (memo_say("seed %llu: the load of probe %lld was refused\n",
            (unsigned long long)seed, (long long)probe), 1);
    (void)bridge_run_phase(w, "update");
    (void)bridge_run_phase(w, "present");
    (void)bridge_destroy(w);
    if (got.untrapped || !got.trapped)
        return (memo_say("seed %llu: probe %lld did not trap\n",
            (unsigned long long)seed, (long long)probe), 1);
    trig_reach[probe == 1 ? REACH_TRAP_TRIGGER : REACH_TRAP_LIST]++;
    return (0);
}

static int check_seed(host_t *h, const char *module, uint64_t seed)
{
    uint64_t x = seed * 0x9E3779B97F4A7C15ull | 1u;
    trig_input_t in;
    int bad;

    make_input(&x, &in);
    bad = run_frames(h, module, seed, &in);
    bad += run_probe(h, module, seed, &in, 1);
    bad += run_probe(h, module, seed, &in, 2);
    return (bad != 0);
}

static int reached(const uint32_t *reach)
{
    int missed = 0;

    memo_say("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        memo_say(" %s %u", TRIG_REACH_NAMES[r], reach[r]);
    memo_say("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!reach[r]) {
            memo_say("the seeds did not reach %s\n", TRIG_REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

static host_t rule_host;
static const char *rule_seeds;

static int run(int count, char **words)
{
    FILE *f = fopen(rule_seeds, "r");
    bool clean = count == 2 && !strcmp(words[1], "wtrig");
    unsigned long long seed = 0;
    uint32_t seeds = 0;
    int fail = 0;
    int status;

    if (!f || count != 2) {
        memo_say("triggers-rules: give the name of a module\n");
        return (f && fclose(f), 2);
    }
    if (clean && memo_again(&status))
        return (fclose(f), status);
    memset(trig_reach, 0, sizeof(trig_reach));
    while (fscanf(f, "%llu", &seed) == 1) {
        fail += check_seed(&rule_host, words[1], seed);
        seeds++;
    }
    fclose(f);
    fail += reached(trig_reach);
    memo_say("the triggers: %u seeds, %d fail\n", seeds, fail);
    status = fail ? 1 : 0;
    return (clean ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    int status;

    if (argc != 2)
        return (memo_say("usage: triggers-rules <seeds>\n"), 2);
    rule_seeds = argv[1];
    setvbuf(stdout, nullptr, _IONBF, 0);
    host_init(&rule_host, 0, argv);
    status = rows_run(run);
    host_free_modules();
    return (status);
}

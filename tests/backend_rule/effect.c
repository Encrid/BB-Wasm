/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the settings of a backend take effect.
**   shape:  memory_get_shape gives the reservation and the guard of the
**           settings, and a granule of 64 KiB.
**   margin: a call runs when the thread has max_wasm_stack and stack_margin
**           of stack left, or more, and then the host function that the
**           deepest wasm frame calls has stack_margin of room. With less, the
**           call is refused with the text of the source, which states both
**           counts.
** On a thread of 1 MiB, a first backend of a max_wasm_stack of 1 GiB reads
** the stack left from its refusal. Then each round makes a backend whose
** need is that count and a seeded change: 0 and 1 byte more in each seed
** first, then seeded counts above and below. Each kind of the reach must be
** reached across the seeds.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "os.h"
#include "rule.h"

constexpr int EFFECT_ROUNDS = 4;
constexpr size_t EFFECT_THREAD = 1 << 20;
constexpr size_t EFFECT_ROOM = 16 << 10;

enum effect_reach : uint8_t {
    R_SHAPE = 0,
    R_AT_THRESHOLD,
    R_BELOW,
    R_ABOVE,
    R_COUNT
};

static const char *const EFFECT_REACH[R_COUNT] = {
    "shape", "at-the-threshold", "below-the-threshold", "above-the-threshold"
};

typedef struct {
    rule_t *r;
    void *bytes;
    size_t len;
    int64_t change[EFFECT_ROUNDS];
    unsigned long long left;
    int fail;
    bool done;
} effect_run_t;

typedef struct {
    backend_t *be;
    backend_module_t *mod;
    backend_instance_t *inst;
    backend_func_t *f;
    backend_err_t err;
} effect_side_t;

static const enum backend_type EFFECT_RESULT[1] = { BACKEND_I32 };

static int use_stack([[maybe_unused]] void *ud,
    [[maybe_unused]] const uint64_t *args, uint64_t *results)
{
    volatile uint8_t room[EFFECT_ROOM];

    room[0] = 1;
    room[EFFECT_ROOM - 1] = 2;
    results[0] = room[0] + room[EFFECT_ROOM - 1];
    return (0);
}

static int check_shape(rule_t *r)
{
    backend_setting_t settings[RULE_SETTING_COUNT + 1];
    backend_err_t err = {};
    uint64_t got[3];
    int64_t want[2];
    backend_t *be;
    uint32_t count = rule_settings(r, settings);

    want[0] = RULE_PAGE * (1 + (int64_t)rule_below(r, 65'536));
    want[1] = RULE_PAGE * (1 + (int64_t)rule_below(r, 2'048));
    settings[0].v.i = want[0];
    settings[1].v.i = want[1];
    be = r->api.backend_create(settings, count, &err);
    if (!be)
        return (rule_say("seed %llu: shape: %s\n", r->seed, err.text), 1);
    r->api.memory_get_shape(be, &got[0], &got[1], &got[2]);
    r->api.backend_destroy(be);
    r->reach[R_SHAPE]++;
    if (got[0] != (uint64_t)want[0] || got[1] != (uint64_t)want[1]
        || got[2] != RULE_PAGE)
        return (rule_say("seed %llu: the shape is %llu, %llu, %llu, and the "
            "settings are %lld, %lld\n", r->seed, (unsigned long long)got[0],
            (unsigned long long)got[1], (unsigned long long)got[2],
            (long long)want[0], (long long)want[1]), 1);
    return (0);
}

static int open_side(const effect_run_t *e, effect_side_t *s, int64_t stack)
{
    backend_setting_t settings[RULE_SETTING_COUNT + 1];
    backend_sig_t sig = { .results = EFFECT_RESULT, .result_count = 1 };
    backend_entry_t entry = { "bridge", "use_stack", use_stack, nullptr, &sig };
    const backend_api_t *api = &e->r->api;
    uint32_t count = rule_settings(e->r, settings);

    settings[2].v.i = stack;
    s->be = api->backend_create(settings, count, &s->err);
    if (s->be)
        s->mod = rule_compile(e->r, s->be, e->bytes, e->len, &s->err);
    if (s->mod)
        s->inst = api->instance_create(s->mod, nullptr, 0, &s->err);
    if (s->inst && !api->define_func(s->inst, &entry, &s->err))
        s->f = api->instance_get_func(s->inst, "init", &s->err);
    return (!s->f);
}

static void close_side(const effect_run_t *e, effect_side_t *s)
{
    if (s->inst)
        e->r->api.instance_destroy(s->inst);
    if (s->mod)
        e->r->api.module_destroy(s->mod);
    if (s->be)
        e->r->api.backend_destroy(s->be);
    *s = (effect_side_t){};
}

/* The judge of 1 round, by the need of its backend and the answer. */
static void judge(effect_run_t *e, int64_t change, int refused,
    const char *text)
{
    char want[256];
    unsigned long long need = e->left + (unsigned long long)change;

    snprintf(want, sizeof(want), "did not run: the thread has %llu bytes of "
        "stack left, and max_wasm_stack and stack_margin need %llu", e->left,
        need);
    e->r->reach[change > 0 ? R_BELOW : change < 0 ? R_ABOVE
        : R_AT_THRESHOLD]++;
    if (change > 0 && (!refused || strcmp(text, want)))
        e->fail = 1;
    if (change <= 0 && (!refused || strncmp(text, "trapped: ", 9)))
        e->fail = 1;
    if (e->fail)
        rule_say("seed %llu: a need of %llu with %llu bytes left: %s\n",
            e->r->seed, need, e->left, text);
}

/*
** Each call of a backend comes from this frame, so the stack left at each
** call is the same.
*/
static void run_margin(void *arg)
{
    effect_run_t *e = arg;
    effect_side_t s = {};
    int32_t status;
    int refused;

    if (open_side(e, &s, 1ll << 30) || !e->r->api.call(s.f, &status, &s.err)) {
        close_side(e, &s);
        return;
    }
    sscanf(s.err.text, "did not run: the thread has %llu", &e->left);
    close_side(e, &s);
    for (int k = 0; k < EFFECT_ROUNDS && !e->fail; k++) {
        if (open_side(e, &s, (int64_t)e->left - RULE_MARGIN + e->change[k])) {
            close_side(e, &s);
            return;
        }
        s.err.text[0] = 0;
        refused = e->r->api.call(s.f, &status, &s.err);
        judge(e, e->change[k], refused, s.err.text);
        close_side(e, &s);
    }
    e->done = true;
}

static int effect_seed(rule_t *r)
{
    effect_run_t e = { .r = r };
    os_thread_t *thread;

    if (check_shape(r))
        return (1);
    e.bytes = rule_read_file(MODULE_DIR "/margin.wasm", &e.len);
    for (int k = 2; k < EFFECT_ROUNDS; k++)
        e.change[k] = rule_below(r, 2) ? 1 + rule_below(r, 4'096)
            : -16 * (int64_t)(1 + rule_below(r, 1'024));
    e.change[1] = 1;
    thread = e.bytes ? os_thread_start(run_margin, &e, EFFECT_THREAD)
        : nullptr;
    if (thread)
        os_thread_join(thread);
    free(e.bytes);
    if (!e.done && !e.fail)
        return (rule_say("seed %llu: the margin did not run\n", r->seed), 1);
    return (e.fail);
}

const rule_kind_t RULE_EFFECT = {
    "effect", "the settings take effect", EFFECT_REACH, R_COUNT, nullptr,
    effect_seed, nullptr
};

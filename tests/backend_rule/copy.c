/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: instance_copy puts into a new worker the own memory and each exported
** mutable global of an instance that has run, and the worker then reads
** them. A worker of too little memory for the grown memory fails the copy
** with the text of the source, and a worker of a limit below the first size
** of the memory cannot start, with the text of wasmtime. A global that the
** module does not export is not copied, and a copy from an instance that has
** not run does nothing: its worker keeps the first size of its memory, so the
** rule reads it there.
** Each round makes a module of a seeded first size, growth, offset, value and
** global, and a worker of a seeded limit. Each seed makes 1 round of each
** kind first, then rounds of a kind that it chooses. Each kind must be
** reached across the seeds.
*/
#include <stdio.h>
#include <string.h>

#include "os.h"
#include "rule.h"

constexpr int COPY_RANDOM = 3;

enum copy_kind : uint8_t {
    K_ROOMY = 0,
    K_HIDDEN,
    K_TIGHT,
    K_TINY,
    K_UNRUN,
    K_COUNT
};

static const char *const COPY_REACH[K_COUNT] = {
    "roomy", "hidden-global", "too-little-memory", "cannot-start", "not-run"
};

static const char COPY_FAILED[] = "cannot copy the own memory and the globals "
    "of the module into a new instance";

typedef struct {
    enum copy_kind kind;
    uint32_t first;
    uint32_t grow;
    uint32_t at;
    uint32_t value;
    uint32_t start;
    uint32_t global;
    bool exported;
    uint64_t limit;
} copy_case_t;

static void add_const(rule_buf_t *body, uint32_t v)
{
    rule_byte(body, 0x41);
    rule_s64(body, (int32_t)v);
}

static void add_codes(rule_buf_t *m, const copy_case_t *c)
{
    rule_buf_t codes = {};
    rule_buf_t locals = {};
    rule_buf_t body = {};

    rule_u32(&locals, 0);
    rule_u32(&codes, 3);
    add_const(&body, c->grow);
    rule_byte(&body, 0x40);
    rule_byte(&body, 0);
    rule_byte(&body, 0x1A);
    add_const(&body, c->at);
    add_const(&body, c->value);
    rule_byte(&body, 0x36);
    rule_byte(&body, 2);
    rule_byte(&body, 0);
    add_const(&body, c->global);
    rule_byte(&body, 0x24);
    rule_byte(&body, 0);
    add_const(&body, 0);
    rule_code(&codes, &locals, &body);
    body = (rule_buf_t){};
    add_const(&body, c->at);
    rule_byte(&body, 0x28);
    rule_byte(&body, 2);
    rule_byte(&body, 0);
    rule_code(&codes, &locals, &body);
    body = (rule_buf_t){};
    rule_byte(&body, 0x23);
    rule_byte(&body, 0);
    rule_code(&codes, &locals, &body);
    rule_section(m, 10, &codes);
}

static void add_export(rule_buf_t *part, const char *name, uint8_t kind)
{
    rule_name(part, name);
    rule_byte(part, kind);
    rule_u32(part, 0);
}

/* A module with its own memory and 1 mutable global, and init, read_mem and
** read_global. */
static void make_module(rule_buf_t *m, const copy_case_t *c)
{
    static const char *const names[3] = { "init", "read_mem", "read_global" };
    rule_buf_t part = {};

    rule_head(m);
    rule_u32(&part, 1);
    rule_byte(&part, 0x60);
    rule_u32(&part, 0);
    rule_u32(&part, 1);
    rule_byte(&part, 0x7F);
    rule_section(m, 1, &part);
    part = (rule_buf_t){};
    rule_u32(&part, 3);
    for (int k = 0; k < 3; k++)
        rule_u32(&part, 0);
    rule_section(m, 3, &part);
    part = (rule_buf_t){};
    rule_u32(&part, 1);
    rule_byte(&part, 0);
    rule_u32(&part, c->first);
    rule_section(m, 5, &part);
    part = (rule_buf_t){};
    rule_u32(&part, 1);
    rule_byte(&part, 0x7F);
    rule_byte(&part, 1);
    add_const(&part, c->start);
    rule_byte(&part, 0x0B);
    rule_section(m, 6, &part);
    part = (rule_buf_t){};
    rule_u32(&part, c->exported ? 5 : 4);
    add_export(&part, "memory", 2);
    if (c->exported)
        add_export(&part, "mark", 3);
    for (uint32_t k = 0; k < 3; k++) {
        rule_name(&part, names[k]);
        rule_byte(&part, 0);
        rule_u32(&part, k);
    }
    rule_section(m, 7, &part);
    add_codes(m, c);
}

static void make_case(rule_t *r, int round, copy_case_t *c)
{
    uint32_t size;

    c->kind = round < K_COUNT ? (enum copy_kind)round
        : (enum copy_kind)rule_below(r, K_COUNT);
    c->first = 1 + rule_below(r, 2);
    c->grow = (c->kind == K_TIGHT ? 1 : 0) + rule_below(r, 3);
    size = (c->first + (c->kind == K_UNRUN ? 0 : c->grow)) * RULE_PAGE;
    c->at = 4 * rule_below(r, size / 4);
    c->value = (uint32_t)rule_next(r) | 1;
    c->start = rule_below(r, 1'000);
    c->global = c->start + 1 + rule_below(r, 1'000);
    c->exported = c->kind != K_HIDDEN;
    c->limit = 0;
    if (c->kind == K_TIGHT)
        c->limit = c->first * (uint64_t)RULE_PAGE + rule_below(r,
            c->grow * RULE_PAGE);
    if (c->kind == K_TINY)
        c->limit = 1 + rule_below(r, c->first * RULE_PAGE - 1);
    r->reach[c->kind]++;
}

static int read_worker(rule_t *r, backend_instance_t *to, int32_t got[2])
{
    backend_err_t err = {};

    if (rule_call(r, to, "read_mem", &got[0], &err) || rule_call(r, to,
        "read_global", &got[1], &err))
        return (rule_say("seed %llu: the worker does not run: %s\n", r->seed,
            err.text), 1);
    return (0);
}

/* The judge of a copy: the text of a failed one, or what the worker reads. It
** prints the first right text of a tight copy, for the check of the messages. */
static int judge(rule_t *r, const copy_case_t *c, backend_instance_t *to,
    int failed, const char *text)
{
    char want[256] = "";
    int32_t got[2];
    bool ran = c->kind != K_UNRUN;
    static bool said;

    if (c->kind == K_TIGHT)
        snprintf(want, sizeof(want), "%s", COPY_FAILED);
    if (c->kind == K_TINY)
        snprintf(want, sizeof(want), "made no instance: memory minimum size "
            "of %u pages exceeds memory limits", c->first);
    if (want[0] && (!failed || strcmp(text, want)))
        return (rule_say("seed %llu: copy of kind %s gives '%s', and the rule "
            "wants '%s'\n", r->seed, COPY_REACH[c->kind], failed ? text
            : "a copy", want), 1);
    if (c->kind == K_TIGHT && !said)
        rule_say("a failed copy: %s\n", text);
    said |= c->kind == K_TIGHT;
    if (want[0])
        return (0);
    if (failed || read_worker(r, to, got))
        return (rule_say("seed %llu: copy of kind %s failed: %s\n", r->seed,
            COPY_REACH[c->kind], text), 1);
    if ((uint32_t)got[0] != (ran ? c->value : 0)
        || (uint32_t)got[1] != (ran && c->exported ? c->global : c->start))
        return (rule_say("seed %llu: after a copy of kind %s the worker reads "
            "%08x and %u\n", r->seed, COPY_REACH[c->kind], (uint32_t)got[0],
            (uint32_t)got[1]), 1);
    return (0);
}

static int run_case(rule_t *r, backend_copy_fn_t copy, const copy_case_t *c)
{
    backend_err_t err = {};
    rule_buf_t m = {};
    backend_module_t *mod;
    backend_instance_t *from = nullptr;
    backend_instance_t *to = nullptr;
    int32_t status = -1;
    int failed = 1;

    make_module(&m, c);
    mod = m.full ? nullptr : rule_compile(r, r->data, m.b, m.n, &err);
    if (mod) {
        from = r->api.instance_create(mod, nullptr, 0, &err);
        to = r->api.instance_create(mod, nullptr, 0, &err);
    }
    if (to && c->limit)
        r->api.instance_set_memory_limit(to, c->limit);
    if (!from || !to || (c->kind != K_UNRUN && rule_call(r, from, "init",
        &status, &err)))
        rule_say("seed %llu: the module of the copy: %s\n", r->seed,
            err.text);
    else {
        err.text[0] = 0;
        failed = copy(to, from, &err);
        failed = judge(r, c, to, failed, err.text);
    }
    if (to)
        r->api.instance_destroy(to);
    if (from)
        r->api.instance_destroy(from);
    if (mod)
        r->api.module_destroy(mod);
    return (failed);
}

static int copy_seed(rule_t *r)
{
    backend_copy_fn_t copy = (backend_copy_fn_t)os_lib_get_symbol(r->lib,
        "instance_copy");
    copy_case_t c;
    int fail = 0;

    if (!copy)
        return (rule_say("the backend gives no instance_copy\n"), 1);
    for (int round = 0; round < K_COUNT + COPY_RANDOM && !fail; round++) {
        make_case(r, round, &c);
        fail = run_case(r, copy, &c);
    }
    return (fail);
}

static int copy_start(rule_t *r)
{
    backend_err_t err = {};

    r->data = rule_backend(r, &err);
    if (!r->data)
        rule_say("copy: %s\n", err.text);
    return (!r->data);
}

static void copy_stop(rule_t *r)
{
    if (r->data)
        r->api.backend_destroy(r->data);
}

const rule_kind_t RULE_COPY = {
    "copy", "the copies of an instance", COPY_REACH, K_COUNT, copy_start,
    copy_seed, copy_stop
};

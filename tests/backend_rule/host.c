/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: a host function that define_func gives under a namespace and a field
** answers the import of that name, of the signature of the entry: it gets
** each argument whole, an i32 as 32 bits and an i64 as 64 bits, and the
** module gets each of its results. A module whose import is not defined makes
** no instance, with the text of wasmtime: unknown import. No other function
** that define_func gives is called.
** Each round makes a module that imports 1 function of a seeded namespace,
** field and signature: 0 to 16 parameters and 0 to 4 results, each an i32 or
** an i64. Its init calls the import with seeded arguments, and folds the
** results into its answer. 0 to 2 other functions come first, of another
** field or namespace. Each seed makes 1 round of each kind first: the i32 and
** i64 of 2 parameters, an import left unset, 16 parameters and 4 results, and
** no parameter. Each kind of the reach must be reached across the seeds.
*/
#include <stdio.h>
#include <string.h>

#include "rule.h"

constexpr int HOST_ROUNDS = 8;
constexpr uint32_t HOST_PARAMS = 16;
constexpr uint32_t HOST_RESULTS = 4;

enum host_reach : uint8_t {
    R_I32_PARAM = 0,
    R_I64_PARAM,
    R_I32_RESULT,
    R_I64_RESULT,
    R_NO_PARAM,
    R_MOST_PARAMS,
    R_MOST_RESULTS,
    R_UNSET,
    R_DECOY,
    R_COUNT
};

static const char *const HOST_REACH[R_COUNT] = {
    "i32-param", "i64-param", "i32-result", "i64-result", "no-param",
    "16-params", "4-results", "unset", "decoy"
};

static const char *const HOST_NAMESPACES[3] = { "bridge", "env", "host" };
static const char *const HOST_FIELDS[4] = { "find", "queued", "ping", "f" };

typedef struct {
    uint32_t params;
    uint32_t results;
    enum backend_type pk[HOST_PARAMS];
    enum backend_type rk[HOST_RESULTS];
    uint64_t args[HOST_PARAMS];
    uint64_t res[HOST_RESULTS];
    char ns[16];
    char field[16];
    bool set;
    uint32_t decoys;
} host_case_t;

typedef struct {
    const host_case_t *c;
    uint32_t calls;
    uint64_t got[HOST_PARAMS];
    bool decoy_called;
} host_seen_t;

static int answer(void *ud, const uint64_t *args, uint64_t *results)
{
    host_seen_t *s = ud;

    s->calls++;
    memcpy(s->got, args, s->c->params * sizeof(uint64_t));
    for (uint32_t k = 0; k < s->c->results; k++)
        results[k] = s->c->res[k];
    return (0);
}

static int decoy(void *ud, [[maybe_unused]] const uint64_t *args,
    [[maybe_unused]] uint64_t *results)
{
    host_seen_t *s = ud;

    s->decoy_called = true;
    return (0);
}

static uint8_t wasm_type(enum backend_type t)
{
    return (t == BACKEND_I32 ? 0x7F : 0x7E);
}

static void add_types(rule_buf_t *m, const host_case_t *c)
{
    rule_buf_t t = {};

    rule_u32(&t, 2);
    rule_byte(&t, 0x60);
    rule_u32(&t, 0);
    rule_u32(&t, 1);
    rule_byte(&t, 0x7F);
    rule_byte(&t, 0x60);
    rule_u32(&t, c->params);
    for (uint32_t k = 0; k < c->params; k++)
        rule_byte(&t, wasm_type(c->pk[k]));
    rule_u32(&t, c->results);
    for (uint32_t k = 0; k < c->results; k++)
        rule_byte(&t, wasm_type(c->rk[k]));
    rule_section(m, 1, &t);
}

/* The body of init: call the import, keep each result, and fold them. */
static void add_code(rule_buf_t *m, const host_case_t *c)
{
    rule_buf_t locals = {};
    rule_buf_t body = {};
    rule_buf_t codes = {};

    rule_u32(&locals, c->results);
    for (uint32_t k = 0; k < c->results; k++) {
        rule_u32(&locals, 1);
        rule_byte(&locals, wasm_type(c->rk[k]));
    }
    for (uint32_t k = 0; k < c->params; k++) {
        rule_byte(&body, c->pk[k] == BACKEND_I32 ? 0x41 : 0x42);
        rule_s64(&body, c->pk[k] == BACKEND_I32
            ? (int64_t)(int32_t)(uint32_t)c->args[k] : (int64_t)c->args[k]);
    }
    rule_byte(&body, 0x10);
    rule_u32(&body, 0);
    for (uint32_t k = c->results; k > 0; k--) {
        rule_byte(&body, 0x21);
        rule_u32(&body, k - 1);
    }
    rule_byte(&body, 0x41);
    rule_s64(&body, 0);
    for (uint32_t k = 0; k < c->results; k++) {
        rule_byte(&body, 0x41);
        rule_s64(&body, 31);
        rule_byte(&body, 0x6C);
        rule_byte(&body, 0x20);
        rule_u32(&body, k);
        if (c->rk[k] == BACKEND_I64) {
            rule_byte(&body, 0xA7);
            rule_byte(&body, 0x20);
            rule_u32(&body, k);
            rule_byte(&body, 0x42);
            rule_s64(&body, 32);
            rule_byte(&body, 0x88);
            rule_byte(&body, 0xA7);
            rule_byte(&body, 0x41);
            rule_s64(&body, 7);
            rule_byte(&body, 0x6C);
            rule_byte(&body, 0x6A);
        }
        rule_byte(&body, 0x6A);
    }
    rule_u32(&codes, 1);
    rule_code(&codes, &locals, &body);
    rule_section(m, 10, &codes);
}

static void make_module(rule_buf_t *m, const host_case_t *c)
{
    rule_buf_t part = {};

    rule_head(m);
    add_types(m, c);
    rule_u32(&part, 1);
    rule_name(&part, c->ns);
    rule_name(&part, c->field);
    rule_byte(&part, 0);
    rule_u32(&part, 1);
    rule_section(m, 2, &part);
    part = (rule_buf_t){};
    rule_u32(&part, 1);
    rule_u32(&part, 0);
    rule_section(m, 3, &part);
    part = (rule_buf_t){};
    rule_u32(&part, 1);
    rule_name(&part, "init");
    rule_byte(&part, 0);
    rule_u32(&part, 1);
    rule_section(m, 7, &part);
    add_code(m, c);
}

/* The answer of init: the fold of the results, as the module makes it. */
static int32_t folded(const host_case_t *c)
{
    uint32_t acc = 0;
    uint32_t low;
    uint32_t high;

    for (uint32_t k = 0; k < c->results; k++) {
        low = (uint32_t)c->res[k];
        high = (uint32_t)(c->res[k] >> 32);
        acc = acc * 31 + (c->rk[k] == BACKEND_I64 ? low + high * 7 : low);
    }
    return ((int32_t)acc);
}

static uint64_t value(rule_t *r)
{
    return (rule_next(r) | 1ull << 63 | 1u << 31 | 1);
}

/* The forced kinds: 0 the i32 and i64 of 2 parameters, 1 unset, 2 the most
** parameters and results, 3 no parameter. Other rounds are free. */
static void make_case(rule_t *r, int round, host_case_t *c)
{
    uint32_t name;

    *c = (host_case_t){ .set = true };
    c->params = round == 0 ? 2 : round == 2 ? HOST_PARAMS : round == 3 ? 0
        : rule_below(r, HOST_PARAMS + 1);
    c->results = round == 2 ? HOST_RESULTS : round < 4 ? 1
        : rule_below(r, HOST_RESULTS + 1);
    for (uint32_t k = 0; k < c->params; k++)
        c->pk[k] = rule_below(r, 2) ? BACKEND_I32 : BACKEND_I64;
    for (uint32_t k = 0; k < c->results; k++)
        c->rk[k] = rule_below(r, 2) ? BACKEND_I32 : BACKEND_I64;
    if (round == 0 || round == 2) {
        c->pk[0] = BACKEND_I32;
        c->pk[1] = BACKEND_I64;
    }
    if (round == 2) {
        c->rk[0] = BACKEND_I32;
        c->rk[1] = BACKEND_I64;
    }
    for (uint32_t k = 0; k < c->params; k++)
        c->args[k] = value(r);
    for (uint32_t k = 0; k < c->results; k++)
        c->res[k] = value(r);
    name = rule_below(r, 4);
    snprintf(c->ns, sizeof(c->ns), "%s", HOST_NAMESPACES[rule_below(r, 3)]);
    snprintf(c->field, sizeof(c->field), "%s%u", HOST_FIELDS[name],
        rule_below(r, 3));
    c->set = round != 1 && (round < 4 || rule_below(r, 5));
    c->decoys = round == 2 ? 2 : rule_below(r, 3);
}

static void count_kinds(rule_t *r, const host_case_t *c)
{
    for (uint32_t k = 0; k < c->params; k++)
        r->reach[c->pk[k] == BACKEND_I32 ? R_I32_PARAM : R_I64_PARAM]++;
    for (uint32_t k = 0; k < c->results; k++)
        r->reach[c->rk[k] == BACKEND_I32 ? R_I32_RESULT : R_I64_RESULT]++;
    r->reach[R_NO_PARAM] += !c->params;
    r->reach[R_MOST_PARAMS] += c->params == HOST_PARAMS;
    r->reach[R_MOST_RESULTS] += c->results == HOST_RESULTS;
    r->reach[R_UNSET] += !c->set;
    r->reach[R_DECOY] += c->decoys > 0;
}

/* Defines the other functions, then the import itself if it is set. */
static int define_all(rule_t *r, backend_instance_t *i, const host_case_t *c,
    host_seen_t *seen, backend_err_t *err)
{
    backend_sig_t sig = { .params = c->pk, .param_count = c->params,
        .results = c->rk, .result_count = c->results };
    char other[24];
    backend_entry_t entry = { c->ns, other, decoy, seen, &sig };

    for (uint32_t k = 0; k < c->decoys; k++) {
        snprintf(other, sizeof(other), "%s%s", k ? "" : "x", c->field);
        entry.ns = k ? (strcmp(c->ns, "env") ? "env" : "host") : c->ns;
        if (r->api.define_func(i, &entry, err))
            return (1);
    }
    entry = (backend_entry_t){ c->ns, c->field, answer, seen, &sig };
    return (c->set && r->api.define_func(i, &entry, err));
}

static int judge_call(rule_t *r, const host_case_t *c, const host_seen_t *s,
    int failed, int32_t status, const char *text)
{
    char want[256];
    uint64_t expected;

    snprintf(want, sizeof(want), "made no instance: unknown import: `%s::%s` "
        "has not been defined", c->ns, c->field);
    if (!c->set && (!failed || strcmp(text, want)))
        return (rule_say("seed %llu: an import left unset gives '%s', and the "
            "rule wants '%s'\n", r->seed, failed ? text : "a call", want), 1);
    if (!c->set)
        return (0);
    if (failed || s->calls != 1 || s->decoy_called)
        return (rule_say("seed %llu: %s::%s: %s, %u calls%s\n", r->seed, c->ns,
            c->field, failed ? text : "ran", s->calls, s->decoy_called
            ? ", and another function was called" : ""), 1);
    for (uint32_t k = 0; k < c->params; k++) {
        expected = c->pk[k] == BACKEND_I32 ? (uint32_t)c->args[k] : c->args[k];
        if (s->got[k] != expected)
            return (rule_say("seed %llu: argument %u of %u is %llx, and the "
                "module gave %llx\n", r->seed, k, c->params,
                (unsigned long long)s->got[k], (unsigned long long)expected),
                1);
    }
    if (status != folded(c))
        return (rule_say("seed %llu: init answered %d, and the results fold "
            "to %d\n", r->seed, status, folded(c)), 1);
    return (0);
}

static int run_case(rule_t *r, const host_case_t *c)
{
    backend_t *be = r->data;
    rule_buf_t m = {};
    backend_err_t err = {};
    host_seen_t seen = { .c = c };
    backend_module_t *mod;
    backend_instance_t *i = nullptr;
    int32_t status = -1;
    int failed;

    make_module(&m, c);
    mod = m.full ? nullptr : rule_compile(r, be, m.b, m.n, &err);
    if (mod)
        i = r->api.instance_create(mod, nullptr, 0, &err);
    if (!i || define_all(r, i, c, &seen, &err)) {
        rule_say("seed %llu: the module of %s::%s: %s\n", r->seed, c->ns,
            c->field, err.text);
        failed = 1;
    } else {
        failed = rule_call(r, i, "init", &status, &err);
        failed = judge_call(r, c, &seen, failed, status, err.text);
    }
    if (i)
        r->api.instance_destroy(i);
    if (mod)
        r->api.module_destroy(mod);
    return (failed);
}

static int host_seed(rule_t *r)
{
    host_case_t c;
    int fail = 0;

    for (int round = 0; round < HOST_ROUNDS && !fail; round++) {
        make_case(r, round, &c);
        count_kinds(r, &c);
        fail = run_case(r, &c);
    }
    return (fail);
}

static int host_start(rule_t *r)
{
    backend_err_t err = {};

    r->data = rule_backend(r, &err);
    if (!r->data)
        rule_say("host: %s\n", err.text);
    return (!r->data);
}

static void host_stop(rule_t *r)
{
    if (r->data)
        r->api.backend_destroy(r->data);
}

const rule_kind_t RULE_HOST = {
    "host", "the host functions", HOST_REACH, R_COUNT, host_start, host_seed,
    host_stop
};

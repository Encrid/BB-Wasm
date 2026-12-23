/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: an adopted block is the memory that each instance of it imports, in
** each store: a write of one instance is in the block for the host and for
** the other instance, and a write of the host is there for each instance. A
** load past the end of the block traps with the text 'trapped: out of bounds
** memory access', and the next call of the instance runs.
** Each round adopts a block of a seeded count of pages, and makes 2 instances
** of a module that imports it under a seeded name, with a write, 2 reads and
** a load past the end at seeded offsets. Each seed makes 1 round of each page
** count from 1 to 3, and a load just at the end in its first round. Each kind
** of the reach must be reached across the seeds.
*/
#include <stdio.h>
#include <string.h>

#include "rule.h"

constexpr uint32_t STORES_PAGES = 3;

enum stores_reach : uint8_t {
    R_PAGES_1 = 0,
    R_PAGES_2,
    R_PAGES_3,
    R_AT_END,
    R_PAST_END,
    R_COUNT
};

static const char *const STORES_REACH[R_COUNT] = {
    "pages-1", "pages-2", "pages-3", "load-at-the-end", "load-past-the-end"
};

static const char STORES_TRAP[] = "trapped: out of bounds memory access";
static const char *const STORES_NAMESPACES[2] = { "bridge", "env" };
static const char *const STORES_FIELDS[3] = { "block", "spare", "m" };

typedef struct {
    uint32_t pages;
    const char *ns;
    const char *field;
    uint32_t at;
    uint32_t value;
    uint32_t peek;
    uint32_t stray;
} stores_case_t;

/* The block of a round: its pages only are committed, so a load past them
** faults, as the guard of a memory of wasmtime does. */
typedef struct {
    backend_t *be;
    uint8_t *block;
} stores_data_t;

static void add_const(rule_buf_t *body, uint32_t v)
{
    rule_byte(body, 0x41);
    rule_s64(body, (int32_t)v);
}

static void add_func(rule_buf_t *codes, const rule_buf_t *body)
{
    rule_buf_t locals = {};

    rule_u32(&locals, 0);
    rule_code(codes, &locals, body);
}

static void add_codes(rule_buf_t *m, const stores_case_t *c)
{
    rule_buf_t codes = {};
    rule_buf_t body = {};

    rule_u32(&codes, 4);
    add_const(&body, c->at);
    add_const(&body, c->value);
    rule_byte(&body, 0x36);
    rule_byte(&body, 2);
    rule_byte(&body, 0);
    add_const(&body, 0);
    add_func(&codes, &body);
    body = (rule_buf_t){};
    add_const(&body, c->at);
    rule_byte(&body, 0x28);
    rule_byte(&body, 2);
    rule_byte(&body, 0);
    add_func(&codes, &body);
    body = (rule_buf_t){};
    add_const(&body, c->peek);
    rule_byte(&body, 0x28);
    rule_byte(&body, 2);
    rule_byte(&body, 0);
    add_func(&codes, &body);
    body = (rule_buf_t){};
    add_const(&body, c->stray);
    rule_byte(&body, 0x2D);
    rule_byte(&body, 0);
    rule_byte(&body, 0);
    add_func(&codes, &body);
    rule_section(m, 10, &codes);
}

/* A module that imports the block, with write, read, peek and stray. */
static void make_module(rule_buf_t *m, const stores_case_t *c)
{
    static const char *const names[4] = { "write", "read", "peek", "stray" };
    rule_buf_t part = {};

    rule_head(m);
    rule_u32(&part, 1);
    rule_byte(&part, 0x60);
    rule_u32(&part, 0);
    rule_u32(&part, 1);
    rule_byte(&part, 0x7F);
    rule_section(m, 1, &part);
    part = (rule_buf_t){};
    rule_u32(&part, 1);
    rule_name(&part, c->ns);
    rule_name(&part, c->field);
    rule_byte(&part, 2);
    rule_byte(&part, 1);
    rule_u32(&part, c->pages);
    rule_u32(&part, c->pages);
    rule_section(m, 2, &part);
    part = (rule_buf_t){};
    rule_u32(&part, 4);
    for (int k = 0; k < 4; k++)
        rule_u32(&part, 0);
    rule_section(m, 3, &part);
    part = (rule_buf_t){};
    rule_u32(&part, 4);
    for (uint32_t k = 0; k < 4; k++) {
        rule_name(&part, names[k]);
        rule_byte(&part, 0);
        rule_u32(&part, k);
    }
    rule_section(m, 7, &part);
    add_codes(m, c);
}

static void make_case(rule_t *r, int round, stores_case_t *c)
{
    uint32_t len;

    c->pages = round < (int)STORES_PAGES ? (uint32_t)round + 1
        : 1 + rule_below(r, STORES_PAGES);
    len = c->pages * RULE_PAGE;
    c->ns = STORES_NAMESPACES[rule_below(r, 2)];
    c->field = STORES_FIELDS[rule_below(r, 3)];
    c->at = 4 * rule_below(r, len / 4);
    c->value = (uint32_t)rule_next(r) | 1;
    do
        c->peek = 4 * rule_below(r, len / 4);
    while (c->peek == c->at);
    c->stray = len + (round == 0 ? 0 : rule_below(r, 4 * RULE_PAGE));
    r->reach[R_PAGES_1 + c->pages - 1]++;
    r->reach[c->stray == len ? R_AT_END : R_PAST_END]++;
}

static int expect_call(rule_t *r, backend_instance_t *i, const char *name,
    uint32_t want, const char *what)
{
    backend_err_t err = {};
    int32_t status;

    if (rule_call(r, i, name, &status, &err) || (uint32_t)status != want)
        return (rule_say("seed %llu: %s: %s, and the rule wants %08x\n",
            r->seed, what, err.text[0] ? err.text : "a wrong value", want), 1);
    return (0);
}

static int check_stores(rule_t *r, const stores_case_t *c,
    backend_instance_t *one, backend_instance_t *two)
{
    stores_data_t *d = r->data;
    backend_err_t err = {};
    uint32_t seen;
    uint32_t host = (uint32_t)rule_next(r) | 2;
    int32_t status;

    if (expect_call(r, one, "write", 0, "the write"))
        return (1);
    memcpy(&seen, d->block + c->at, sizeof(seen));
    if (seen != c->value)
        return (rule_say("seed %llu: the host reads %08x at %u, and the "
            "instance wrote %08x\n", r->seed, seen, c->at, c->value), 1);
    if (expect_call(r, two, "read", c->value, "the other instance"))
        return (1);
    memcpy(d->block + c->peek, &host, sizeof(host));
    if (expect_call(r, one, "peek", host, "a write of the host"))
        return (1);
    if (!rule_call(r, one, "stray", &status, &err) || strcmp(err.text,
        STORES_TRAP))
        return (rule_say("seed %llu: a load at %u of a block of %u pages: %s\n",
            r->seed, c->stray, c->pages, err.text[0] ? err.text : "it ran"),
            1);
    return (expect_call(r, one, "read", c->value, "a call after a trap"));
}

static int run_case(rule_t *r, const stores_case_t *c)
{
    stores_data_t *d = r->data;
    backend_err_t err = {};
    rule_buf_t m = {};
    backend_memory_t *mem;
    backend_module_t *mod = nullptr;
    backend_instance_t *inst[2] = {};
    int failed = 1;

    d->block = rule_block_make(c->pages * (size_t)RULE_PAGE);
    mem = d->block ? r->api.memory_adopt(d->be, d->block,
        c->pages * (uint64_t)RULE_PAGE, &err) : nullptr;
    make_module(&m, c);
    if (mem && !m.full)
        mod = rule_compile(r, d->be, m.b, m.n, &err);
    for (int k = 0; mod && k < 2; k++) {
        backend_memory_import_t given[1] = {{ c->ns, c->field, mem }};

        inst[k] = r->api.instance_create(mod, given, 1, &err);
    }
    if (inst[0] && inst[1])
        failed = check_stores(r, c, inst[0], inst[1]);
    else
        rule_say("seed %llu: no instance: %s\n", r->seed, err.text);
    for (int k = 0; k < 2; k++) {
        if (inst[k])
            r->api.instance_destroy(inst[k]);
    }
    if (mod)
        r->api.module_destroy(mod);
    if (mem)
        r->api.memory_release(mem);
    rule_block_free(d->block);
    d->block = nullptr;
    return (failed);
}

static int stores_seed(rule_t *r)
{
    stores_case_t c;
    int fail = 0;

    for (int round = 0; round < 4 && !fail; round++) {
        make_case(r, round, &c);
        fail = run_case(r, &c);
    }
    return (fail);
}

static int stores_start(rule_t *r)
{
    static stores_data_t d;
    backend_err_t err = {};

    d = (stores_data_t){};
    r->data = &d;
    d.be = rule_backend(r, &err);
    if (!d.be)
        rule_say("stores: %s\n", err.text);
    return (!d.be);
}

static void stores_stop(rule_t *r)
{
    stores_data_t *d = r->data;

    if (d->be)
        r->api.backend_destroy(d->be);
}

const rule_kind_t RULE_STORES = {
    "stores", "the adopted blocks", STORES_REACH, R_COUNT, stores_start,
    stores_seed, stores_stop
};

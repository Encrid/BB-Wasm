/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: instance_create makes an instance of each list of memories that the
** model takes, and refuses each other list with the text of the model, in
** the order of BB-Native: first the header of the private memory, then each
** memory in the order of the list. The model:
**   - the first memory of the field private, of any namespace, gives the
**     header: a null one is refused, and a header of a size that is not 148
**     or 152 is refused;
**   - with no such memory, a module that imports bridge.private is refused;
**   - then each memory of the field shared or private is refused when it is
**     null, of a namespace that is not bridge, or the second of its field.
** A module of the rule imports each set of 5 imports: the memories
** bridge.shared, bridge.private, other.private and beside.private, and the
** function bridge.private. Only the memory bridge.private is the private
** memory: the name beside has the length of bridge.
** Each seed makes 1 list of each kind first, then lists that it chooses: 0 to
** 4 memories of 2 blocks, of a seeded namespace, field and header size.
** Each kind of outcome, and each order of 2 faults, must be reached.
*/
#include <stdio.h>
#include <string.h>

#include "rule.h"

constexpr int MEM_MOST = 4;
constexpr int MEM_RANDOM = 18;
constexpr uint32_t MEM_MODULES = 32;
constexpr uint32_t MEM_OTHER_PRIVATE = 4;
constexpr uint32_t MEM_FUNCTION = 8;
constexpr uint32_t MEM_BESIDE_PRIVATE = 16;
constexpr size_t MEM_SIZE_AT = 132;
constexpr uint32_t MEM_OLD = 148;
constexpr uint32_t MEM_SPLIT = 152;

static const char MEM_GIVE[] = "cannot give a module the memory it imports";
static const char MEM_SHARED[] = "shared";
static const char MEM_PRIVATE[] = "private";
static const char MEM_OTHER_FIELD[] = "block";
static const char MEM_BRIDGE[] = "bridge";
static const char MEM_OTHER[] = "other";
static const char MEM_BESIDE[] = "beside";

enum mem_reach : uint8_t {
    R_MADE_148 = 0,
    R_MADE_152,
    R_MADE_NONE,
    R_MADE_LENT,
    R_SIZE_136,
    R_SIZE_OTHER,
    R_BARE,
    R_NULL_PRIVATE,
    R_NULL_SHARED,
    R_NAMESPACE,
    R_TWICE,
    R_HEADER_FIRST,
    R_NULL_FIRST,
    R_NAMESPACE_FIRST,
    R_OTHER_PRIVATE,
    R_FUNCTION,
    R_BESIDE_PRIVATE,
    R_COUNT
};

static const char *const MEM_REACH[R_COUNT] = {
    "made-148", "made-152", "made-none", "made-lent", "size-136",
    "size-other", "bare", "null-private", "null-shared", "namespace", "twice",
    "header-first", "null-first", "namespace-first", "other-private",
    "function", "beside-private"
};

typedef struct {
    const char *ns;
    const char *field;
    int block;
} mem_entry_t;

typedef struct {
    uint32_t imports;
    uint32_t count;
    mem_entry_t e[MEM_MOST];
    uint32_t size[2];
} mem_case_t;

typedef struct {
    backend_t *be;
    void *block[2];
    backend_memory_t *mem[2];
    backend_module_t *mod[MEM_MODULES];
} mem_data_t;

enum mem_model : uint8_t {
    MODEL_TRUE = 0,
    MODEL_LATE = 1,
    MODEL_NO_NAMESPACE = 2
};

static bool is_private(const mem_entry_t *e)
{
    return (!strcmp(e->field, MEM_PRIVATE));
}

/* The header step of the model: true when it takes the list. */
static bool header_takes(const mem_case_t *c, char *want, size_t room,
    int *reach)
{
    uint32_t k = 0;
    uint32_t size;

    while (k < c->count && !is_private(&c->e[k]))
        k++;
    if (k < c->count && c->e[k].block < 0) {
        snprintf(want, room, "%s: the memory 'private' is null", MEM_GIVE);
        return (*reach = R_NULL_PRIVATE, false);
    }
    if (k == c->count && (c->imports & 2)) {
        snprintf(want, room, "the instance has no private memory, so it has "
            "no header");
        return (*reach = R_BARE, false);
    }
    if (k == c->count)
        return (*reach = R_MADE_NONE, true);
    size = c->size[c->e[k].block];
    *reach = size == MEM_OLD ? R_MADE_148 : R_MADE_152;
    if (size == MEM_OLD || size == MEM_SPLIT)
        return (true);
    snprintf(want, room, "the header has %u bytes, and this backend knows "
        "only a header of 148 or 152", size);
    return (*reach = size == 136 ? R_SIZE_136 : R_SIZE_OTHER, false);
}

/* The step of the memories of the model: true when it takes the list. */
static bool memories_take(const mem_case_t *c, enum mem_model model,
    char *want, size_t room, int *reach)
{
    bool seen[2] = { false, false };
    const mem_entry_t *e;
    int at;

    for (uint32_t k = 0; k < c->count; k++) {
        e = &c->e[k];
        at = !strcmp(e->field, MEM_SHARED) ? 0 : is_private(e) ? 1 : -1;
        if (at < 0)
            continue;
        if (e->block >= 0 && !seen[at] && ((model & MODEL_NO_NAMESPACE)
            || !strcmp(e->ns, MEM_BRIDGE))) {
            seen[at] = true;
            continue;
        }
        if (e->block < 0)
            snprintf(want, room, "%s: the memory '%s' is null", MEM_GIVE,
                e->field);
        else if (strcmp(e->ns, MEM_BRIDGE))
            snprintf(want, room, "%s: the memory '%s' is of '%s', not of '%s'",
                MEM_GIVE, e->field, e->ns, MEM_BRIDGE);
        else
            snprintf(want, room, "%s: the memory '%s' comes 2 times", MEM_GIVE,
                e->field);
        *reach = e->block < 0 ? (at ? R_NULL_PRIVATE : R_NULL_SHARED)
            : strcmp(e->ns, MEM_BRIDGE) ? R_NAMESPACE : R_TWICE;
        return (false);
    }
    return (true);
}

static bool predict(const mem_case_t *c, enum mem_model model, char *want,
    size_t room, int *reach)
{
    int skip;

    if (model & MODEL_LATE)
        return (memories_take(c, model, want, room, reach)
            && header_takes(c, want, room, &skip));
    return (header_takes(c, want, room, reach)
        && memories_take(c, model, want, room, reach));
}

/*
** Counts the kinds of a list: its outcome, a private memory lent to a module
** that imports one, and the order of 2 faults: the model with the memories
** before the header, or with no check of the namespace, refuses it with
** another text.
*/
static void count_kinds(rule_t *r, const mem_case_t *c, const char *want,
    int reach, bool made)
{
    char other[256] = "";
    int late = 0;
    bool lent = false;

    for (uint32_t k = 0; k < c->count; k++)
        lent |= is_private(&c->e[k]);
    r->reach[made && !lent ? R_MADE_NONE : reach]++;
    if (made && lent && (c->imports & 2))
        r->reach[R_MADE_LENT]++;
    if (made && !lent && (c->imports & MEM_OTHER_PRIVATE))
        r->reach[R_OTHER_PRIVATE]++;
    if (made && !lent && (c->imports & MEM_FUNCTION))
        r->reach[R_FUNCTION]++;
    if (made && !lent && (c->imports & MEM_BESIDE_PRIVATE))
        r->reach[R_BESIDE_PRIVATE]++;
    if (made)
        return;
    (void)predict(c, MODEL_LATE, other, sizeof(other), &late);
    if (strcmp(other, want) && (reach == R_SIZE_136 || reach == R_SIZE_OTHER))
        r->reach[R_HEADER_FIRST]++;
    if (strcmp(other, want) && reach == R_NULL_PRIVATE)
        r->reach[R_NULL_FIRST]++;
    late = 0;
    if (reach == R_NAMESPACE && !predict(c, MODEL_NO_NAMESPACE, other,
        sizeof(other), &late) && late == R_TWICE)
        r->reach[R_NAMESPACE_FIRST]++;
}

static uint32_t pick_size(rule_t *r)
{
    static const uint32_t sizes[5] = { 136, 200, 0, 151, 156 };

    return (rule_below(r, 3) ? sizes[rule_below(r, 5)]
        : rule_below(r, 1'000));
}

static void put(mem_case_t *c, const char *ns, const char *field, int block)
{
    if (c->count < MEM_MOST)
        c->e[c->count++] = (mem_entry_t){ ns, field, block };
}

/* 1 list of each kind of the reach, with seeded parts. */
static void make_forced(rule_t *r, int kind, mem_case_t *c)
{
    int b = (int)rule_below(r, 2);
    uint32_t good = rule_below(r, 2) ? MEM_OLD : MEM_SPLIT;

    *c = (mem_case_t){ .imports = 2 | rule_below(r, 2),
        .size = { good, good } };
    if (rule_below(r, 2))
        put(c, MEM_BRIDGE, MEM_OTHER_FIELD, 1 - b);
    if (kind == R_MADE_148 || kind == R_MADE_152)
        c->size[b] = kind == R_MADE_148 ? MEM_OLD : MEM_SPLIT;
    if (kind == R_SIZE_136 || kind == R_SIZE_OTHER || kind == R_HEADER_FIRST)
        c->size[b] = kind == R_SIZE_136 ? 136 : 200 + rule_below(r, 50);
    if (kind == R_OTHER_PRIVATE || kind == R_FUNCTION
        || kind == R_BESIDE_PRIVATE) {
        c->imports = rule_below(r, 2) | (kind == R_FUNCTION ? MEM_FUNCTION
            : kind == R_OTHER_PRIVATE ? MEM_OTHER_PRIVATE
            : MEM_BESIDE_PRIVATE);
        return;
    }
    if (kind == R_BARE || kind == R_MADE_NONE || kind == R_NULL_SHARED) {
        c->imports = kind == R_BARE ? 2 | rule_below(r, 2) : rule_below(r, 2);
        put(c, MEM_BRIDGE, MEM_SHARED, kind == R_NULL_SHARED ? -1 : b);
        return;
    }
    if (kind == R_MADE_LENT)
        put(c, MEM_BRIDGE, MEM_SHARED, 1 - b);
    if (kind == R_NULL_FIRST)
        put(c, MEM_OTHER, MEM_SHARED, b);
    if (kind == R_NAMESPACE || kind == R_NAMESPACE_FIRST
        || kind == R_HEADER_FIRST)
        put(c, MEM_OTHER, MEM_PRIVATE, b);
    else
        put(c, MEM_BRIDGE, MEM_PRIVATE, kind == R_NULL_PRIVATE
            || kind == R_NULL_FIRST ? -1 : b);
    if (kind == R_TWICE || kind == R_NAMESPACE_FIRST)
        put(c, MEM_BRIDGE, MEM_PRIVATE, 1 - b);
    if (kind == R_HEADER_FIRST)
        put(c, MEM_BRIDGE, MEM_SHARED, 1 - b);
}

static void make_random(rule_t *r, mem_case_t *c)
{
    static const char *const fields[3] = { MEM_SHARED, MEM_PRIVATE,
        MEM_OTHER_FIELD };
    bool other_field = false;
    const char *field;
    const char *ns;
    int block;
    uint32_t count = rule_below(r, MEM_MOST + 1);
    uint32_t at;

    *c = (mem_case_t){ .imports = rule_below(r, MEM_MODULES) };
    c->size[0] = pick_size(r);
    c->size[1] = pick_size(r);
    at = rule_below(r, 2);
    if (rule_below(r, 2))
        c->size[at] = rule_below(r, 2) ? MEM_OLD : MEM_SPLIT;
    for (uint32_t k = 0; k < count; k++) {
        field = fields[rule_below(r, 3)];
        if (field == MEM_OTHER_FIELD && other_field)
            field = MEM_SHARED;
        other_field |= field == MEM_OTHER_FIELD;
        ns = rule_below(r, 4) ? MEM_BRIDGE : MEM_OTHER;
        block = (int)rule_below(r, 2);
        if (field != MEM_OTHER_FIELD && !rule_below(r, 5))
            block = -1;
        put(c, ns, field, block);
    }
}

static int judge(rule_t *r, const mem_case_t *c)
{
    mem_data_t *d = r->data;
    backend_memory_import_t given[MEM_MOST];
    backend_err_t err = {};
    char want[256] = "";
    int reach = 0;
    bool made = predict(c, MODEL_TRUE, want, sizeof(want), &reach);
    backend_instance_t *i;

    for (uint32_t k = 0; k < 2; k++)
        memcpy((uint8_t *)d->block[k] + MEM_SIZE_AT, &c->size[k],
            sizeof(uint32_t));
    for (uint32_t k = 0; k < c->count; k++)
        given[k] = (backend_memory_import_t){ c->e[k].ns, c->e[k].field,
            c->e[k].block < 0 ? nullptr : d->mem[c->e[k].block] };
    i = r->api.instance_create(d->mod[c->imports], given, c->count, &err);
    if (i)
        r->api.instance_destroy(i);
    count_kinds(r, c, want, reach, made);
    if (made && !i)
        return (rule_say("seed %llu: a list the model takes is refused: %s\n",
            r->seed, err.text), 1);
    if (!made && i)
        return (rule_say("seed %llu: a list is made, and the model refuses it: "
            "%s\n", r->seed, want), 1);
    if (!made && strcmp(err.text, want))
        return (rule_say("seed %llu: '%s', and the model wants '%s'\n",
            r->seed, err.text, want), 1);
    return (0);
}

static int mem_seed(rule_t *r)
{
    mem_case_t c;
    int fail = 0;

    for (int kind = 0; kind < R_COUNT && !fail; kind++) {
        make_forced(r, kind, &c);
        fail = judge(r, &c);
    }
    for (int k = 0; k < MEM_RANDOM && !fail; k++) {
        make_random(r, &c);
        fail = judge(r, &c);
    }
    return (fail);
}

/* An import of 1 name: a memory of 1 page, or a function of type 0. */
static void add_import(rule_buf_t *body, uint32_t bit)
{
    rule_name(body, bit == MEM_OTHER_PRIVATE ? MEM_OTHER
        : bit == MEM_BESIDE_PRIVATE ? MEM_BESIDE : MEM_BRIDGE);
    rule_name(body, bit == 1 ? MEM_SHARED : MEM_PRIVATE);
    if (bit == MEM_FUNCTION) {
        rule_byte(body, 0);
        rule_u32(body, 0);
        return;
    }
    rule_byte(body, 2);
    rule_byte(body, 0);
    rule_u32(body, 1);
}

/* A module with 1 import for each bit of imports, and 1 type of function. */
static backend_module_t *make_module(rule_t *r, uint32_t imports,
    backend_err_t *err)
{
    rule_buf_t m = {};
    rule_buf_t type = {};
    rule_buf_t body = {};

    rule_head(&m);
    rule_u32(&type, 1);
    rule_byte(&type, 0x60);
    rule_u32(&type, 0);
    rule_u32(&type, 0);
    rule_section(&m, 1, &type);
    rule_u32(&body, (uint32_t)__builtin_popcount(imports));
    for (uint32_t bit = 1; bit < MEM_MODULES; bit <<= 1)
        if (imports & bit)
            add_import(&body, bit);
    rule_section(&m, 2, &body);
    return (rule_compile(r, ((mem_data_t *)r->data)->be, m.b, m.n, err));
}

static int mem_start(rule_t *r)
{
    static mem_data_t d;
    backend_err_t err = {};
    int failed = 0;

    d = (mem_data_t){};
    r->data = &d;
    d.be = rule_backend(r, &err);
    for (uint32_t k = 0; d.be && k < 2; k++) {
        d.block[k] = rule_block_make(RULE_PAGE);
        d.mem[k] = d.block[k] ? r->api.memory_adopt(d.be, d.block[k],
            RULE_PAGE, &err) : nullptr;
        failed |= !d.mem[k];
    }
    for (uint32_t k = 0; d.be && !failed && k < MEM_MODULES; k++) {
        d.mod[k] = make_module(r, k, &err);
        failed |= !d.mod[k];
    }
    if (!d.be || failed)
        rule_say("memories: %s\n", err.text);
    return (!d.be || failed);
}

static void mem_stop(rule_t *r)
{
    mem_data_t *d = r->data;

    for (uint32_t k = 0; k < MEM_MODULES; k++) {
        if (d->mod[k])
            r->api.module_destroy(d->mod[k]);
    }
    for (int k = 0; k < 2; k++) {
        if (d->mem[k])
            r->api.memory_release(d->mem[k]);
        rule_block_free(d->block[k]);
    }
    if (d->be)
        r->api.backend_destroy(d->be);
}

const rule_kind_t RULE_MEMORIES = {
    "memories", "the memories of an instance", MEM_REACH, R_COUNT, mem_start,
    mem_seed, mem_stop
};

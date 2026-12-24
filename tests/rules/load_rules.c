/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the backend gives each module the outcome of the first step that
** refuses it, with the text of that step, and else runs its init:
**   1. instance_get_func refuses an init that is no exported function, and an
**      exported init that is not () -> i32;
**   2. the first call refuses an instance that it cannot make: an import that
**      nobody answers, a second own table, a second own memory, and a memory
**      that starts past memory_limit;
**   3. a trap of init fails the call, and a call of bridge.fail in init or in
**      the start function fails it with the text of the code;
**   4. else init answers 7 for a growth past memory_limit, plus 1 when the
**      start function ran, plus the byte of its data segment.
** A limit past 63 bits is past each memory, so it refuses nothing.
** module_list_imports gives the kind of each import: a function, a memory,
** and each other kind as BACKEND_IMPORT_OTHER.
** Usage: wasm-load-rules <folder> <suffix> <seeds>, then 1 row a line on the
** input: bridge_wasm, the cut build bridge_wasm_cut, or the name of a cut that
** the cut build chooses: tests/rules/cut_backend.h.
** Each seed makes 1 module of each kind first, then modules of a kind that the
** seed chooses. Each kind and each edge must be reached across the seeds, else
** the rule fails.
*/
#include <stdio.h>
#include <string.h>

#include "bridge_backend.h"
#include "bridge_check.h"
#include "cut_backend.h"
#include "memo.h"
#include "rows.h"

constexpr uint64_t PAGE = 65'536;
constexpr size_t ROOM = 4'096;
constexpr int RANDOM_MODULES = 16;
constexpr uint8_t I32 = 0x7F;
constexpr uint8_t I64 = 0x7E;
constexpr uint8_t F32 = 0x7D;
constexpr uint8_t F64 = 0x7C;

static const backend_setting_t RULE_SETTINGS[] = {
    { .key = "reservation", .kind = BACKEND_INT, .v = { .i = 1ll << 32 } },
    { .key = "guard", .kind = BACKEND_INT, .v = { .i = 64ll << 20 } },
    { .key = "max_wasm_stack", .kind = BACKEND_INT, .v = { .i = 512 << 10 } },
    { .key = "stack_margin", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "watchdog_stack", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BACKEND_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BACKEND_BOOL, .v = { .b = false } }
};

enum kind : uint8_t {
    KIND_LOADED = 0,
    KIND_GROW_PAST,
    KIND_GROW_EDGE,
    KIND_MIN_PAST,
    KIND_MIN_EDGE,
    KIND_MEMORIES,
    KIND_TABLES,
    KIND_IMPORT_FUNC,
    KIND_IMPORT_GLOBAL,
    KIND_IMPORT_MEMORY,
    KIND_TRAP,
    KIND_PARAMS,
    KIND_RESULT,
    KIND_RESULTS,
    KIND_NO_EXPORT,
    KIND_NOT_FUNC,
    KIND_FAIL,
    KIND_COUNT
};

enum edge : uint8_t {
    EDGE_START = KIND_COUNT,
    EDGE_DATA,
    EDGE_OUT_OF_BOUNDS,
    EDGE_UNREACHABLE,
    EDGE_NEAR_NAME,
    EDGE_FAIL_START,
    EDGE_FAIL_ZERO,
    EDGE_FAIL_PAST,
    EDGE_PAST_63,
    EDGE_COUNT
};

static const char *const REACH_NAMES[EDGE_COUNT] = {
    "loaded", "grow-past", "grow-edge", "min-past", "min-edge", "memories",
    "tables", "import-func", "import-global", "import-memory", "trap",
    "params", "result", "results", "no-export", "not-func", "fail", "start",
    "data", "out-of-bounds", "unreachable", "near-name", "fail-start",
    "fail-zero", "fail-past", "limit-past-63-bits"
};

static const char *const CHECK_TEXTS[] = { BRIDGE_CHECK_TEXTS };

enum import : uint8_t {
    IMPORT_NONE = 0,
    IMPORT_FUNC,
    IMPORT_GLOBAL,
    IMPORT_MEMORY,
    IMPORT_FAIL
};

enum exported : uint8_t {
    EXPORT_INIT = 0,
    EXPORT_NEAR,
    EXPORT_NONE,
    EXPORT_MEMORY
};

enum stage : uint8_t {
    STAGE_FUNC = 0,
    STAGE_CALL,
    STAGE_STATUS
};

typedef struct {
    enum kind kind;
    uint32_t own;
    uint32_t pages;
    uint32_t tables;
    bool grows;
    uint32_t grow;
    bool start;
    bool data;
    uint8_t data_byte;
    bool trap;
    bool fail_start;
    uint32_t code;
    uint64_t limit;
    enum import import;
    char field[16];
    uint8_t params[2];
    uint32_t param_count;
    uint8_t results[2];
    uint32_t result_count;
    enum exported exported;
    const char *near;
} spec_t;

typedef struct {
    enum stage stage;
    char text[256];
    int32_t status;
} want_t;

typedef struct {
    uint8_t b[ROOM];
    size_t len;
} buf_t;

typedef struct {
    backend_api_t api;
    backend_t *be;
    uint64_t x;
    buf_t bytes;
    buf_t part;
    uint32_t reach[EDGE_COUNT];
} rule_t;

static const char *rule_folder;
static const char *rule_suffix;
static const char *rule_seeds;

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static uint32_t pick(uint64_t *x, uint32_t n)
{
    return ((uint32_t)(next(x) % n));
}

static void put(buf_t *o, uint8_t v)
{
    if (o->len < ROOM)
        o->b[o->len++] = v;
}

static void put_bytes(buf_t *o, const uint8_t *p, size_t n)
{
    for (size_t i = 0; i < n; i++)
        put(o, p[i]);
}

static void put_u32(buf_t *o, uint32_t v)
{
    do {
        uint8_t low = (uint8_t)(v & 0x7F);

        v >>= 7;
        put(o, (uint8_t)(low | (v ? 0x80 : 0)));
    } while (v);
}

static void put_s32(buf_t *o, int32_t v)
{
    bool more = true;

    while (more) {
        uint8_t low = (uint8_t)(v & 0x7F);

        v >>= 7;
        more = !((v == 0 && !(low & 0x40)) || (v == -1 && (low & 0x40)));
        put(o, (uint8_t)(low | (more ? 0x80 : 0)));
    }
}

static void put_name(buf_t *o, const char *s)
{
    put_u32(o, (uint32_t)strlen(s));
    put_bytes(o, (const uint8_t *)s, strlen(s));
}

static void put_section(buf_t *m, uint8_t id, const buf_t *p)
{
    put(m, id);
    put_u32(m, (uint32_t)p->len);
    put_bytes(m, p->b, p->len);
}

/* ---- the modules ---- */

static void make_shape(spec_t *s, uint64_t *x, bool forced,
    unsigned long long seed)
{
    static const char *const NEAR[] = { "ini", "init_", "Init", "inits",
        "start" };
    static const uint8_t WIDE[] = { I64, F32, F64 };

    switch (s->kind) {
        case KIND_PARAMS:
            s->param_count = 1 + pick(x, 2);
            s->params[0] = pick(x, 2) ? I32 : I64;
            s->params[1] = pick(x, 2) ? I32 : I64;
            break;
        case KIND_RESULT:
            s->results[0] = forced ? I64 : WIDE[pick(x, 3)];
            break;
        case KIND_RESULTS:
            s->result_count = 2 * pick(x, 2);
            break;
        case KIND_NO_EXPORT:
            s->exported = (forced ? seed & 1 : pick(x, 2)) ? EXPORT_NEAR
                : EXPORT_NONE;
            s->near = NEAR[pick(x, 5)];
            break;
        case KIND_NOT_FUNC:
            s->exported = EXPORT_MEMORY;
            break;
        default:
            break;
    }
}

static void make_limits(spec_t *s, uint64_t *x, bool forced)
{
    uint32_t room = (uint32_t)(s->limit / PAGE) - s->pages;

    s->grow = pick(x, room + 1);
    switch (s->kind) {
        case KIND_LOADED:
            if (forced) {
                s->start = true;
                s->data = true;
                s->grows = true;
            } else if (pick(x, 4) == 0)
                s->own = 0;
            break;
        case KIND_GROW_PAST:
            s->grows = true;
            s->grow = room + 1 + pick(x, 2);
            break;
        case KIND_GROW_EDGE:
            s->limit = (s->pages + 1 + pick(x, 3)) * PAGE;
            s->grows = true;
            s->grow = (uint32_t)(s->limit / PAGE) - s->pages;
            break;
        case KIND_MIN_PAST:
            s->limit = (s->pages - 1) * PAGE + pick(x, (uint32_t)PAGE);
            break;
        case KIND_MIN_EDGE:
            s->limit = s->pages * PAGE;
            s->grow = pick(x, 2);
            break;
        case KIND_MEMORIES:
            s->own = 2;
            break;
        case KIND_TABLES:
            s->tables = 2;
            break;
        default:
            break;
    }
}

/* Makes init or the start function fail a check, by a code of any range. */
static void make_fail(spec_t *s, uint64_t *x, bool forced,
    unsigned long long seed)
{
    static const uint32_t EDGES[] = { 0, BRIDGE_CHECKS + 1, BRIDGE_CHECKS - 1,
        UINT32_MAX };

    s->import = IMPORT_FAIL;
    snprintf(s->field, sizeof(s->field), "fail");
    s->fail_start = forced ? seed & 1 : pick(x, 2);
    s->start = s->start || s->fail_start;
    s->code = forced ? EDGES[seed / 2 % 4] : pick(x, 2 * BRIDGE_CHECKS);
}

static void make_spec(spec_t *s, uint64_t *x, enum kind k, bool forced,
    unsigned long long seed)
{
    *s = (spec_t){ .kind = k, .own = 1, .pages = 1 + pick(x, 3),
        .tables = pick(x, 2), .results = { I32 }, .result_count = 1 };
    s->data_byte = (uint8_t)(1 + pick(x, 50));
    s->limit = (s->pages + pick(x, 4)) * PAGE
        + (pick(x, 2) ? 0 : 1 + pick(x, (uint32_t)PAGE - 1));
    s->start = pick(x, 2);
    s->data = pick(x, 2);
    s->grows = pick(x, 2);
    snprintf(s->field, sizeof(s->field), "f%u", pick(x, 100));
    make_limits(s, x, forced);
    if (forced ? k == KIND_LOADED && seed & 1 : pick(x, 6) == 0)
        s->limit |= 1ull << 63;
    make_shape(s, x, forced, seed);
    if (k == KIND_IMPORT_FUNC)
        s->import = IMPORT_FUNC;
    if (k == KIND_IMPORT_GLOBAL)
        s->import = IMPORT_GLOBAL;
    if (k == KIND_IMPORT_MEMORY) {
        s->import = IMPORT_MEMORY;
        s->own = 0;
    }
    if (k == KIND_FAIL)
        make_fail(s, x, forced, seed);
    if (k == KIND_TRAP) {
        s->trap = true;
        s->own = forced ? (uint32_t)(seed & 1) : pick(x, 2);
    }
    if (!s->own) {
        s->start = false;
        s->data = false;
        s->grows = false;
    }
}

static void put_types(rule_t *r, const spec_t *s)
{
    buf_t *p = &r->part;

    p->len = 0;
    put_u32(p, 3);
    put(p, 0x60);
    put_u32(p, 0);
    put_u32(p, 0);
    put(p, 0x60);
    put_u32(p, s->param_count);
    put_bytes(p, s->params, s->param_count);
    put_u32(p, s->result_count);
    for (uint32_t k = 0; k < s->result_count; k++)
        put(p, k ? I32 : s->results[0]);
    put_bytes(p, (const uint8_t[]){ 0x60, 0x01, I32, 0x00 }, 4);
    put_section(&r->bytes, 1, p);
}

static void put_imports(rule_t *r, const spec_t *s)
{
    buf_t *p = &r->part;

    if (!s->import)
        return;
    p->len = 0;
    put_u32(p, 1);
    put_name(p, s->import == IMPORT_FAIL ? "bridge" : "elsewhere");
    put_name(p, s->field);
    if (s->import == IMPORT_FUNC || s->import == IMPORT_FAIL) {
        put(p, 0x00);
        put_u32(p, s->import == IMPORT_FAIL ? 2 : 0);
    } else if (s->import == IMPORT_GLOBAL) {
        put(p, 0x03);
        put(p, I32);
        put(p, 0x00);
    } else {
        put(p, 0x02);
        put(p, 0x00);
        put(p, 0x01);
    }
    put_section(&r->bytes, 2, p);
}

static void put_tables_and_memories(rule_t *r, const spec_t *s)
{
    buf_t *p = &r->part;

    if (s->tables) {
        p->len = 0;
        put_u32(p, s->tables);
        for (uint32_t k = 0; k < s->tables; k++) {
            put(p, 0x70);
            put(p, 0x00);
            put(p, 0x01);
        }
        put_section(&r->bytes, 4, p);
    }
    if (s->own) {
        p->len = 0;
        put_u32(p, s->own);
        for (uint32_t k = 0; k < s->own; k++) {
            put(p, 0x00);
            put_u32(p, k ? 1 : s->pages);
        }
        put_section(&r->bytes, 5, p);
    }
}

static void put_exports(rule_t *r, const spec_t *s, uint32_t init)
{
    buf_t *p = &r->part;

    if (s->exported == EXPORT_NONE)
        return;
    p->len = 0;
    put_u32(p, 1);
    put_name(p, s->exported == EXPORT_NEAR ? s->near : "init");
    put(p, s->exported == EXPORT_MEMORY ? 0x02 : 0x00);
    put_u32(p, s->exported == EXPORT_MEMORY ? 0 : init);
    put_section(&r->bytes, 7, p);
}

/* Calls bridge.fail, the function 0, with the code. */
static void put_fail(buf_t *b, const spec_t *s)
{
    put(b, 0x41);
    put_s32(b, (int32_t)s->code);
    put_bytes(b, (const uint8_t[]){ 0x10, 0x00 }, 2);
}

/* The body of init: its answer, or a constant of each type it gives. */
static void put_init(buf_t *b, const spec_t *s)
{
    static const uint8_t GROWS[] = { 0x40, 0x00, 0x41, 0x7F, 0x46, 0x04, 0x7F,
        0x41, 0x07, 0x05, 0x41, 0x00, 0x0B, 0x6A };
    static const uint8_t STARTED[] = { 0x41, 0x00, 0x28, 0x02, 0x00, 0x6A };
    static const uint8_t DATA[] = { 0x41, 0x04, 0x2D, 0x00, 0x00, 0x6A };
    static const uint8_t ZERO[8] = { };
    bool shaped = s->result_count == 1 && s->results[0] == I32;

    put(b, 0x00);
    for (uint32_t k = 0; k < s->result_count && !shaped; k++) {
        uint8_t type = k ? I32 : s->results[0];

        put(b, (uint8_t)(type == I32 ? 0x41 : type == I64 ? 0x42
            : type == F32 ? 0x43 : 0x44));
        put_bytes(b, ZERO, type == F32 ? 4 : type == F64 ? 8 : 1);
    }
    if (s->import == IMPORT_FAIL && !s->fail_start)
        put_fail(b, s);
    if (s->trap && s->own) {
        put(b, 0x41);
        put_s32(b, (int32_t)(s->pages * PAGE));
        put_bytes(b, (const uint8_t[]){ 0x28, 0x02, 0x00, 0x1A }, 4);
    } else if (s->trap)
        put(b, 0x00);
    if (shaped) {
        put_bytes(b, (const uint8_t[]){ 0x41, 0x00 }, 2);
        if (s->grows) {
            put(b, 0x41);
            put_s32(b, (int32_t)s->grow);
            put_bytes(b, GROWS, sizeof(GROWS));
        }
        if (s->start)
            put_bytes(b, STARTED, sizeof(STARTED));
        if (s->data)
            put_bytes(b, DATA, sizeof(DATA));
    }
    put(b, 0x0B);
}

static void put_code(rule_t *r, const spec_t *s)
{
    static const uint8_t START[] = { 0x41, 0x00, 0x41, 0x01, 0x36, 0x02, 0x00,
        0x0B };
    buf_t body = { };
    buf_t *p = &r->part;

    p->len = 0;
    put_u32(p, 1 + s->start);
    if (s->start) {
        put(&body, 0x00);
        if (s->fail_start)
            put_fail(&body, s);
        put_bytes(&body, START, sizeof(START));
        put_u32(p, (uint32_t)body.len);
        put_bytes(p, body.b, body.len);
        body.len = 0;
    }
    put_init(&body, s);
    put_u32(p, (uint32_t)body.len);
    put_bytes(p, body.b, body.len);
    put_section(&r->bytes, 10, p);
}

static void build(rule_t *r, const spec_t *s)
{
    static const uint8_t HEADER[8] = { 0, 'a', 's', 'm', 1, 0, 0, 0 };
    static const uint8_t DATA[] = { 0x01, 0x00, 0x41, 0x04, 0x0B, 0x01 };
    uint32_t base = s->import == IMPORT_FUNC || s->import == IMPORT_FAIL;
    buf_t *p = &r->part;

    r->bytes.len = 0;
    put_bytes(&r->bytes, HEADER, sizeof(HEADER));
    put_types(r, s);
    put_imports(r, s);
    p->len = 0;
    put_u32(p, 1 + s->start);
    if (s->start)
        put(p, 0);
    put(p, 1);
    put_section(&r->bytes, 3, p);
    put_tables_and_memories(r, s);
    put_exports(r, s, base + s->start);
    if (s->start) {
        p->len = 0;
        put_u32(p, base);
        put_section(&r->bytes, 8, p);
    }
    put_code(r, s);
    if (s->data) {
        p->len = 0;
        put_bytes(p, DATA, sizeof(DATA));
        put(p, s->data_byte);
        put_section(&r->bytes, 11, p);
    }
}

/* ---- the rule ---- */

static void expect(const spec_t *s, want_t *w)
{
    const char *head = "made no instance:";
    bool shaped = !s->param_count && s->result_count == 1
        && s->results[0] == I32;
    bool past = s->grows && (s->pages + s->grow) * PAGE > s->limit;

    *w = (want_t){ .stage = STAGE_CALL };
    if (s->exported != EXPORT_INIT || !shaped) {
        w->stage = STAGE_FUNC;
        snprintf(w->text, sizeof(w->text), "%s", s->exported != EXPORT_INIT
            ? "no exported function 'init'"
            : "its export 'init' is not () -> i32");
    } else if (s->import == IMPORT_FAIL)
        snprintf(w->text, sizeof(w->text), "the module failed a check: %s",
            CHECK_TEXTS[s->code < BRIDGE_CHECKS ? s->code : 0]);
    else if (s->import)
        snprintf(w->text, sizeof(w->text), "%s unknown import: `elsewhere::%s` "
            "has not been defined", head, s->field);
    else if (s->tables == 2)
        snprintf(w->text, sizeof(w->text), "%s resource limit exceeded: table "
            "count too high at 2", head);
    else if (s->own == 2)
        snprintf(w->text, sizeof(w->text), "%s resource limit exceeded: memory "
            "count too high at 2", head);
    else if (s->own && s->pages * PAGE > s->limit)
        snprintf(w->text, sizeof(w->text), "%s memory minimum size of %u pages "
            "exceeds memory limits", head, s->pages);
    else if (s->trap)
        snprintf(w->text, sizeof(w->text), "trapped: %s", s->own
            ? "out of bounds memory access"
            : "wasm `unreachable` instruction executed");
    else {
        w->stage = STAGE_STATUS;
        w->status = (past ? 7 : 0) + s->start + (s->data ? s->data_byte : 0);
    }
}

/* The fault of the imports that module_list_imports gives, or null. */
static const char *check_imports(rule_t *r, backend_module_t *m,
    const spec_t *s)
{
    static const enum backend_import_kind KINDS[] = { BACKEND_IMPORT_OTHER,
        BACKEND_IMPORT_FUNC, BACKEND_IMPORT_OTHER, BACKEND_IMPORT_MEMORY,
        BACKEND_IMPORT_FUNC };
    const char *ns = s->import == IMPORT_FAIL ? "bridge" : "elsewhere";
    backend_import_t list[4] = { };
    uint32_t n = r->api.module_list_imports(m, list, 4);

    if (n != (s->import ? 1u : 0u))
        return ("module_list_imports gives another count of imports");
    if (!n)
        return (nullptr);
    if (list[0].ns_len != strlen(ns)
        || memcmp(list[0].ns, ns, list[0].ns_len)
        || list[0].field_len != strlen(s->field)
        || memcmp(list[0].field, s->field, list[0].field_len))
        return ("module_list_imports gives another name of the import");
    if (list[0].kind != KINDS[s->import])
        return ("module_list_imports gives another kind of the import");
    return (nullptr);
}

static int fault(unsigned long long seed, int n, const spec_t *s,
    const char *what, const char *text)
{
    memo_say("seed %llu: module %d of the kind %s: %s%s%s\n", seed, n,
        REACH_NAMES[s->kind], what, text[0] ? ": " : "", text);
    return (1);
}

/* Runs init, and compares each step with the step that the rule wants. A start
** function that fails a check must fail in silence too, with a null err. */
static int run_init(rule_t *r, backend_instance_t *i, const spec_t *s,
    const want_t *w, unsigned long long seed, int n)
{
    backend_err_t err = { };
    backend_func_t *f;
    int32_t status = -1;
    char said[64];

    r->api.instance_set_memory_limit(i, s->limit);
    f = r->api.instance_get_func(i, "init", &err);
    if (!f)
        return (w->stage != STAGE_FUNC || strcmp(err.text, w->text)
            ? fault(seed, n, s, "init refused", err.text) : 0);
    if (w->stage == STAGE_FUNC)
        return (fault(seed, n, s, "init found, and the rule wants",
            w->text));
    if (r->api.call(f, &status, &err)) {
        if (s->fail_start && !r->api.call(f, &status, nullptr))
            return (fault(seed, n, s, "a start function that fails a check "
                "ran with no room for a reason", ""));
        return (w->stage != STAGE_CALL
            || strncmp(err.text, w->text, strlen(w->text))
            ? fault(seed, n, s, "the call failed", err.text) : 0);
    }
    snprintf(said, sizeof(said), "%d, and the rule wants %d", status,
        w->status);
    if (w->stage == STAGE_CALL)
        return (fault(seed, n, s, "init answered, and the rule wants",
            w->text));
    return (status != w->status ? fault(seed, n, s, "init answered", said)
        : 0);
}

static void count_reach(rule_t *r, const spec_t *s)
{
    r->reach[s->kind]++;
    r->reach[EDGE_START] += s->start;
    r->reach[EDGE_DATA] += s->data;
    r->reach[EDGE_OUT_OF_BOUNDS] += s->trap && s->own;
    r->reach[EDGE_UNREACHABLE] += s->trap && !s->own;
    r->reach[EDGE_FAIL_START] += s->fail_start;
    r->reach[EDGE_FAIL_ZERO] += s->import == IMPORT_FAIL && !s->code;
    r->reach[EDGE_FAIL_PAST] += s->code > BRIDGE_CHECKS;
    r->reach[EDGE_PAST_63] += s->kind == KIND_LOADED && s->limit >> 63
        && s->own && s->grows;
    r->reach[EDGE_NEAR_NAME] += s->exported == EXPORT_NEAR;
}

static int check(rule_t *r, unsigned long long seed, int n, enum kind k)
{
    spec_t s;
    want_t w;
    backend_err_t err = { };
    backend_source_t source = { };
    backend_module_t *m;
    backend_instance_t *i;
    const char *wrong;
    int bad;

    make_spec(&s, &r->x, k, n < KIND_COUNT, seed);
    build(r, &s);
    expect(&s, &w);
    source.bytes = r->bytes.b;
    source.len = r->bytes.len;
    m = r->api.module_compile(r->be, &source, &err);
    if (!m)
        return (fault(seed, n, &s, "not compiled", err.text));
    wrong = check_imports(r, m, &s);
    i = wrong ? nullptr : r->api.instance_create(m, nullptr, 0, &err);
    if (wrong)
        bad = fault(seed, n, &s, wrong, "");
    else if (!i)
        bad = fault(seed, n, &s, "no instance", err.text);
    else
        bad = run_init(r, i, &s, &w, seed, n);
    if (i)
        r->api.instance_destroy(i);
    r->api.module_destroy(m);
    if (!bad)
        count_reach(r, &s);
    return (bad);
}

static int run_seed(rule_t *r, unsigned long long seed)
{
    int bad = 0;

    r->x = seed * 0x9E3779B97F4A7C15u + 1;
    for (int n = 0; n < KIND_COUNT + RANDOM_MODULES && !bad; n++)
        bad = check(r, seed, n, n < KIND_COUNT ? (enum kind)n
            : (enum kind)pick(&r->x, KIND_COUNT));
    return (bad);
}

static int reached(const rule_t *r)
{
    int missed = 0;

    memo_say("reach:");
    for (int k = 0; k < EDGE_COUNT; k++)
        memo_say(" %s %u", REACH_NAMES[k], r->reach[k]);
    memo_say("\n");
    for (int k = 0; k < EDGE_COUNT; k++) {
        if (!r->reach[k]) {
            memo_say("the seeds did not reach %s\n", REACH_NAMES[k]);
            missed = 1;
        }
    }
    return (missed);
}

static int run_backend(const char *name)
{
    constexpr uint32_t count = sizeof(RULE_SETTINGS) / sizeof(*RULE_SETTINGS);
    backend_setting_t settings[count + 1];
    static rule_t r;
    backend_err_t err = { };
    char path[512];
    void *lib;
    FILE *f = fopen(rule_seeds, "r");
    unsigned long long seed;
    uint32_t seeds = 0;
    uint32_t fail = 0;

    r = (rule_t){ };
    snprintf(path, sizeof(path), "%s/%s%s", rule_folder, cut_build(name),
        rule_suffix);
    lib = f ? backend_open(path, &r.api, &err) : nullptr;
    if (lib)
        r.be = r.api.backend_create(settings, cut_settings(RULE_SETTINGS,
            count, cut_of(name), settings), &err);
    if (!r.be) {
        memo_say("load-rules: no seeds, or no backend %s: %s\n", path,
            err.text);
        if (lib)
            backend_close(lib);
        if (f)
            fclose(f);
        return (2);
    }
    while (fscanf(f, "%llu", &seed) == 1) {
        seeds++;
        fail += (uint32_t)run_seed(&r, seed);
    }
    fclose(f);
    fail += (uint32_t)reached(&r);
    memo_say("the loads: %u seeds, %u fail\n", seeds, fail);
    r.api.backend_destroy(r.be);
    backend_close(lib);
    return (fail != 0);
}

static int run(int count, char **words)
{
    bool truth = count == 2 && !strcmp(words[1], "bridge_wasm");
    int status;

    if (count != 2) {
        memo_say("load-rules: give the name of a backend\n");
        return (2);
    }
    if (truth && memo_again(&status))
        return (status);
    status = run_backend(words[1]);
    return (truth ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        printf("usage: wasm-load-rules <folder> <suffix> <seeds>\n");
        return (2);
    }
    rule_folder = argv[1];
    rule_suffix = argv[2];
    rule_seeds = argv[3];
    setvbuf(stdout, nullptr, _IONBF, 0);
    return (rows_run(run));
}

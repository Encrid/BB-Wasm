/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the check gives each module the reason of its first fault, in the
** order of the check, and accepts a module with no fault:
**   1. more than SCAN_MEMORIES memories: the check cannot read it;
**   2. the first export of a memory of Bridge;
**   3. the first active data segment on a memory of Bridge;
**   4. the first own function that reaches a memory of Bridge, and that is no
**      exact copy of an accessor of acc.wasm.
** A memory of Bridge is the import bridge.shared or bridge.private. The rule
** claims the whole text of the reason.
** Each seed makes 1 module of each forced shape first, then modules of a shape
** that the seed chooses:
**   own       exports, data and functions only on memories that are not of
**             Bridge, and 1 function with each form of instruction;
**   export    1 export of a memory of Bridge;
**   data      1 data segment on a memory of Bridge;
**   reach     1 function that loads from a memory of Bridge;
**   fill      1 function that reaches a memory of Bridge only by memory.fill;
**   exact     each function of acc.wasm, copied as it is;
**   changed   the same, with 1 constant of 1 accessor changed;
**   memories  more memories than the check reads;
**   two       2 faults of the export and data sections;
**   random    each part from the seed.
** Each outcome, each edge and each form of instruction must be reached across
** the seeds, else the rule fails. A variant of the program with a check of the
** source cut out must fail by this claim.
*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "cut_main.h"
#include "wasm_scan.h"

constexpr size_t ROOM = 1 << 16;
constexpr uint32_t MOST_MEMORIES = 20;
constexpr uint32_t MOST_FUNCS = 6;
constexpr uint32_t MOST_EXPORTS = 4;
constexpr uint32_t MOST_DATAS = 4;
constexpr uint32_t MOST_ROOTS = 64;
constexpr int RANDOM_MODULES = 32;

enum role : uint8_t {
    ROLE_SHARED = 0,
    ROLE_PRIVATE,
    ROLE_MAIN,
    ROLE_OTHER,
    ROLE_OWN
};

enum form : uint8_t {
    FORM_NONE = 0,
    FORM_BLOCK,
    FORM_LABEL,
    FORM_LABELS,
    FORM_CALL,
    FORM_CALL_INDIRECT,
    FORM_INDEX,
    FORM_I32,
    FORM_I64,
    FORM_F32,
    FORM_F64,
    FORM_TYPES,
    FORM_REF_TYPE,
    FORM_FC_NONE,
    FORM_FC_INDEX,
    FORM_FC_TWO,
    FORM_FD_V128,
    FORM_FD_LANE,
    FORM_FD_NONE,
    FORM_MEMARG,
    FORM_MEMORY,
    FORM_FC_INIT,
    FORM_FC_COPY,
    FORM_FC_FILL,
    FORM_FD_MEMARG,
    FORM_FD_MEMARG_LANE,
    FORM_COUNT
};

static const char *const FORM_NAMES[FORM_COUNT] = {
    "none", "block", "label", "labels", "call", "call-indirect", "index",
    "i32", "i64", "f32", "f64", "types", "ref-type", "fc-none", "fc-index",
    "fc-two", "fd-v128", "fd-lane", "fd-none", "memarg", "memory", "fc-init",
    "fc-copy", "fc-fill", "fd-memarg", "fd-memarg-lane"
};

enum mode : uint8_t {
    MODE_OWN = 0,
    MODE_REACH,
    MODE_FILL,
    MODE_RANDOM,
    MODE_EVERY
};

enum shape : uint8_t {
    SHAPE_OWN = 0,
    SHAPE_EXPORT,
    SHAPE_DATA,
    SHAPE_REACH,
    SHAPE_FILL,
    SHAPE_EXACT,
    SHAPE_CHANGED,
    SHAPE_MEMORIES,
    SHAPE_TWO,
    SHAPE_RANDOM
};

static const char *const SHAPE_NAMES[] = {
    "own", "export", "data", "reach", "fill", "exact", "changed", "memories",
    "two", "random"
};

enum reach : uint8_t {
    REACH_ACCEPTED = 0,
    REACH_UNREAD,
    REACH_EXPORT,
    REACH_DATA,
    REACH_FUNCTION,
    REACH_EXPORT_OWN,
    REACH_DATA_OWN,
    REACH_FUNCTION_OWN,
    REACH_EXACT,
    REACH_CHANGED,
    REACH_FILL,
    REACH_TWO,
    REACH_COUNT
};

static const char *const REACH_NAMES[REACH_COUNT] = {
    "accepted", "unread", "export", "data", "function", "export-own",
    "data-own", "function-own", "exact", "changed", "fill", "two"
};

typedef struct {
    uint8_t b[ROOM];
    size_t len;
} buf_t;

typedef struct {
    uint8_t roles[MOST_MEMORIES];
    uint32_t imported;
    uint32_t memories;
    uint32_t func_imports;
    bool acc;
    int32_t changed;
    uint32_t funcs;
    enum mode modes[MOST_FUNCS];
    bool touches[MOST_FUNCS];
    bool fill_only[MOST_FUNCS];
    bool own_ops[MOST_FUNCS];
    uint8_t export_kind[MOST_EXPORTS];
    uint32_t export_index[MOST_EXPORTS];
    uint32_t exports;
    uint32_t data_mode[MOST_DATAS];
    uint32_t data_memory[MOST_DATAS];
    uint32_t datas;
    uint32_t forms[FORM_COUNT];
} model_t;

/* The functions of acc.wasm, and the accessors whose constant can change. */
static struct {
    scan_module_t m;
    uint32_t roots[MOST_ROOTS];
    uint32_t constant_at[MOST_ROOTS];
    uint32_t root_count;
} acc;

static buf_t module_buf;
static buf_t part;
static buf_t bodies[MOST_FUNCS];
static uint8_t changed_body[ROOM];
static uint32_t reach[REACH_COUNT];
static uint32_t form_reach[FORM_COUNT];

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

static void put_s64(buf_t *o, int64_t v)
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

static void put_random(buf_t *o, uint64_t *x, size_t n)
{
    for (size_t i = 0; i < n; i++)
        put(o, (uint8_t)next(x));
}

static void put_section(uint8_t id, const buf_t *p)
{
    put(&module_buf, id);
    put_u32(&module_buf, (uint32_t)p->len);
    put_bytes(&module_buf, p->b, p->len);
}

static bool is_bridge(uint8_t role)
{
    return (role == ROLE_SHARED || role == ROLE_PRIVATE);
}

/* Whether the memory of the index is a memory of Bridge in the module. */
static bool on_bridge(const model_t *d, uint32_t memory)
{
    return (memory < d->memories && is_bridge(d->roles[memory]));
}

/* ---- acc.wasm ---- */

static uint32_t read_u32(const uint8_t **p, const uint8_t *end)
{
    uint32_t v = 0;
    uint32_t shift = 0;
    uint8_t b = 0x80;

    while ((b & 0x80) && *p < end && shift < 35) {
        b = *(*p)++;
        v |= (uint32_t)(b & 0x7F) << shift;
        shift += 7;
    }
    return (v);
}

static const uint8_t *find_section(const uint8_t *b, size_t len, uint8_t id,
    uint32_t *size)
{
    const uint8_t *p = b + 8;
    const uint8_t *end = b + len;

    while (p < end) {
        uint8_t at = *p++;

        *size = read_u32(&p, end);
        if (at == id)
            return (p);
        p += *size;
    }
    return (nullptr);
}

/* The offset of the first of 2 small constants before a call, or 0. */
static uint32_t find_constant(const scan_body_t *body)
{
    const uint8_t *b = body->at;

    for (uint32_t i = 0; i + 4 < body->len; i++) {
        if (b[i] == 0x41 && b[i + 1] < 0x40 && b[i + 2] == 0x41
            && b[i + 3] < 0x40 && b[i + 4] == 0x10)
            return (i + 1);
    }
    return (0);
}

/*
** Reads acc.wasm, and keeps each typed accessor to change: acc_get_* or
** acc_set_* with a name of at most 11 bytes. Each loads or stores a memory of
** Bridge itself, and its first constant is the size of its load or store. So
** a changed size gives a body of no accessor.
*/
static bool acc_open(void)
{
    size_t len = 0;
    const uint8_t *b = scan_acc(&len);
    uint32_t size = 0;
    const uint8_t *p;
    const uint8_t *end;
    uint32_t count;

    if (!scan_read(&acc.m, b, len) || acc.m.memories != 3
        || acc.m.roles[0] != SCAN_SHARED || acc.m.roles[1] != SCAN_PRIVATE
        || acc.m.roles[2] != SCAN_OWN || acc.m.imported != 1 || acc.m.fail)
        return (false);
    p = find_section(b, len, 7, &size);
    if (!p)
        return (false);
    end = p + size;
    count = read_u32(&p, end);
    while (count-- && p < end) {
        uint32_t n = read_u32(&p, end);
        bool named = n > 8 && n <= 11 && (!memcmp(p, "acc_get_", 8)
            || !memcmp(p, "acc_set_", 8));
        uint8_t kind;
        uint32_t index;

        p += n;
        kind = *p++;
        index = read_u32(&p, end) - acc.m.imported;
        if (kind || !named || index >= acc.m.defined
            || acc.root_count == MOST_ROOTS)
            continue;
        acc.constant_at[acc.root_count] = find_constant(&acc.m.bodies[index]);
        if (acc.constant_at[acc.root_count])
            acc.roots[acc.root_count++] = index;
    }
    return (acc.root_count > 0);
}

/* ---- the model ---- */

static void add_memory(model_t *d, uint8_t role)
{
    if (d->memories < MOST_MEMORIES)
        d->roles[d->memories++] = role;
}

/* An imported memory after the other imports, before the own memories. */
static void insert_import(model_t *d, uint8_t role)
{
    if (d->memories == MOST_MEMORIES)
        return;
    memmove(d->roles + d->imported + 1, d->roles + d->imported,
        d->memories - d->imported);
    d->roles[d->imported++] = role;
    d->memories++;
}

/* A memory of Bridge, or one that is not, from the seed; or -1. */
static int32_t pick_memory(const model_t *d, uint64_t *x, bool bridge)
{
    uint32_t found[MOST_MEMORIES];
    uint32_t n = 0;

    for (uint32_t k = 0; k < d->memories; k++) {
        if (is_bridge(d->roles[k]) == bridge)
            found[n++] = k;
    }
    return (n ? (int32_t)found[pick(x, n)] : -1);
}

/* Imports from the seed, then 0 to 2 own memories. */
static void layout(model_t *d, uint64_t *x, bool bridge)
{
    static const uint8_t ROLES[] = { ROLE_MAIN, ROLE_OTHER, ROLE_SHARED,
        ROLE_PRIVATE };
    uint32_t imports = pick(x, 4);
    uint32_t own = pick(x, 3);

    for (uint32_t k = 0; k < imports; k++)
        add_memory(d, ROLES[pick(x, bridge ? 4 : 2)]);
    d->imported = d->memories;
    for (uint32_t k = 0; k < own; k++)
        add_memory(d, ROLE_OWN);
}

static void add_export(model_t *d, uint8_t kind, uint32_t index)
{
    if (d->exports == MOST_EXPORTS)
        return;
    d->export_kind[d->exports] = kind;
    d->export_index[d->exports++] = index;
}

/* An active data segment on the memory: of mode 0 for memory 0 at times. */
static void add_data(model_t *d, uint64_t *x, uint32_t memory)
{
    if (d->datas == MOST_DATAS)
        return;
    d->data_mode[d->datas] = memory == 0 && pick(x, 2) ? 0 : 2;
    d->data_memory[d->datas++] = memory;
}

static void random_parts(model_t *d, uint64_t *x)
{
    uint32_t exports = pick(x, 4);
    uint32_t datas = pick(x, 4);

    for (uint32_t k = 0; k < exports; k++) {
        uint8_t kind = (uint8_t)pick(x, 4);

        if (kind == 2 && d->memories)
            add_export(d, 2, pick(x, d->memories));
        else
            add_export(d, kind == 2 ? 0 : kind, pick(x, 8));
    }
    for (uint32_t k = 0; k < datas; k++) {
        if (!d->memories || pick(x, 4) == 0) {
            d->data_mode[d->datas] = 1;
            d->data_memory[d->datas++] = 0;
        } else
            add_data(d, x, pick(x, d->memories));
    }
}

static void add_funcs(model_t *d, uint64_t *x, enum mode first, uint32_t more)
{
    static const enum mode MODES[] = { MODE_OWN, MODE_REACH, MODE_FILL,
        MODE_RANDOM };

    d->modes[d->funcs++] = first;
    for (uint32_t k = 0; k < more && d->funcs < MOST_FUNCS; k++)
        d->modes[d->funcs++] = first == MODE_RANDOM ? MODES[pick(x, 4)]
            : MODE_OWN;
}

static void make_model(model_t *d, uint64_t *x, enum shape s)
{
    *d = (model_t){ .changed = -1 };
    d->acc = s == SHAPE_EXACT || s == SHAPE_CHANGED
        || (s == SHAPE_RANDOM && pick(x, 4) == 0);
    if (d->acc) {
        add_memory(d, ROLE_SHARED);
        add_memory(d, ROLE_PRIVATE);
        add_memory(d, ROLE_MAIN);
        d->imported = 3;
        d->func_imports = acc.m.imported;
        if (pick(x, 2))
            add_memory(d, ROLE_OWN);
    } else
        d->func_imports = pick(x, 3);
    if (s == SHAPE_CHANGED || (s == SHAPE_RANDOM && d->acc && pick(x, 2)))
        d->changed = (int32_t)pick(x, acc.root_count);
    if (s == SHAPE_MEMORIES) {
        uint32_t total = SCAN_MEMORIES + 1 + pick(x, 4);
        uint32_t imports = pick(x, 5);

        for (uint32_t k = 0; k < imports; k++)
            add_memory(d, (uint8_t)pick(x, 4));
        d->imported = d->memories;
        while (d->memories < total)
            add_memory(d, ROLE_OWN);
        return;
    }
    if (!d->acc)
        layout(d, x, s != SHAPE_OWN || pick(x, 2));
    if ((s == SHAPE_OWN || s == SHAPE_FILL) && pick_memory(d, x, false) < 0)
        add_memory(d, ROLE_OWN);
    if ((s == SHAPE_EXPORT || s == SHAPE_DATA || s == SHAPE_REACH
        || s == SHAPE_FILL || s == SHAPE_TWO) && pick_memory(d, x, true) < 0)
        insert_import(d, ROLE_SHARED);
    switch (s) {
        case SHAPE_OWN:
            add_export(d, 2, (uint32_t)pick_memory(d, x, false));
            add_export(d, 0, pick(x, 4));
            add_data(d, x, (uint32_t)pick_memory(d, x, false));
            add_funcs(d, x, MODE_EVERY, 1 + pick(x, 2));
            break;
        case SHAPE_EXPORT:
            add_export(d, 2, (uint32_t)pick_memory(d, x, true));
            break;
        case SHAPE_DATA:
            add_data(d, x, (uint32_t)pick_memory(d, x, true));
            break;
        case SHAPE_REACH:
            add_funcs(d, x, MODE_REACH, pick(x, 3));
            break;
        case SHAPE_FILL:
            add_funcs(d, x, MODE_FILL, pick(x, 3));
            break;
        case SHAPE_TWO:
            add_export(d, 2, (uint32_t)pick_memory(d, x, true));
            if (pick(x, 2))
                add_export(d, 2, (uint32_t)pick_memory(d, x, true));
            add_data(d, x, (uint32_t)pick_memory(d, x, true));
            break;
        case SHAPE_RANDOM:
            random_parts(d, x);
            if (pick(x, 4))
                add_funcs(d, x, MODE_RANDOM, pick(x, MOST_FUNCS));
            break;
        default:
            break;
    }
}

/* ---- the bytes ---- */

typedef struct {
    model_t *d;
    uint64_t *x;
    enum mode mode;
    uint32_t callees;
    bool touched;
    bool other_touch;
    bool own_op;
    buf_t *o;
} emit_t;

static int32_t use_memory(emit_t *e, enum form f, int32_t memory)
{
    if (memory < 0)
        return (-1);
    if (on_bridge(e->d, (uint32_t)memory)) {
        e->touched = true;
        e->other_touch |= f != FORM_FC_FILL;
    } else
        e->own_op = true;
    return (memory);
}

/* The memory of a form in the mode, or -1 when the module has none. */
static int32_t memory_of(emit_t *e)
{
    if (e->mode == MODE_RANDOM)
        return (e->d->memories ? (int32_t)pick(e->x, e->d->memories) : -1);
    return (pick_memory(e->d, e->x, false));
}

static void put_memarg(emit_t *e, uint32_t memory)
{
    uint32_t align = pick(e->x, 4);

    if (memory || pick(e->x, 2)) {
        put_u32(e->o, align | 0x40);
        put_u32(e->o, memory);
    } else
        put_u32(e->o, align);
    put_u32(e->o, pick(e->x, 1000));
}

static void emit_memory_form(emit_t *e, enum form f, int32_t memory)
{
    buf_t *o = e->o;
    uint32_t at = (uint32_t)memory;
    uint32_t op;
    int32_t second;

    e->d->forms[f]++;
    switch (f) {
        case FORM_MEMARG:
            put(o, (uint8_t)(0x28 + pick(e->x, 23)));
            put_memarg(e, at);
            break;
        case FORM_MEMORY:
            put(o, (uint8_t)(0x3F + pick(e->x, 2)));
            put_u32(o, at);
            break;
        case FORM_FC_INIT:
            put(o, 0xFC);
            put_u32(o, 8);
            put_u32(o, pick(e->x, 4));
            put_u32(o, at);
            break;
        case FORM_FC_COPY:
            second = use_memory(e, f, memory_of(e));
            put(o, 0xFC);
            put_u32(o, 10);
            put_u32(o, at);
            put_u32(o, second < 0 ? at : (uint32_t)second);
            break;
        case FORM_FC_FILL:
            put(o, 0xFC);
            put_u32(o, 11);
            put_u32(o, at);
            break;
        case FORM_FD_MEMARG:
            op = pick(e->x, 14);
            put(o, 0xFD);
            put_u32(o, op < 12 ? op : 0x5C + op - 12);
            put_memarg(e, at);
            break;
        default:
            put(o, 0xFD);
            put_u32(o, 0x54 + pick(e->x, 8));
            put_memarg(e, at);
            put(o, (uint8_t)pick(e->x, 16));
            break;
    }
}

static void emit_lane(emit_t *e, uint8_t lane)
{
    e->d->forms[FORM_FD_LANE]++;
    put(e->o, 0xFD);
    put_u32(e->o, 0x15 + pick(e->x, 14));
    put(e->o, lane);
}

static void emit_none(emit_t *e)
{
    static const uint8_t OPS[] = { 0x00, 0x01, 0x05, 0x0F, 0x1A, 0x1B, 0xD1 };

    if (pick(e->x, 2))
        put(e->o, (uint8_t)(0x45 + pick(e->x, 0x80)));
    else
        put(e->o, OPS[pick(e->x, sizeof(OPS))]);
}

static void emit_plain(emit_t *e, enum form f)
{
    static const uint8_t TYPES[] = { 0x40, 0x7F, 0x7E, 0x01 };
    static const uint8_t INDEX[] = { 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26,
        0xD2 };
    static const uint32_t FC_INDEX[] = { 9, 13, 15, 16, 17 };
    buf_t *o = e->o;
    uint32_t n;

    e->d->forms[f]++;
    switch (f) {
        case FORM_BLOCK:
            put(o, (uint8_t)(0x02 + pick(e->x, 3)));
            put(o, TYPES[pick(e->x, 4)]);
            if (pick(e->x, 2))
                put(o, 0x01);
            put(o, 0x0B);
            break;
        case FORM_LABEL:
            put(o, (uint8_t)(0x0C + pick(e->x, 2)));
            put_u32(o, pick(e->x, 4));
            break;
        case FORM_LABELS:
            n = pick(e->x, 4);
            put(o, 0x0E);
            put_u32(o, n);
            for (uint32_t k = 0; k <= n; k++)
                put_u32(o, pick(e->x, 4));
            break;
        case FORM_CALL:
            put(o, 0x10);
            put_u32(o, pick(e->x, e->callees + 2));
            break;
        case FORM_CALL_INDIRECT:
            put(o, 0x11);
            put_u32(o, pick(e->x, 3));
            put_u32(o, pick(e->x, 2));
            break;
        case FORM_INDEX:
            put(o, INDEX[pick(e->x, sizeof(INDEX))]);
            put_u32(o, pick(e->x, 200));
            break;
        case FORM_I32:
            put(o, 0x41);
            put_s64(o, (int32_t)next(e->x));
            break;
        case FORM_I64:
            put(o, 0x42);
            put_s64(o, (int64_t)next(e->x));
            break;
        case FORM_F32:
        case FORM_F64:
            put(o, f == FORM_F32 ? 0x43 : 0x44);
            put_random(o, e->x, f == FORM_F32 ? 4 : 8);
            break;
        case FORM_TYPES:
            n = 1 + pick(e->x, 2);
            put(o, 0x1C);
            put_u32(o, n);
            for (uint32_t k = 0; k < n; k++)
                put(o, 0x7F);
            break;
        case FORM_REF_TYPE:
            put(o, 0xD0);
            put(o, 0x70);
            break;
        case FORM_FC_NONE:
            put(o, 0xFC);
            put_u32(o, pick(e->x, 8));
            break;
        case FORM_FC_INDEX:
            put(o, 0xFC);
            put_u32(o, FC_INDEX[pick(e->x, 5)]);
            put_u32(o, pick(e->x, 4));
            break;
        case FORM_FC_TWO:
            put(o, 0xFC);
            put_u32(o, pick(e->x, 2) ? 12 : 14);
            put_u32(o, pick(e->x, 4));
            put_u32(o, pick(e->x, 4));
            break;
        case FORM_FD_V128:
            put(o, 0xFD);
            put_u32(o, 0x0C + pick(e->x, 2));
            put_random(o, e->x, 16);
            break;
        case FORM_FD_NONE:
            n = pick(e->x, 3);
            put(o, 0xFD);
            if (n == 0)
                put_u32(o, 0x0E + pick(e->x, 7));
            else if (n == 1)
                put_u32(o, 0x23 + pick(e->x, 49));
            else
                put_u32(o, 0x5E + pick(e->x, 162));
            break;
        default:
            emit_none(e);
            break;
    }
}

static void emit_form(emit_t *e, enum form f)
{
    int32_t memory;

    if (f == FORM_FD_LANE) {
        emit_lane(e, (uint8_t)pick(e->x, 16));
        return;
    }
    if (f < FORM_MEMARG) {
        emit_plain(e, f);
        return;
    }
    memory = use_memory(e, f, memory_of(e));
    if (memory < 0)
        emit_plain(e, FORM_NONE);
    else
        emit_memory_form(e, f, memory);
}

/* A form of the kind on a memory of Bridge, when the module has one. */
static void emit_bridge(emit_t *e, enum form f)
{
    int32_t memory = use_memory(e, f, pick_memory(e->d, e->x, true));

    if (memory >= 0)
        emit_memory_form(e, f, memory);
}

static void emit_function(model_t *d, uint64_t *x, uint32_t j)
{
    emit_t e = { .d = d, .x = x, .mode = d->modes[j], .o = &bodies[j] };
    uint32_t groups = pick(x, 3);
    uint32_t n;

    e.callees = d->func_imports + (d->acc ? acc.m.defined : 0) + d->funcs;
    e.o->len = 0;
    put_u32(e.o, groups);
    for (uint32_t g = 0; g < groups; g++) {
        put_u32(e.o, 1 + pick(x, 3));
        put(e.o, (uint8_t)(0x7C + pick(x, 4)));
    }
    if (e.mode == MODE_REACH)
        emit_bridge(&e, FORM_MEMARG);
    if (e.mode == MODE_FILL)
        emit_bridge(&e, FORM_FC_FILL);
    if (e.mode == MODE_EVERY) {
        for (int f = 0; f < FORM_COUNT; f++) {
            if (f != FORM_FD_LANE)
                emit_form(&e, (enum form)f);
        }
        emit_lane(&e, 3);
    } else {
        n = pick(x, 8);
        for (uint32_t k = 0; k < n; k++)
            emit_form(&e, (enum form)pick(x, FORM_COUNT));
    }
    put(e.o, 0x0B);
    d->touches[j] = e.touched;
    d->fill_only[j] = e.touched && !e.other_touch;
    d->own_ops[j] = e.own_op;
}

static void put_import(buf_t *o, uint8_t role)
{
    static const char *const NS[] = { "bridge", "bridge", "main", "env" };
    static const char *const FIELD[] = { "shared", "private", "memory", "m" };

    put_name(o, NS[role]);
    put_name(o, FIELD[role]);
    put(o, 2);
    put(o, 0);
    put(o, 1);
}

static void put_offset(buf_t *o, uint64_t *x)
{
    uint32_t r = pick(x, 3);

    put(o, r == 0 ? 0x41 : r == 1 ? 0x42 : 0x23);
    if (r == 2)
        put_u32(o, pick(x, 4));
    else
        put_s64(o, r == 0 ? (int32_t)pick(x, 4096) : (int64_t)pick(x, 4096));
    put(o, 0x0B);
}

static void put_code(model_t *d, uint64_t *x)
{
    uint32_t count = d->acc ? acc.m.defined : 0;
    uint32_t root = d->changed >= 0 ? acc.roots[d->changed] : UINT32_MAX;

    part.len = 0;
    put_u32(&part, count + d->funcs);
    for (uint32_t b = 0; b < count; b++) {
        const uint8_t *at = acc.m.bodies[b].at;
        uint32_t len = acc.m.bodies[b].len;
        uint32_t c = d->changed >= 0 ? acc.constant_at[d->changed] : 0;

        if (b == root) {
            memcpy(changed_body, at, len);
            changed_body[c] = (uint8_t)((changed_body[c] + 1 + pick(x, 62))
                % 63);
            at = changed_body;
        }
        put_u32(&part, len);
        put_bytes(&part, at, len);
    }
    for (uint32_t j = 0; j < d->funcs; j++) {
        put_u32(&part, (uint32_t)bodies[j].len);
        put_bytes(&part, bodies[j].b, bodies[j].len);
    }
    put_section(10, &part);
}

static void put_datas(const model_t *d, uint64_t *x)
{
    part.len = 0;
    put_u32(&part, d->datas);
    for (uint32_t k = 0; k < d->datas; k++) {
        uint32_t n = pick(x, 4);

        put_u32(&part, d->data_mode[k]);
        if (d->data_mode[k] == 2)
            put_u32(&part, d->data_memory[k]);
        if (d->data_mode[k] != 1)
            put_offset(&part, x);
        put_u32(&part, n);
        put_random(&part, x, n);
    }
    put_section(11, &part);
}

static void emit_module(model_t *d, uint64_t *x)
{
    static const uint8_t HEADER[8] = { 0, 'a', 's', 'm', 1, 0, 0, 0 };
    uint32_t count = (d->acc ? acc.m.defined : 0) + d->funcs;

    for (uint32_t j = 0; j < d->funcs; j++)
        emit_function(d, x, j);
    module_buf.len = 0;
    put_bytes(&module_buf, HEADER, sizeof(HEADER));
    if (d->func_imports + d->imported) {
        part.len = 0;
        put_u32(&part, d->func_imports + d->imported);
        for (uint32_t k = 0; k < d->func_imports; k++) {
            put_name(&part, d->acc ? "bridge" : "env");
            put_name(&part, d->acc ? "fail" : "f");
            put(&part, 0);
            put_u32(&part, 0);
        }
        for (uint32_t k = 0; k < d->imported; k++)
            put_import(&part, d->roles[k]);
        put_section(2, &part);
    }
    part.len = 0;
    put_u32(&part, count);
    for (uint32_t k = 0; k < count; k++)
        put(&part, 0);
    put_section(3, &part);
    if (d->memories > d->imported) {
        part.len = 0;
        put_u32(&part, d->memories - d->imported);
        for (uint32_t k = d->imported; k < d->memories; k++) {
            put(&part, 0);
            put(&part, 1);
        }
        put_section(5, &part);
    }
    if (d->exports) {
        part.len = 0;
        put_u32(&part, d->exports);
        for (uint32_t k = 0; k < d->exports; k++) {
            char name[16];

            snprintf(name, sizeof(name), "e%u", k);
            put_name(&part, name);
            put(&part, d->export_kind[k]);
            put_u32(&part, d->export_index[k]);
        }
        put_section(7, &part);
    }
    put_code(d, x);
    if (d->datas)
        put_datas(d, x);
}

/* ---- the rule ---- */

static uint32_t data_memory(const model_t *d, uint32_t k)
{
    return (d->data_mode[k] == 2 ? d->data_memory[k] : 0);
}

/* The outcome that the rule wants, with its text in want. */
static enum reach oracle(const model_t *d, char *want, size_t room,
    int32_t *decider)
{
    const char *head = "the module is refused:";
    uint32_t count = d->acc ? acc.m.defined : 0;

    *decider = -1;
    want[0] = 0;
    if (d->memories > SCAN_MEMORIES)
        return (snprintf(want, room, "%s the check cannot read it", head),
            REACH_UNREAD);
    for (uint32_t k = 0; k < d->exports; k++) {
        if (d->export_kind[k] == 2 && on_bridge(d, d->export_index[k]))
            return (snprintf(want, room, "%s it exports the memory %u of "
                "Bridge", head, d->export_index[k]), REACH_EXPORT);
    }
    for (uint32_t k = 0; k < d->datas; k++) {
        if (d->data_mode[k] != 1 && on_bridge(d, data_memory(d, k)))
            return (snprintf(want, room, "%s its data segment %u writes a "
                "memory of Bridge", head, k), REACH_DATA);
    }
    if (d->changed >= 0)
        return (snprintf(want, room, "%s its function %u reaches a memory of "
            "Bridge outside the accessors", head,
            d->func_imports + acc.roots[d->changed]), REACH_FUNCTION);
    for (uint32_t j = 0; j < d->funcs; j++) {
        if (!d->touches[j])
            continue;
        *decider = (int32_t)j;
        return (snprintf(want, room, "%s its function %u reaches a memory of "
            "Bridge outside the accessors", head, d->func_imports + count + j),
            REACH_FUNCTION);
    }
    return (REACH_ACCEPTED);
}

static void count_reach(const model_t *d, enum reach r, int32_t decider)
{
    bool export_own = false;
    bool data_own = false;
    bool function_own = false;
    uint32_t faults = 0;

    reach[r]++;
    for (uint32_t k = 0; k < d->exports; k++) {
        if (d->export_kind[k] != 2)
            continue;
        faults += on_bridge(d, d->export_index[k]);
        export_own |= !on_bridge(d, d->export_index[k])
            && d->export_index[k] < d->memories;
    }
    for (uint32_t k = 0; k < d->datas; k++) {
        if (d->data_mode[k] == 1)
            continue;
        faults += on_bridge(d, data_memory(d, k));
        data_own |= !on_bridge(d, data_memory(d, k))
            && data_memory(d, k) < d->memories;
    }
    for (uint32_t j = 0; j < d->funcs; j++)
        function_own |= d->own_ops[j] && !d->touches[j];
    reach[REACH_EXPORT_OWN] += export_own && (r == REACH_ACCEPTED
        || r == REACH_DATA || r == REACH_FUNCTION);
    reach[REACH_DATA_OWN] += data_own && (r == REACH_ACCEPTED
        || r == REACH_FUNCTION);
    reach[REACH_FUNCTION_OWN] += function_own && r == REACH_ACCEPTED;
    reach[REACH_EXACT] += d->acc && d->changed < 0 && r == REACH_ACCEPTED;
    reach[REACH_CHANGED] += d->changed >= 0 && r == REACH_FUNCTION;
    reach[REACH_FILL] += decider >= 0 && d->fill_only[decider];
    reach[REACH_TWO] += faults >= 2 && r != REACH_UNREAD;
    for (int f = 0; f < FORM_COUNT && r == REACH_ACCEPTED; f++)
        form_reach[f] += d->forms[f];
}

static int check(unsigned long long seed, int n, enum shape s, uint64_t *x)
{
    static model_t d;
    char want[SCAN_REFUSED_WHY];
    char why[SCAN_REFUSED_WHY];
    uint32_t mutables;
    int32_t decider;
    const char *got;
    enum reach r;

    make_model(&d, x, s);
    emit_module(&d, x);
    r = oracle(&d, want, sizeof(want), &decider);
    got = scan_refused(module_buf.b, module_buf.len, why, &mutables);
    if ((r == REACH_ACCEPTED) == (got != nullptr)
        || (got && strcmp(got, want))) {
        printf("seed %llu: module %d of the shape %s: %s, and the rule wants "
            "%s\n", seed, n, SHAPE_NAMES[s], got ? got : "accepted",
            r == REACH_ACCEPTED ? "accepted" : want);
        return (1);
    }
    count_reach(&d, r, decider);
    return (0);
}

static int run_seed(unsigned long long seed)
{
    uint64_t x = seed * 0x9E3779B97F4A7C15u + 1;
    int bad = 0;

    for (int n = 0; n < SHAPE_RANDOM + RANDOM_MODULES && !bad; n++)
        bad = check(seed, n, n < SHAPE_RANDOM ? (enum shape)n : SHAPE_RANDOM,
            &x);
    return (bad);
}

static int reached(void)
{
    int missed = 0;

    printf("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        printf(" %s %u", REACH_NAMES[r], reach[r]);
    printf("\nforms:");
    for (int f = 0; f < FORM_COUNT; f++)
        printf(" %s %u", FORM_NAMES[f], form_reach[f]);
    printf("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!reach[r]) {
            printf("the seeds did not reach %s\n", REACH_NAMES[r]);
            missed = 1;
        }
    }
    for (int f = 0; f < FORM_COUNT; f++) {
        if (!form_reach[f]) {
            printf("the seeds did not reach the form %s\n", FORM_NAMES[f]);
            missed = 1;
        }
    }
    return (missed);
}

static int rule_main(int argc, char **argv)
{
    FILE *f = argc == 2 ? fopen(argv[1], "r") : nullptr;
    unsigned long long seed;
    int seeds = 0;
    int fail = 0;

    setvbuf(stdout, nullptr, _IONBF, 0);
    if (!f || !acc_open()) {
        printf("scan-reasons: no seed file, or no accessor to change in "
            "acc.wasm\n");
        if (f)
            fclose(f);
        return (1);
    }
    while (fscanf(f, "%llu", &seed) == 1) {
        fail += run_seed(seed);
        seeds++;
    }
    fclose(f);
    fail += reached();
    printf("the scan reasons: %d seeds, %d fail\n", seeds, fail);
    scan_free(&acc.m);
    return (fail ? 1 : 0);
}

int main(int argc, char **argv)
{
    return (cut_main(argc, argv, rule_main));
}

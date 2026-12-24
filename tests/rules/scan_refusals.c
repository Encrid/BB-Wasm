/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: scan_refused gives the text of its table for each fault that a seed
** puts in a valid module, with 0 mutable globals, and it accepts each valid
** module, with its count of mutable globals.
** The table of the refusals, from src/wasm_scan_check.c:
**   unread  "the module is refused: the check cannot read it";
**   code    "the module is refused: its function <n> holds code that the
**           check cannot read", n the first function whose walk reaches the
**           fault, by its calls;
**   export  "the module is refused: it exports the memory <n> of Bridge";
**   data    "the module is refused: its data segment <n> writes a memory of
**           Bridge".
** The generator makes a valid module: imports of each kind and each role,
** 0 to 6 functions with bodies of each kind of instruction, memories, globals,
** exports and data segments, and numbers of 1 to 10 bytes. An imported memory
** can have a name near a role: main.m and bridge.fail are no role. Then it puts 1
** fault in a place that the seed chooses:
**   section-cut   a section cut inside a field, its size the cut, last;
**   body-cut      the last body cut inside a field, its size the cut;
**   u32           a u32 of 2^32 more, also the opcode 12 after 0xFD of
**                 the value of a global;  eleven  a number of 11 bytes;
**   most          65537 functions;     second  a second function section;
**   count         a code count short of the functions;
**   mode          a data mode past 2;
**   offset-op     a data offset of another instruction;
**   offset-end    a data offset with no end;
**   import-kind   an import of a kind past 3;
**   export-bridge an export of a memory of Bridge;
**   data-bridge   a data segment on a memory of Bridge;
**   unknown       an opcode that the check does not know;
**   fc, fd        an opcode past 17 after 0xFC, past 255 after 0xFD;
**   role          an instruction on a memory that is not there;
**   tail          bytes after the last end of a body;
**   global-op     an instruction that is no constant in the value of a
**                 global.
** The valid kinds: valid, edge (65536 functions), export-past (an export of
** the memory 16, which is no memory of Bridge), split (the accessor module
** with each group of locals of 2 or more cut into 2 groups of 1 type), and
** chain: 65536 functions, each function from 3 calls the next one, so the
** match of function 3 holds a chain of 65532 calls on the stack of frames of
** src/wasm_scan_stack.c. The check loads it with 0 mutable globals.
** Usage: scan-refusals [chain | chain-broken] <seeds>. With a kind, the
** program makes only the chain, on the first seed. chain-broken is the false
** of chain: the last function of the chain holds an opcode that the check
** does not know, so the check refuses the module. No cut of the
** stack of frames fails by the claim: a recursion in its place overflows
** the C stack and crashes.
** The first seed also makes 1 global-op for each opcode after 0xFD but 12.
** Each seed makes 1 input of each kind, of each place of a cut, of each
** instruction of a role, and of each offset first, then inputs of a kind that
** the seed chooses. One section-cut of each seed is inside a name of an
** import that the check compares to a role: bridge, main, shared, private,
** memory. The kinds of 65536 functions run on the first seed only.
** Each kind, text, place and edge must be reached across the seeds, else the
** rule fails. Each module ends at the last byte before a page that no read
** may reach: a read past the end faults there, and the rule fails by it.
** A variant of the program with a check of the source cut out must fail.
*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <signal.h>
    #include <sys/mman.h>
#endif

#include "cut_main.h"
#include "wasm_scan.h"

constexpr size_t RULE_ROOM = 524'288;
constexpr size_t RULE_GRANULE = 65'536;
constexpr size_t RULE_FIELDS = 4'096;
constexpr uint32_t RULE_SPOTS = 4'096;
constexpr uint32_t RULE_EDGE = 65'536;
constexpr uint32_t RULE_FNS = 8;
constexpr uint32_t RULE_ROLES = 16;
constexpr uint8_t RULE_NAMED = 1;
constexpr int RULE_SUB = 1;
constexpr int RULE_WIDE = 1;
constexpr int RULE_OTHERS = 7;
constexpr int RULE_RANDOM = 48;

/* The pages of the modules: rw bytes, then 1 granule that no read may reach. */
static uint8_t *rule_pages;
static size_t rule_rw;
static volatile uint32_t rule_faults;

/* The seed and the input of the scan that runs, or no input. */
static uint64_t rule_seed_now;
static const char *volatile rule_what;

static bool rule_in_guard(uintptr_t at)
{
    return (at >= (uintptr_t)rule_pages + rule_rw
        && at < (uintptr_t)rule_pages + rule_rw + RULE_GRANULE);
}

/* Ends a scan that read past the module and then faulted outside the guard,
** with the line of its input. Without it, such a scan ends by a crash, which
** proves no claim. A fault with no read past the module before it, and each
** fault outside a scan, stays a crash. The fault comes from an access of the
** scan, so no call of the standard output is open here. */
static void rule_ran_on(void)
{
    if (!rule_faults || !rule_what)
        return;
    printf("seed %llu: %s: a read past the end of the module, and then a "
        "fault outside its guard\n", (unsigned long long)rule_seed_now,
        rule_what);
    fflush(stdout);
    _Exit(1);
}

#ifdef _WIN32

static void rule_guard(bool open)
{
    DWORD old;

    (void)VirtualProtect(rule_pages + rule_rw, RULE_GRANULE,
        open ? PAGE_READONLY : PAGE_NOACCESS, &old);
}

/* A read in the guard: count it, open the guard, and run the read again. A
** second fault in the open guard is a write, so it stays a crash. */
static LONG CALLBACK rule_caught(EXCEPTION_POINTERS *e)
{
    bool in;

    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
        return (EXCEPTION_CONTINUE_SEARCH);
    in = rule_in_guard((uintptr_t)e->ExceptionRecord->ExceptionInformation[1]);
    if (!in)
        rule_ran_on();
    if (!in || rule_faults)
        return (EXCEPTION_CONTINUE_SEARCH);
    rule_faults++;
    rule_guard(true);
    return (EXCEPTION_CONTINUE_EXECUTION);
}

static bool rule_pages_make(void)
{
    rule_rw = RULE_ROOM;
    rule_pages = VirtualAlloc(nullptr, rule_rw + RULE_GRANULE,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!rule_pages || !AddVectoredExceptionHandler(1, rule_caught))
        return (false);
    rule_guard(false);
    return (true);
}

#else

static void rule_guard(bool open)
{
    (void)mprotect(rule_pages + rule_rw, RULE_GRANULE,
        open ? PROT_READ : PROT_NONE);
}

/* A read in the guard: count it, open the guard, and run the read again. A
** second fault in the open guard is a write, so it stays a crash. */
static void rule_caught(int sig, siginfo_t *info, void *context)
{
    bool in = rule_in_guard((uintptr_t)info->si_addr);

    (void)context;
    if (!in)
        rule_ran_on();
    if (!in || rule_faults) {
        signal(sig, SIG_DFL);
        return;
    }
    rule_faults++;
    rule_guard(true);
}

static bool rule_pages_make(void)
{
    struct sigaction act = { };

    rule_rw = RULE_ROOM;
    rule_pages = mmap(nullptr, rule_rw + RULE_GRANULE, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (rule_pages == MAP_FAILED)
        return (false);
    act.sa_sigaction = rule_caught;
    act.sa_flags = SA_SIGINFO;
    sigemptyset(&act.sa_mask);
    if (sigaction(SIGSEGV, &act, nullptr) || sigaction(SIGBUS, &act, nullptr))
        return (false);
    rule_guard(false);
    return (true);
}

#endif

enum rule_kind : uint8_t {
    KIND_VALID = 0,
    KIND_SPLIT,
    KIND_EDGE,
    KIND_EXPORT_PAST,
    KIND_CHAIN,
    KIND_SECTION_CUT,
    KIND_BODY_CUT,
    KIND_U32,
    KIND_ELEVEN,
    KIND_MOST,
    KIND_SECOND,
    KIND_COUNT,
    KIND_MODE,
    KIND_OFFSET_OP,
    KIND_OFFSET_END,
    KIND_IMPORT,
    KIND_EXPORT_BRIDGE,
    KIND_DATA_BRIDGE,
    KIND_UNKNOWN,
    KIND_FC,
    KIND_FD,
    KIND_ROLE,
    KIND_TAIL,
    KIND_GLOBAL_OP,
    KIND_KINDS
};

static const char *const RULE_KIND_NAMES[KIND_KINDS] = {
    "valid", "split", "edge", "export-past", "chain", "section-cut",
    "body-cut", "u32", "eleven", "most", "second", "count", "mode",
    "offset-op", "offset-end", "import-kind", "export-bridge", "data-bridge",
    "unknown", "fc", "fd", "role", "tail", "global-op"
};

enum rule_text : uint8_t {
    TEXT_LOADS = 0,
    TEXT_UNREAD,
    TEXT_CODE,
    TEXT_EXPORT,
    TEXT_DATA,
    TEXT_COUNT
};

static const char *const RULE_TEXT_NAMES[TEXT_COUNT] = {
    "loads", "unread", "code", "export", "data"
};

enum rule_section : uint8_t {
    SEC_IMPORTS = 0,
    SEC_FUNCTIONS,
    SEC_MEMORIES,
    SEC_GLOBALS,
    SEC_EXPORTS,
    SEC_DATAS,
    SEC_CODES,
    SEC_COUNT
};

static const uint8_t RULE_SECTION_IDS[SEC_COUNT] = { 2, 3, 5, 6, 7, 11, 10 };

static const char *const RULE_SECTION_NAMES[SEC_COUNT] = {
    "imports", "functions", "memories", "globals", "exports", "datas", "codes"
};

/* The read of the check that a field takes: scan_u64, scan_byte, scan_skip. */
enum rule_field_kind : uint8_t {
    FIELD_NUMBER = 0,
    FIELD_BYTE,
    FIELD_SKIP,
    FIELD_KINDS
};

static const char *const RULE_FIELD_NAMES[FIELD_KINDS] = {
    "number", "byte", "skip"
};

/* The part of a body that a field is in: the locals, an opcode, or the
** immediates of a kind of src/wasm_scan_kinds.c. */
enum rule_label : uint8_t {
    LABEL_LOCALS = 0,
    LABEL_OP,
    LABEL_BLOCK,
    LABEL_LABEL,
    LABEL_LABELS,
    LABEL_CALL,
    LABEL_CALL_INDIRECT,
    LABEL_INDEX,
    LABEL_MEMARG,
    LABEL_MEMORY,
    LABEL_I32,
    LABEL_I64,
    LABEL_F32,
    LABEL_F64,
    LABEL_TYPES,
    LABEL_REF_TYPE,
    LABEL_PREFIX_FC,
    LABEL_PREFIX_FD,
    LABEL_INIT,
    LABEL_COPY,
    LABEL_TWO,
    LABEL_V128,
    LABEL_LANE,
    LABEL_MEMARG_LANE,
    LABEL_TARGETS,
    LABEL_COUNT
};

static const char *const RULE_LABEL_NAMES[LABEL_COUNT] = {
    "locals", "op", "block", "label", "labels", "call", "call_indirect",
    "index", "memarg", "memory", "i32", "i64", "f32", "f64", "types",
    "ref_type", "prefix_fc", "prefix_fd", "init", "copy", "two", "v128",
    "lane", "memarg_lane", "targets"
};

enum rule_role : uint8_t {
    ROLE_LOAD = 0,
    ROLE_LANE,
    ROLE_SIZE,
    ROLE_GROW,
    ROLE_FILL,
    ROLE_COPY_TO,
    ROLE_COPY_FROM,
    ROLE_INIT,
    ROLE_KINDS
};

static const char *const RULE_ROLE_NAMES[ROLE_KINDS] = {
    "load", "lane-load", "size", "grow", "fill", "copy-to", "copy-from", "init"
};

static const char *const RULE_NAME_NAMES[1] = { "role-name" };

static const char *const RULE_PLACE_NAMES[6] = {
    "u32-in-a-body", "u32-outside", "eleven-in-a-body", "eleven-outside",
    "u32-after-0xFD-in-a-global", "eleven-of-64-bits"
};

enum rule_valid : uint8_t {
    VALID_I32 = 0,
    VALID_I64,
    VALID_GLOBAL,
    VALID_TEN,
    VALID_SPLIT,
    VALID_KINDS
};

static const char *const RULE_VALID_NAMES[VALID_KINDS] = {
    "offset-i32", "offset-i64", "offset-global", "number-of-10-bytes",
    "split-group"
};

enum rule_number : uint8_t {
    NUMBER_U32 = 0,
    NUMBER_U64,
    NUMBER_S64,
    NUMBER_S32,
    NUMBER_BLOCK
};

static const uint8_t RULE_UNKNOWN[71] = {
    0x06, 0x07, 0x08, 0x09, 0x0A, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18,
    0x19, 0x1D, 0x1E, 0x1F, 0x27, 0xC5, 0xC6, 0xC7, 0xC8, 0xC9, 0xCA, 0xCB,
    0xCC, 0xCD, 0xCE, 0xCF, 0xD3, 0xD4, 0xD5, 0xD6, 0xD7, 0xD8, 0xD9, 0xDA,
    0xDB, 0xDC, 0xDD, 0xDE, 0xDF, 0xE0, 0xE1, 0xE2, 0xE3, 0xE4, 0xE5, 0xE6,
    0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF2,
    0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFE, 0xFF
};

static const uint8_t RULE_VALTYPES[7] = {
    0x7F, 0x7E, 0x7D, 0x7C, 0x7B, 0x70, 0x6F
};

static const uint8_t RULE_OFFSET_OPS[3] = { 0x41, 0x42, 0x23 };

typedef struct {
    uint32_t start;
    uint32_t end;
    uint8_t kind;
    uint8_t label;
} rule_field_t;

typedef struct {
    uint8_t *b;
    size_t len;
    size_t cap;
    rule_field_t *fields;
    size_t count;
    uint8_t label;
} rule_buf_t;

typedef struct {
    uint8_t kind;
    int32_t function;
    bool plain;
    bool sub;
} rule_spot_t;

/* An input to make: a kind, and the place of its fault, or -1 for any. */
typedef struct {
    enum rule_kind kind;
    int label;
    int section;
    int field;
    int place;
    int offset;
} rule_plan_t;

/* The shape of a module, set again for each module. */
typedef struct {
    uint32_t imported;
    uint32_t defined;
    uint32_t memories;
    uint8_t roles[RULE_ROLES];
    bool wide[RULE_ROLES];
    uint32_t mutables;
    uint32_t fault_at;
    uint32_t want;
    uint32_t dropped;
    int cut_section;
    uint32_t cut;
    uint8_t cut_kind;
    uint8_t cut_label;
    int role;
    bool calls[RULE_FNS][RULE_FNS];
    uint32_t numbers;
    int32_t function;
    uint32_t tens;
    uint32_t offsets[3];
    uint32_t splits;
    bool overflow;
} rule_shape_t;

typedef struct {
    uint64_t x;
    const rule_plan_t *plan;
    bool pad;
    bool big;
    bool counting;
    bool in_sub;
    uint32_t target;
    int32_t target_function;
    rule_shape_t s;
    rule_spot_t spots[RULE_SPOTS];
    rule_buf_t sec[SEC_COUNT];
    rule_buf_t body;
    rule_buf_t module;
    uint32_t body_at[RULE_EDGE + 2];
    uint32_t body_len[RULE_EDGE + 2];
} rule_gen_t;

static rule_gen_t rule_gen;
static uint8_t rule_room[SEC_COUNT + 2][RULE_ROOM];
static rule_field_t rule_logs[SEC_COUNT + 1][RULE_FIELDS];
static uint32_t rule_acc_mutables;

constexpr int REACH_KIND = 0;
constexpr int REACH_TEXT = REACH_KIND + KIND_KINDS;
constexpr int REACH_LABEL = REACH_TEXT + TEXT_COUNT;
constexpr int REACH_SECTION = REACH_LABEL + LABEL_COUNT;
constexpr int REACH_FIELD = REACH_SECTION + SEC_COUNT;
constexpr int REACH_ROLE = REACH_FIELD + FIELD_KINDS;
constexpr int REACH_PLACE = REACH_ROLE + ROLE_KINDS;
constexpr int REACH_VALID = REACH_PLACE + 6;
constexpr int REACH_NAME = REACH_VALID + VALID_KINDS;
constexpr int REACH_COUNT = REACH_NAME + 1;

static uint32_t rule_reach[REACH_COUNT];

static uint64_t rule_next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static uint32_t pick(rule_gen_t *g, uint32_t n)
{
    return (n ? (uint32_t)(rule_next(&g->x) % n) : 0);
}

/* A value of 1 to 40 bits. */
static uint64_t some(rule_gen_t *g)
{
    uint32_t bits = 1 + pick(g, 40);

    return (rule_next(&g->x) >> (64 - bits));
}

static uint64_t signed_some(rule_gen_t *g)
{
    uint64_t v = some(g);

    return (pick(g, 2) ? v : (uint64_t)0 - v);
}

static void put(rule_gen_t *g, rule_buf_t *o, const void *p, size_t n,
    uint8_t kind)
{
    if (o->len + n > o->cap) {
        g->s.overflow = true;
        return;
    }
    if (o->fields && n && o->count < RULE_FIELDS)
        o->fields[o->count++] = (rule_field_t){ (uint32_t)o->len,
            (uint32_t)(o->len + n), kind, o->label };
    if (n)
        memcpy(o->b + o->len, p, n);
    o->len += n;
}

static void put_byte(rule_gen_t *g, rule_buf_t *o, uint8_t byte)
{
    put(g, o, &byte, 1, FIELD_BYTE);
}

static void put_op(rule_gen_t *g, rule_buf_t *o, uint8_t op)
{
    o->label = LABEL_OP;
    put_byte(g, o, op);
}

static void put_raw(rule_gen_t *g, rule_buf_t *o, size_t n)
{
    uint8_t bytes[16];

    for (size_t i = 0; i < n; i++)
        bytes[i] = (uint8_t)rule_next(&g->x);
    put(g, o, bytes, n, FIELD_SKIP);
}

static uint64_t shift7(uint64_t v, bool neg)
{
    return ((v >> 7) | (neg ? ~(UINT64_MAX >> 7) : 0));
}

static bool leb_done(uint64_t v, uint8_t low, bool sign)
{
    if (!sign)
        return (v == 0);
    return ((v == 0 && !(low & 0x40)) || (v == UINT64_MAX && (low & 0x40)));
}

/* The count of bytes of the shortest LEB128 of v. */
static size_t leb_least(uint64_t v, bool sign)
{
    bool neg = sign && (v >> 63);
    uint8_t low = v & 0x7F;
    size_t n = 1;

    v = shift7(v, neg);
    while (!leb_done(v, low, sign)) {
        low = v & 0x7F;
        v = shift7(v, neg);
        n++;
    }
    return (n);
}

/* The LEB128 of v in len bytes, len at least the shortest. */
static size_t leb_put(uint8_t *at, uint64_t v, bool sign, size_t len)
{
    bool neg = sign && (v >> 63);

    for (size_t i = 0; i + 1 < len; i++) {
        at[i] = (uint8_t)((v & 0x7F) | 0x80);
        v = shift7(v, neg);
    }
    at[len - 1] = (uint8_t)(v & 0x7F);
    return (len);
}

static void put_leb(rule_gen_t *g, rule_buf_t *o, uint64_t v)
{
    uint8_t at[12];

    put(g, o, at, leb_put(at, v, false, leb_least(v, false)), FIELD_NUMBER);
}

/* The most bytes of a number of the kind. A negative block type names a type
** of 1 byte, so it takes no pad. */
static size_t leb_most(uint64_t v, enum rule_number nk)
{
    if (nk == NUMBER_U64 || nk == NUMBER_S64)
        return (10);
    return (nk == NUMBER_BLOCK && v >> 63 ? 1 : 5);
}

/*
** A number of the module. The seed pads some numbers up to the most bytes of
** their kind. The number of the fault of a kind u32 or eleven gets 2^32 more,
** or 11 bytes.
*/
static void put_num(rule_gen_t *g, rule_buf_t *o, uint64_t v,
    enum rule_number nk)
{
    uint8_t at[12];
    bool sign = nk >= NUMBER_S64;
    size_t len = leb_least(v, sign);
    size_t most = leb_most(v, nk);
    uint32_t n = g->s.numbers++;

    if (g->pad && rule_next(&g->x) % 8 == 0)
        len = rule_next(&g->x) % 2 ? most
            : len + rule_next(&g->x) % (most + 1 - len);
    if (g->counting && n < RULE_SPOTS)
        g->spots[n] = (rule_spot_t){ (uint8_t)nk, g->s.function,
            !sign || !(v >> 63), g->in_sub };
    if (n == g->target && g->plan->kind == KIND_U32) {
        v += (uint64_t)1 << 32;
        sign = false;
        len = leb_least(v, false);
    } else if (n == g->target)
        len = 11;
    else
        g->s.tens += len == 10;
    put(g, o, at, leb_put(at, v, sign, len), FIELD_NUMBER);
}

static void put_name(rule_gen_t *g, rule_buf_t *o, const char *text)
{
    size_t n = strlen(text);

    put_num(g, o, n, NUMBER_U32);
    put(g, o, text, n, FIELD_SKIP);
}

static bool rule_bridge(const rule_gen_t *g, uint32_t i)
{
    return (i < g->s.memories && (g->s.roles[i] == SCAN_SHARED
        || g->s.roles[i] == SCAN_PRIVATE));
}

/* A memory of the module that is not of Bridge, or -1. */
static int32_t own_memory(rule_gen_t *g)
{
    uint32_t list[RULE_ROLES];
    uint32_t n = 0;

    for (uint32_t i = 0; i < g->s.memories; i++)
        if (!rule_bridge(g, i))
            list[n++] = i;
    return (n ? (int32_t)list[pick(g, n)] : -1);
}

static int32_t bridge_memory(rule_gen_t *g)
{
    uint32_t list[RULE_ROLES];
    uint32_t n = 0;

    for (uint32_t i = 0; i < g->s.memories; i++)
        if (rule_bridge(g, i))
            list[n++] = i;
    return (n ? (int32_t)list[pick(g, n)] : -1);
}

/* A memory past the memories of the module, and inside the 16 roles. */
static uint32_t past_memory(rule_gen_t *g)
{
    return (g->s.memories + pick(g, RULE_ROLES - g->s.memories));
}

static bool plan_body(const rule_plan_t *p)
{
    return (p->kind == KIND_BODY_CUT || p->kind == KIND_UNKNOWN
        || p->kind == KIND_FC || p->kind == KIND_FD || p->kind == KIND_ROLE
        || p->kind == KIND_TAIL);
}

static bool label_memory(int label)
{
    return (label == LABEL_MEMARG || label == LABEL_MEMORY
        || label == LABEL_INIT || label == LABEL_COPY
        || label == LABEL_MEMARG_LANE);
}

static bool plan_bridge(const rule_plan_t *p)
{
    return (p->kind == KIND_EXPORT_BRIDGE || p->kind == KIND_DATA_BRIDGE);
}

/* A u32 fault in the opcode after 0xFD of the value of a global. */
static bool plan_sub(const rule_plan_t *p)
{
    return (p->kind == KIND_U32 && p->label == RULE_SUB);
}

/* A number of 11 bytes that no rule of 32 bits refuses too. */
static bool plan_wide(const rule_plan_t *p)
{
    return (p->kind == KIND_ELEVEN && p->label == RULE_WIDE);
}

/* A cut inside a name of an import that the check compares to a role. */
static bool plan_named(const rule_plan_t *p)
{
    return (p->kind == KIND_SECTION_CUT && p->label == RULE_NAMED);
}

/* A size or an offset: of 64 bits on a memory of 64 bits, else of 32. */
static void put_size(rule_gen_t *g, rule_buf_t *o, bool wide)
{
    uint64_t v = some(g);

    put_num(g, o, wide ? v : (uint32_t)v, wide ? NUMBER_U64 : NUMBER_U32);
}

/* Limits, and whether they are of 64 bits: the flag 4. */
static bool put_limits(rule_gen_t *g, rule_buf_t *o)
{
    uint8_t flags = (uint8_t)pick(g, 6);
    bool wide = flags & 4;

    put_byte(g, o, flags);
    put_size(g, o, wide);
    if (flags & 1)
        put_size(g, o, wide);
    return (wide);
}

/* The value of an i32.const, or of an i64.const. */
static void put_const(rule_gen_t *g, rule_buf_t *o, bool narrow)
{
    uint64_t v = signed_some(g);

    put_num(g, o, narrow ? (uint64_t)(int64_t)(int32_t)(uint32_t)v : v,
        narrow ? NUMBER_S32 : NUMBER_S64);
}

/*
** An import: 0 a function, 1 a table, 2 a memory of a role that the seed
** chooses, 3 a global, 4 a memory of Bridge, 5 a kind past 3.
*/
static void emit_import(rule_gen_t *g, rule_buf_t *o, uint8_t kind)
{
    static const char *const MODULES[6] = { "env", "bridge", "bridge", "main",
        "main", "bridge" };
    static const char *const FIELDS[6] = { "m", "shared", "private", "memory",
        "m", "fail" };
    uint8_t role = kind == 4 ? (uint8_t)(1 + pick(g, 2)) : (uint8_t)pick(g, 6);
    uint8_t two[2] = { 0x7F, (uint8_t)pick(g, 2) };
    bool memory = kind == 2 || kind == 4;

    o->label = memory && role ? RULE_NAMED : 0;
    put_name(g, o, memory ? MODULES[role] : "env");
    put_name(g, o, memory ? FIELDS[role] : "f");
    o->label = 0;
    if (kind == 5) {
        put_byte(g, o, (uint8_t)(4 + pick(g, 252)));
        return;
    }
    put_byte(g, o, memory ? 2 : kind);
    if (kind == 0) {
        put_num(g, o, pick(g, 2), NUMBER_U32);
        g->s.imported++;
    } else if (kind == 1) {
        put_byte(g, o, 0x70);
        (void)put_limits(g, o);
    } else if (kind == 3)
        put(g, o, two, 2, FIELD_SKIP);
    else {
        g->s.wide[g->s.memories] = put_limits(g, o);
        g->s.roles[g->s.memories++] = role > SCAN_OWN ? SCAN_OTHER : role;
    }
}

static void insert(uint8_t *list, uint32_t *count, uint32_t at, uint8_t item)
{
    memmove(list + at + 1, list + at, *count - at);
    list[at] = item;
    (*count)++;
}

static void gen_imports(rule_gen_t *g, bool nonempty)
{
    rule_buf_t *o = &g->sec[SEC_IMPORTS];
    uint8_t kinds[8];
    uint32_t count = pick(g, 5) + nonempty;
    bool bridge = plan_bridge(g->plan) || plan_named(g->plan);
    uint32_t most = bridge ? 1 : 2;
    uint32_t memories = 0;

    for (uint32_t i = 0; i < count; i++) {
        kinds[i] = (uint8_t)pick(g, 4);
        if (kinds[i] == 2 && memories == most)
            kinds[i] = 0;
        memories += kinds[i] == 2;
    }
    if (bridge)
        insert(kinds, &count, pick(g, count + 1), 4);
    if (g->plan->kind == KIND_IMPORT)
        insert(kinds, &count, pick(g, count + 1), 5);
    put_num(g, o, count, NUMBER_U32);
    for (uint32_t i = 0; i < count; i++)
        emit_import(g, o, kinds[i]);
}

static void gen_functions(rule_gen_t *g, bool nonempty)
{
    rule_buf_t *o = &g->sec[SEC_FUNCTIONS];
    uint32_t count = pick(g, RULE_FNS - 1);

    if (g->big)
        count = g->plan->kind == KIND_MOST ? RULE_EDGE + 1 : RULE_EDGE;
    if (!count && nonempty)
        count = 1;
    g->s.defined = count;
    put_num(g, o, count, NUMBER_U32);
    for (uint32_t i = 0; i < count; i++)
        put_num(g, o, g->big ? 0 : pick(g, 2), NUMBER_U32);
}

/* The memories of the module: past the imports, 0 to 2, and 1 to 2 in all
** for an export of the memory 16. */
static void gen_memories(rule_gen_t *g, bool nonempty, bool memory)
{
    rule_buf_t *o = &g->sec[SEC_MEMORIES];
    uint32_t count = pick(g, 3);

    if (g->plan->kind == KIND_EXPORT_PAST)
        count = g->s.memories ? (g->s.memories == 1 ? pick(g, 2) : 0)
            : 1 + pick(g, 2);
    if (!count && (nonempty || (memory && own_memory(g) < 0)))
        count = 1;
    put_num(g, o, count, NUMBER_U32);
    for (uint32_t i = 0; i < count; i++) {
        g->s.wide[g->s.memories] = put_limits(g, o);
        g->s.roles[g->s.memories++] = SCAN_OWN;
    }
}

/* An instruction that is no constant: below, between and past the math, and
** one of the 255 after 0xFD that are not v128.const, which is 12. The plan can
** give that one, as its place less 1. */
static void put_other(rule_gen_t *g, rule_buf_t *o)
{
    static const uint8_t OTHERS[RULE_OTHERS] = { 0x20, 0x69, 0x6D, 0x7B, 0x7F,
        0xFC, 0xFD };
    uint32_t k = g->plan->field >= 0 ? (uint32_t)g->plan->field
        : pick(g, RULE_OTHERS);

    put_byte(g, o, OTHERS[k]);
    if (OTHERS[k] == 0xFD) {
        put_num(g, o, g->plan->place ? (uint32_t)g->plan->place - 1
            : (13 + pick(g, 255)) % 256, NUMBER_U32);
        put_raw(g, o, 16);
    }
    put_byte(g, o, 0x0B);
}

static void put_init(rule_gen_t *g, rule_buf_t *o)
{
    static const uint8_t MATH[6] = { 0x6A, 0x6B, 0x6C, 0x7C, 0x7D, 0x7E };
    uint32_t k = pick(g, 9);

    if (plan_sub(g->plan))
        k = 8;
    if (plan_wide(g->plan)) {
        put_byte(g, o, 0x42);
        put_num(g, o, signed_some(g) & INT64_MAX, NUMBER_S64);
        put_byte(g, o, 0x0B);
        return;
    }
    if (k < 4)
        put_byte(g, o, (uint8_t)(0x41 + k));
    if (k < 2)
        put_const(g, o, k == 0);
    else if (k < 4)
        put_raw(g, o, k == 2 ? 4 : 8);
    else if (k == 4 || k == 6) {
        put_byte(g, o, k == 4 ? 0x23 : 0xD2);
        put_num(g, o, pick(g, 4), NUMBER_U32);
    } else if (k == 5) {
        put_byte(g, o, 0xD0);
        put_byte(g, o, 0x70);
    } else if (k == 7) {
        put_byte(g, o, 0x41);
        put_const(g, o, true);
        put_byte(g, o, 0x41);
        put_const(g, o, true);
        put_byte(g, o, MATH[pick(g, 6)]);
    } else {
        put_byte(g, o, 0xFD);
        g->in_sub = true;
        put_num(g, o, 12, NUMBER_U32);
        g->in_sub = false;
        put_raw(g, o, 16);
    }
    put_byte(g, o, 0x0B);
}

static void gen_globals(rule_gen_t *g, bool nonempty)
{
    rule_buf_t *o = &g->sec[SEC_GLOBALS];
    bool other = g->plan->kind == KIND_GLOBAL_OP;
    uint32_t count = pick(g, 4) + (nonempty || other || plan_sub(g->plan)
        || plan_wide(g->plan));
    uint32_t at = other ? pick(g, count) : count;

    put_num(g, o, count, NUMBER_U32);
    for (uint32_t i = 0; i < count; i++) {
        uint8_t mut = (uint8_t)pick(g, 2);

        put_byte(g, o, RULE_VALTYPES[pick(g, 7)]);
        put_byte(g, o, mut);
        g->s.mutables += mut;
        if (i == at)
            put_other(g, o);
        else
            put_init(g, o);
    }
}

static void put_export(rule_gen_t *g, rule_buf_t *o, uint8_t kind,
    uint32_t index)
{
    char name[5] = { };
    uint32_t n = 1 + pick(g, 4);

    for (uint32_t i = 0; i < n; i++)
        name[i] = (char)('a' + pick(g, 26));
    put_name(g, o, name);
    put_byte(g, o, kind);
    put_num(g, o, index, NUMBER_U32);
}

static void gen_exports(rule_gen_t *g, bool nonempty)
{
    rule_buf_t *o = &g->sec[SEC_EXPORTS];
    bool forced = g->plan->kind == KIND_EXPORT_BRIDGE
        || g->plan->kind == KIND_EXPORT_PAST;
    uint32_t count = pick(g, 4) + (nonempty || forced);
    uint32_t at = forced ? pick(g, count) : UINT32_MAX;

    put_num(g, o, count, NUMBER_U32);
    for (uint32_t i = 0; i < count; i++) {
        uint8_t kind = (uint8_t)pick(g, 4);
        int32_t memory = own_memory(g);

        if (i == at && g->plan->kind == KIND_EXPORT_PAST)
            g->s.want = 16;
        else if (i == at)
            g->s.want = (uint32_t)bridge_memory(g);
        if (i == at)
            put_export(g, o, 2, g->s.want);
        else if (kind == 2 && memory >= 0)
            put_export(g, o, 2, (uint32_t)memory);
        else
            put_export(g, o, kind == 2 ? 3 : kind,
                kind ? pick(g, 3) : pick(g, g->s.imported + g->s.defined));
    }
}

/* A data offset: the operation of the seed, or of the plan, then its end,
** or another byte for the fault of the kind offset-end. */
static void put_offset(rule_gen_t *g, rule_buf_t *o, bool fault)
{
    uint32_t op = g->plan->offset >= 0 ? (uint32_t)g->plan->offset
        : pick(g, 3);

    put_byte(g, o, RULE_OFFSET_OPS[op]);
    if (op == 2)
        put_num(g, o, pick(g, 4), NUMBER_U32);
    else
        put_const(g, o, op == 0);
    g->s.offsets[op]++;
    if (fault && g->plan->kind == KIND_OFFSET_END)
        put_byte(g, o, (uint8_t)(0x0C + pick(g, 255)));
    else
        put_byte(g, o, 0x0B);
}

/* The mode and the memory of a data segment, then its offset. */
static void put_target(rule_gen_t *g, rule_buf_t *o, int32_t memory,
    bool fault)
{
    uint8_t op;

    if (memory == 0 && pick(g, 2))
        put_num(g, o, 0, NUMBER_U32);
    else {
        put_num(g, o, 2, NUMBER_U32);
        put_num(g, o, memory >= 0 ? (uint32_t)memory : past_memory(g),
            NUMBER_U32);
    }
    if (!fault || g->plan->kind != KIND_OFFSET_OP) {
        put_offset(g, o, fault);
        return;
    }
    do
        op = (uint8_t)pick(g, 256);
    while (op == 0x41 || op == 0x42 || op == 0x23);
    put_byte(g, o, op);
    put_byte(g, o, 0x0B);
}

static void put_data(rule_gen_t *g, rule_buf_t *o, bool fault, bool first)
{
    enum rule_kind k = g->plan->kind;
    uint32_t size = pick(g, 5);
    uint32_t mode = pick(g, 3);

    if (fault && k == KIND_MODE)
        put_num(g, o, 3 + rule_next(&g->x) % (UINT32_MAX - 2), NUMBER_U32);
    else if (fault && k == KIND_DATA_BRIDGE)
        put_target(g, o, bridge_memory(g), false);
    else if (fault || (first && g->plan->offset >= 0) || mode == 2)
        put_target(g, o, own_memory(g), fault);
    else if (mode == 0 && !rule_bridge(g, 0)) {
        put_num(g, o, 0, NUMBER_U32);
        put_offset(g, o, false);
    } else
        put_num(g, o, 1, NUMBER_U32);
    put_num(g, o, size, NUMBER_U32);
    put_raw(g, o, size);
}

static void gen_datas(rule_gen_t *g, bool nonempty)
{
    rule_buf_t *o = &g->sec[SEC_DATAS];
    enum rule_kind k = g->plan->kind;
    bool forced = k == KIND_MODE || k == KIND_OFFSET_OP
        || k == KIND_OFFSET_END || k == KIND_DATA_BRIDGE;
    uint32_t count = pick(g, 4)
        + (nonempty || forced || g->plan->offset >= 0);
    uint32_t at = forced ? pick(g, count) : UINT32_MAX;

    if (forced)
        g->s.want = at;
    put_num(g, o, count, NUMBER_U32);
    for (uint32_t i = 0; i < count; i++)
        put_data(g, o, i == at, i == 0);
}

/* The memory immediates of a load: the flag 0x40 and the memory, if the
** memory is not 0 or the seed says so, then the offset. */
static void put_memarg(rule_gen_t *g, rule_buf_t *o, uint32_t memory)
{
    uint32_t align = pick(g, 4);
    bool named = memory != 0 || pick(g, 2);

    put_num(g, o, align | (named ? 0x40 : 0), NUMBER_U32);
    if (named)
        put_num(g, o, memory, NUMBER_U32);
    put_size(g, o, memory < g->s.memories && g->s.wide[memory]);
}

static void put_sub(rule_gen_t *g, rule_buf_t *o, uint8_t prefix,
    uint32_t sub)
{
    put_op(g, o, prefix);
    o->label = prefix == 0xFC ? LABEL_PREFIX_FC : LABEL_PREFIX_FD;
    put_num(g, o, sub, NUMBER_U32);
}

static void put_index(rule_gen_t *g, rule_buf_t *o, uint8_t label,
    uint32_t count)
{
    o->label = label;
    for (uint32_t i = 0; i < count; i++)
        put_num(g, o, pick(g, 4), NUMBER_U32);
}

/* An instruction after 0xFC, with its immediates. An instruction on a memory
** needs a memory of the module that is not of Bridge. */
static void emit_fc(rule_gen_t *g, rule_buf_t *o, int32_t memory,
    uint32_t sub)
{
    if (memory < 0 && (sub == 8 || sub == 10 || sub == 11))
        sub = 9;
    put_sub(g, o, 0xFC, sub);
    if (sub == 8) {
        put_index(g, o, LABEL_INIT, 1);
        put_num(g, o, (uint32_t)memory, NUMBER_U32);
    } else if (sub == 10) {
        o->label = LABEL_COPY;
        put_num(g, o, (uint32_t)memory, NUMBER_U32);
        put_num(g, o, (uint32_t)own_memory(g), NUMBER_U32);
    } else if (sub == 11) {
        o->label = LABEL_MEMORY;
        put_num(g, o, (uint32_t)memory, NUMBER_U32);
    } else if (sub == 12 || sub == 14)
        put_index(g, o, LABEL_TWO, 2);
    else if (sub >= 9)
        put_index(g, o, LABEL_INDEX, 1);
}

/* An instruction after 0xFD of no immediate, of a lane, or of 16 bytes. */
static void emit_fd(rule_gen_t *g, rule_buf_t *o, int label)
{
    uint32_t r = pick(g, 3);

    if (label == LABEL_V128) {
        put_sub(g, o, 0xFD, 0x0C + pick(g, 2));
        o->label = LABEL_V128;
        put_raw(g, o, 16);
    } else if (label == LABEL_LANE) {
        put_sub(g, o, 0xFD, 0x15 + pick(g, 14));
        o->label = LABEL_LANE;
        put_raw(g, o, 1);
    } else if (r == 0)
        put_sub(g, o, 0xFD, 0x0E + pick(g, 7));
    else
        put_sub(g, o, 0xFD, r == 1 ? 0x23 + pick(g, 0x31) : 0x5E + pick(g, 0xA2));
}

/* A load, as a plain opcode, after 0xFD, or as a load of a lane. */
static void emit_load(rule_gen_t *g, rule_buf_t *o, int label,
    uint32_t memory)
{
    static const uint8_t FD_LOADS[14] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 0x5C, 0x5D
    };

    if (label == LABEL_MEMARG_LANE)
        put_sub(g, o, 0xFD, 0x54 + pick(g, 8));
    else if (pick(g, 2))
        put_sub(g, o, 0xFD, FD_LOADS[pick(g, 14)]);
    else
        put_op(g, o, (uint8_t)(0x28 + pick(g, 23)));
    o->label = (uint8_t)label;
    put_memarg(g, o, memory);
    if (label == LABEL_MEMARG_LANE)
        put_raw(g, o, 1);
}

static void emit_none(rule_gen_t *g, rule_buf_t *o)
{
    static const uint8_t NONE[6] = { 0x00, 0x01, 0x0F, 0x1A, 0x1B, 0xD1 };

    if (pick(g, 2))
        put_op(g, o, NONE[pick(g, 6)]);
    else
        put_op(g, o, (uint8_t)(0x45 + pick(g, 0x80)));
}

static void emit_call(rule_gen_t *g, rule_buf_t *o, uint32_t f)
{
    uint32_t to = pick(g, g->s.imported + g->s.defined);

    put_op(g, o, 0x10);
    o->label = LABEL_CALL;
    put_num(g, o, to, NUMBER_U32);
    if (to >= g->s.imported)
        g->s.calls[f][to - g->s.imported] = true;
}

static void emit_number(rule_gen_t *g, rule_buf_t *o, int label)
{
    static const uint8_t OPS[4] = { 0x41, 0x42, 0x43, 0x44 };

    put_op(g, o, OPS[label - LABEL_I32]);
    o->label = (uint8_t)label;
    if (label <= LABEL_I64)
        put_const(g, o, label == LABEL_I32);
    else
        put_raw(g, o, label == LABEL_F32 ? 4 : 8);
}

/* A block, a branch, a table of branches, or 1 immediate of 1 byte. */
static uint32_t emit_flow(rule_gen_t *g, rule_buf_t *o, int label)
{
    static const uint8_t INDEX[8] = {
        0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0xD2
    };
    uint32_t count = pick(g, 3);

    if (label == LABEL_BLOCK) {
        put_op(g, o, (uint8_t)(0x02 + pick(g, 3)));
        o->label = LABEL_BLOCK;
        put_num(g, o, pick(g, 2) ? (uint64_t)0 - (1 + pick(g, 5))
            : (pick(g, 2) ? (uint64_t)0 - 64 : pick(g, 4)), NUMBER_BLOCK);
        return (1);
    }
    if (label == LABEL_LABEL) {
        put_op(g, o, (uint8_t)(0x0C + pick(g, 2)));
        put_index(g, o, LABEL_LABEL, 1);
    } else if (label == LABEL_LABELS) {
        put_op(g, o, 0x0E);
        o->label = LABEL_LABELS;
        put_num(g, o, count, NUMBER_U32);
        put_index(g, o, LABEL_LABELS, count + 1);
    } else if (label == LABEL_TARGETS) {
        put_op(g, o, 0x0E);
        o->label = LABEL_LABELS;
        put_num(g, o, count + 2, NUMBER_U32);
        put_index(g, o, LABEL_TARGETS, count + 1);
        put_index(g, o, LABEL_LABELS, 2);
    } else if (label == LABEL_CALL_INDIRECT) {
        put_op(g, o, 0x11);
        put_index(g, o, LABEL_CALL_INDIRECT, 2);
    } else if (label == LABEL_INDEX) {
        put_op(g, o, INDEX[pick(g, 8)]);
        put_index(g, o, LABEL_INDEX, 1);
    } else if (label == LABEL_TYPES) {
        put_op(g, o, 0x1C);
        o->label = LABEL_TYPES;
        put_num(g, o, 1 + count % 2, NUMBER_U32);
        put_raw(g, o, 1 + count % 2);
    } else {
        put_op(g, o, 0xD0);
        o->label = LABEL_REF_TYPE;
        put_raw(g, o, 1);
    }
    return (0);
}

/* An instruction with a field of the label, on a memory that is not of
** Bridge: 1 if it opens a block. */
static uint32_t emit_label(rule_gen_t *g, rule_buf_t *o, uint32_t f,
    int label)
{
    int32_t memory = own_memory(g);

    if (label_memory(label) && memory < 0)
        label = LABEL_OP;
    if (label == LABEL_LOCALS || label == LABEL_OP)
        emit_none(g, o);
    else if (label == LABEL_CALL)
        emit_call(g, o, f);
    else if (label == LABEL_MEMARG || label == LABEL_MEMARG_LANE)
        emit_load(g, o, label, (uint32_t)memory);
    else if (label == LABEL_MEMORY) {
        put_op(g, o, (uint8_t)(0x3F + pick(g, 2)));
        o->label = LABEL_MEMORY;
        put_num(g, o, (uint32_t)memory, NUMBER_U32);
    } else if (label >= LABEL_I32 && label <= LABEL_F64)
        emit_number(g, o, label);
    else if (label == LABEL_PREFIX_FC)
        emit_fc(g, o, memory, pick(g, 18));
    else if (label == LABEL_INIT || label == LABEL_COPY)
        emit_fc(g, o, memory, label == LABEL_INIT ? 8 : 10);
    else if (label == LABEL_TWO)
        emit_fc(g, o, memory, pick(g, 2) ? 12 : 14);
    else if (label == LABEL_PREFIX_FD || label == LABEL_V128
        || label == LABEL_LANE)
        emit_fd(g, o, label);
    else
        return (emit_flow(g, o, label));
    return (0);
}

/* An instruction on a memory past the memories of the module. The other
** memory of a copy is a memory that is not of Bridge, or also past them. */
static void emit_role(rule_gen_t *g, rule_buf_t *o, int which)
{
    uint32_t bad = past_memory(g);
    int32_t own = own_memory(g);
    uint32_t good = own >= 0 ? (uint32_t)own : past_memory(g);

    g->s.role = which;
    if (which == ROLE_LOAD || which == ROLE_LANE) {
        if (which == ROLE_LANE)
            put_sub(g, o, 0xFD, 0x54 + pick(g, 8));
        else
            put_op(g, o, (uint8_t)(0x28 + pick(g, 23)));
        o->label = which == ROLE_LANE ? LABEL_MEMARG_LANE : LABEL_MEMARG;
        if (which == ROLE_LOAD && !g->s.memories && pick(g, 2))
            put_num(g, o, pick(g, 4), NUMBER_U32);
        else {
            put_num(g, o, pick(g, 4) | 0x40, NUMBER_U32);
            put_num(g, o, bad, NUMBER_U32);
        }
        put_size(g, o, false);
        if (which == ROLE_LANE)
            put_raw(g, o, 1);
    } else if (which == ROLE_SIZE || which == ROLE_GROW) {
        put_op(g, o, which == ROLE_SIZE ? 0x3F : 0x40);
        o->label = LABEL_MEMORY;
        put_num(g, o, bad, NUMBER_U32);
    } else if (which == ROLE_FILL) {
        put_sub(g, o, 0xFC, 11);
        o->label = LABEL_MEMORY;
        put_num(g, o, bad, NUMBER_U32);
    } else if (which == ROLE_INIT) {
        put_sub(g, o, 0xFC, 8);
        put_index(g, o, LABEL_INIT, 1);
        put_num(g, o, bad, NUMBER_U32);
    } else {
        put_sub(g, o, 0xFC, 10);
        o->label = LABEL_COPY;
        put_num(g, o, which == ROLE_COPY_TO ? bad : good, NUMBER_U32);
        put_num(g, o, which == ROLE_COPY_TO ? good : bad, NUMBER_U32);
    }
}

/* The instruction of the fault of the plan, at the place of the seed. */
static uint32_t emit_fault(rule_gen_t *g, rule_buf_t *o, uint32_t f)
{
    const rule_plan_t *p = g->plan;

    if (p->kind == KIND_BODY_CUT)
        return (emit_label(g, o, f, p->label < 0 ? LABEL_OP : p->label));
    if (p->kind == KIND_UNKNOWN)
        put_op(g, o, RULE_UNKNOWN[pick(g, 71)]);
    else if (p->kind == KIND_FC)
        put_sub(g, o, 0xFC,
            (uint32_t)(18 + rule_next(&g->x) % (UINT32_MAX - 17)));
    else if (p->kind == KIND_FD)
        put_sub(g, o, 0xFD,
            (uint32_t)(256 + rule_next(&g->x) % (UINT32_MAX - 255)));
    else if (p->kind == KIND_ROLE)
        emit_role(g, o, p->label < 0 ? (int)pick(g, ROLE_KINDS) : p->label);
    return (0);
}

static void emit_locals(rule_gen_t *g, rule_buf_t *o)
{
    uint32_t groups = pick(g, 4);

    o->label = LABEL_LOCALS;
    put_num(g, o, groups, NUMBER_U32);
    for (uint32_t i = 0; i < groups; i++) {
        put_num(g, o, pick(g, 4), NUMBER_U32);
        put_byte(g, o, RULE_VALTYPES[pick(g, 7)]);
    }
}

/* A body: its locals, 0 to 7 instructions, the fault of the plan at a place
** of the seed, an end for each open block, and the last end. */
static void emit_body(rule_gen_t *g, rule_buf_t *o, uint32_t f)
{
    bool forced = plan_body(g->plan) && f == g->s.fault_at;
    uint32_t n = pick(g, 8);
    uint32_t at = pick(g, n + 1);
    uint32_t depth = 0;

    emit_locals(g, o);
    for (uint32_t i = 0; i <= n; i++) {
        if (forced && i == at)
            depth += emit_fault(g, o, f);
        if (i < n && depth && !pick(g, 6)) {
            put_op(g, o, 0x0B);
            depth--;
        } else if (i < n)
            depth += emit_label(g, o, f, (int)(1 + pick(g, LABEL_COUNT - 1)));
    }
    for (; depth; depth--)
        put_op(g, o, 0x0B);
    put_op(g, o, 0x0B);
    if (forced && g->plan->kind == KIND_TAIL)
        put_raw(g, o, 1 + pick(g, 3));
}

/* The bodies, 1 after the other. The log keeps the fields of the last. */
static void gen_bodies(rule_gen_t *g)
{
    rule_buf_t *o = &g->body;

    for (uint32_t f = 0; f < g->s.defined; f++) {
        g->s.function = (int32_t)f;
        o->count = 0;
        g->body_at[f] = (uint32_t)o->len;
        if (g->big) {
            o->label = LABEL_LOCALS;
            put_num(g, o, 0, NUMBER_U32);
            put_op(g, o, 0x0B);
        } else
            emit_body(g, o, f);
        g->body_len[f] = (uint32_t)(o->len - g->body_at[f]);
    }
    g->s.function = -1;
}

static void gen_codes(rule_gen_t *g)
{
    rule_buf_t *o = &g->sec[SEC_CODES];
    uint32_t count = g->s.defined - g->s.dropped;

    put_num(g, o, count, NUMBER_U32);
    for (uint32_t f = 0; f < count; f++) {
        uint32_t len = g->body_len[f];

        if (g->plan->kind == KIND_BODY_CUT && f + 1 == g->s.defined)
            len = g->s.cut;
        put_num(g, o, len, NUMBER_U32);
        put(g, o, g->body.b + g->body_at[f], len, FIELD_SKIP);
    }
}

/* A cut inside a field of the log of the kind and the label, or of each. */
static bool rule_cut_at(rule_gen_t *g, const rule_buf_t *o, size_t base,
    int kind, int label)
{
    static uint32_t list[RULE_FIELDS];
    uint32_t n = 0;
    rule_field_t f;

    for (size_t i = 0; i < o->count; i++)
        if ((kind < 0 || o->fields[i].kind == kind)
            && (label < 0 || o->fields[i].label == label))
            list[n++] = (uint32_t)i;
    if (!n)
        return (false);
    f = o->fields[list[pick(g, n)]];
    g->s.cut = (uint32_t)(f.start - base) + pick(g, f.end - f.start);
    g->s.cut_kind = f.kind;
    g->s.cut_label = f.label;
    return (true);
}

/* The section of a cut: of the plan, or one with a field of its kind. */
static int rule_pick_section(rule_gen_t *g)
{
    static const int BYTES[4] = {
        SEC_IMPORTS, SEC_MEMORIES, SEC_GLOBALS, SEC_EXPORTS
    };
    static const int SKIPS[3] = { SEC_IMPORTS, SEC_EXPORTS, SEC_CODES };
    const rule_plan_t *p = g->plan;

    if (p->section >= 0)
        return (p->section);
    if (p->field == FIELD_BYTE)
        return (BYTES[pick(g, 4)]);
    if (p->field == FIELD_SKIP)
        return (SKIPS[pick(g, 3)]);
    return ((int)pick(g, SEC_COUNT));
}

static void put_section(rule_gen_t *g, int s, size_t len)
{
    put_byte(g, &g->module, RULE_SECTION_IDS[s]);
    put_num(g, &g->module, len, NUMBER_U32);
    put(g, &g->module, g->sec[s].b, len, FIELD_SKIP);
}

/* The header, a section of types, then the sections in their order. The
** section of a cut comes last, with no code section after a cut of the
** functions. */
static void rule_assemble(rule_gen_t *g)
{
    static const uint8_t HEAD[14] = {
        0, 'a', 's', 'm', 1, 0, 0, 0, 1, 4, 1, 0x60, 0, 0
    };
    int cut = g->s.cut_section;

    put(g, &g->module, HEAD, sizeof(HEAD), FIELD_SKIP);
    for (int s = 0; s < SEC_COUNT; s++) {
        if (s == cut || (cut == SEC_FUNCTIONS && s == SEC_CODES))
            continue;
        put_section(g, s, g->sec[s].len);
        if (s == SEC_FUNCTIONS && g->plan->kind == KIND_SECOND)
            put_section(g, s, g->sec[s].len);
    }
    if (cut >= 0)
        put_section(g, cut, g->s.cut);
}

static bool rule_make(rule_gen_t *g, uint64_t x0)
{
    const rule_plan_t *p = g->plan;
    bool number = p->kind == KIND_U32 || p->kind == KIND_ELEVEN;
    bool ok = true;
    int cut;

    g->x = x0;
    g->s = (rule_shape_t){ .cut_section = -1, .function = -1, .role = -1 };
    for (int s = 0; s < SEC_COUNT; s++) {
        g->sec[s].len = 0;
        g->sec[s].count = 0;
    }
    g->body.len = 0;
    g->module.len = 0;
    cut = p->kind == KIND_SECTION_CUT ? rule_pick_section(g) : -1;
    gen_imports(g, cut == SEC_IMPORTS);
    gen_functions(g, cut == SEC_FUNCTIONS || cut == SEC_CODES || plan_body(p)
        || p->kind == KIND_COUNT || (number && p->place == 1));
    gen_memories(g, cut == SEC_MEMORIES, plan_body(p)
        && label_memory(p->label));
    gen_globals(g, cut == SEC_GLOBALS);
    gen_exports(g, cut == SEC_EXPORTS);
    gen_datas(g, cut == SEC_DATAS);
    g->s.fault_at = p->kind == KIND_BODY_CUT ? g->s.defined - 1
        : pick(g, g->s.defined);
    g->s.dropped = p->kind == KIND_COUNT ? 1 + pick(g, g->s.defined) : 0;
    gen_bodies(g);
    if (p->kind == KIND_BODY_CUT)
        ok = rule_cut_at(g, &g->body, g->body_at[g->s.defined - 1], -1,
            p->label);
    gen_codes(g);
    if (cut >= 0)
        ok = rule_cut_at(g, &g->sec[cut], 0, p->field, p->label);
    g->s.cut_section = cut;
    rule_assemble(g);
    return (ok && !g->s.overflow);
}

static bool rule_reaches(const rule_gen_t *g, uint32_t from, uint32_t to)
{
    bool seen[RULE_FNS] = { };
    uint32_t todo[RULE_FNS];
    uint32_t n = 1;

    todo[0] = from;
    seen[from] = true;
    while (n) {
        uint32_t f = todo[--n];

        if (f == to)
            return (true);
        for (uint32_t c = 0; c < g->s.defined; c++) {
            if (g->s.calls[f][c] && !seen[c]) {
                seen[c] = true;
                todo[n++] = c;
            }
        }
    }
    return (false);
}

/* The function that the check names for a fault in the body b: the first
** function whose walk reaches b, by its calls. */
static uint32_t rule_first(const rule_gen_t *g, uint32_t b)
{
    uint32_t f = 0;

    while (f < b && !rule_reaches(g, f, b))
        f++;
    return (g->s.imported + f);
}

static enum rule_text rule_expect(const rule_gen_t *g, uint32_t *n)
{
    enum rule_kind k = g->plan->kind;

    *n = 0;
    if (k == KIND_VALID || k == KIND_EDGE || k == KIND_EXPORT_PAST)
        return (TEXT_LOADS);
    if (k == KIND_EXPORT_BRIDGE || k == KIND_DATA_BRIDGE) {
        *n = g->s.want;
        return (k == KIND_EXPORT_BRIDGE ? TEXT_EXPORT : TEXT_DATA);
    }
    if (plan_body(g->plan))
        *n = rule_first(g, g->s.fault_at);
    else if ((k == KIND_U32 || k == KIND_ELEVEN) && g->target_function >= 0)
        *n = rule_first(g, (uint32_t)g->target_function);
    else
        return (TEXT_UNREAD);
    return (TEXT_CODE);
}

/* The number of the fault: of its kind, in a body or outside as the plan
** says, from the numbers of the first make of the module. */
static bool rule_target(rule_gen_t *g, uint64_t *x)
{
    static uint32_t list[RULE_SPOTS];
    uint32_t count = g->s.numbers < RULE_SPOTS ? g->s.numbers : RULE_SPOTS;
    uint32_t n = 0;

    for (uint32_t i = 0; i < count; i++) {
        const rule_spot_t *s = &g->spots[i];
        bool body = s->function >= 0;

        if ((g->plan->kind == KIND_U32 ? s->kind == NUMBER_U32 : s->plain)
            && (g->plan->place == 0 || (g->plan->place == 1) == body)
            && (!plan_sub(g->plan) || s->sub)
            && (!plan_wide(g->plan) || s->kind == NUMBER_U64
                || s->kind == NUMBER_S64))
            list[n++] = i;
    }
    if (!n)
        return (false);
    g->target = list[rule_next(x) % n];
    g->target_function = g->spots[g->target].function;
    return (true);
}

static void rule_count(const rule_gen_t *g, enum rule_text t)
{
    enum rule_kind k = g->plan->kind;

    rule_reach[REACH_KIND + k]++;
    rule_reach[REACH_TEXT + t]++;
    if (k == KIND_BODY_CUT)
        rule_reach[REACH_LABEL + g->s.cut_label]++;
    if (k == KIND_SECTION_CUT) {
        rule_reach[REACH_SECTION + g->s.cut_section]++;
        rule_reach[REACH_FIELD + g->s.cut_kind]++;
        rule_reach[REACH_NAME] += g->s.cut_section == SEC_IMPORTS
            && g->s.cut_kind == FIELD_SKIP && g->s.cut_label == RULE_NAMED;
    }
    if (k == KIND_ROLE && g->s.role >= 0)
        rule_reach[REACH_ROLE + g->s.role]++;
    if (k == KIND_U32 || k == KIND_ELEVEN)
        rule_reach[REACH_PLACE + 2 * (k == KIND_ELEVEN)
            + (g->target_function < 0)]++;
    if (k == KIND_U32 && g->spots[g->target].sub)
        rule_reach[REACH_PLACE + 4]++;
    rule_reach[REACH_PLACE + 5] += plan_wide(g->plan);
    if (k != KIND_VALID)
        return;
    for (int op = 0; op < 3; op++)
        rule_reach[REACH_VALID + VALID_I32 + op] += g->s.offsets[op];
    rule_reach[REACH_VALID + VALID_TEN] += g->s.tens;
}

static void rule_describe(const rule_gen_t *g, char *what, size_t size)
{
    enum rule_kind k = g->plan->kind;

    if (k == KIND_BODY_CUT)
        snprintf(what, size, "a body-cut in %s at byte %u of function %u",
            RULE_LABEL_NAMES[g->s.cut_label], g->s.cut, g->s.defined - 1);
    else if (k == KIND_SECTION_CUT)
        snprintf(what, size, "a section-cut of %s in a %s at byte %u",
            RULE_SECTION_NAMES[g->s.cut_section],
            RULE_FIELD_NAMES[g->s.cut_kind], g->s.cut);
    else if (k == KIND_ROLE)
        snprintf(what, size, "a role of a %s in function %u",
            RULE_ROLE_NAMES[g->s.role], g->s.fault_at);
    else if (k == KIND_U32 || k == KIND_ELEVEN)
        snprintf(what, size, "an %s at number %u of function %d",
            RULE_KIND_NAMES[k], g->target, g->target_function);
    else
        snprintf(what, size, "a module of the kind %s", RULE_KIND_NAMES[k]);
}

/* The table of the refusals of src/wasm_scan_check.c. */
static void rule_want(char *out, enum rule_text t, uint32_t n)
{
    const size_t size = SCAN_REFUSED_WHY;

    if (t == TEXT_UNREAD)
        snprintf(out, size, "the module is refused: the check cannot read it");
    else if (t == TEXT_CODE)
        snprintf(out, size, "the module is refused: its function %u holds "
            "code that the check cannot read", n);
    else if (t == TEXT_EXPORT)
        snprintf(out, size, "the module is refused: it exports the memory %u "
            "of Bridge", n);
    else if (t == TEXT_DATA)
        snprintf(out, size, "the module is refused: its data segment %u "
            "writes a memory of Bridge", n);
    else
        snprintf(out, size, "loaded");
}

/* The module ends at the last byte before the guard: scan_refused gives the
** text of the table, or loads it, with its mutable globals or 0. The rule
** prints the first right text of each kind, for the check of the messages. */
static int rule_check(const uint8_t *m, size_t len, enum rule_text t,
    uint32_t n, uint32_t mutables, const char *what, uint64_t seed)
{
    char want[SCAN_REFUSED_WHY];
    char why[SCAN_REFUSED_WHY];
    uint8_t *at = rule_pages + rule_rw - len;
    uint32_t got_mutables = UINT32_MAX;
    const char *got;
    static bool said[TEXT_COUNT];

    rule_want(want, t, n);
    memcpy(at, m, len);
    rule_faults = 0;
    rule_seed_now = seed;
    rule_what = what;
    got = scan_refused(at, len, why, &got_mutables);
    rule_what = nullptr;
    if (rule_faults) {
        rule_faults = 0;
        rule_guard(false);
        printf("seed %llu: %s: a read past the end of the module\n",
            (unsigned long long)seed, what);
        return (1);
    }
    if (t == TEXT_LOADS ? got || got_mutables != mutables
        : got != why || strcmp(why, want) || got_mutables) {
        printf("seed %llu: %s: \"%s\" with %u mutables, and the rule says "
            "\"%s\" with %u\n", (unsigned long long)seed, what,
            got ? got : "loaded", got_mutables, want,
            t == TEXT_LOADS ? mutables : 0);
        return (1);
    }
    if (t != TEXT_LOADS && !said[t])
        printf("a refused module: %s\n", why);
    said[t] = true;
    return (0);
}

static uint64_t rule_read(const uint8_t *b, size_t *at)
{
    uint64_t v = 0;
    uint32_t shift = 0;
    uint8_t byte;

    do {
        byte = b[(*at)++];
        if (shift < 64)
            v |= (uint64_t)(byte & 0x7F) << shift;
        shift += 7;
    } while (byte & 0x80);
    return (v);
}

/* A body of the accessor module with each group of 2 or more locals cut
** into 2 groups of its type, at a place of the seed. */
static void split_body(rule_gen_t *g, const uint8_t *c, size_t len)
{
    rule_buf_t *o = &g->body;
    size_t at = 0;
    uint64_t groups = rule_read(c, &at);
    size_t first = at;
    uint64_t more = 0;

    for (uint64_t i = 0; i < groups; i++) {
        more += rule_read(c, &at) >= 2;
        at++;
    }
    o->len = 0;
    o->count = 0;
    put_leb(g, o, groups + more);
    at = first;
    for (uint64_t i = 0; i < groups; i++) {
        uint64_t n = rule_read(c, &at);
        uint8_t type = c[at++];
        uint64_t part = n >= 2 ? 1 + rule_next(&g->x) % (n - 1) : n;

        put_leb(g, o, part);
        put_byte(g, o, type);
        if (n >= 2) {
            put_leb(g, o, n - part);
            put_byte(g, o, type);
            g->s.splits++;
        }
    }
    put(g, o, c + at, len - at, FIELD_SKIP);
    put_leb(g, &g->sec[SEC_CODES], o->len);
    put(g, &g->sec[SEC_CODES], o->b, o->len, FIELD_SKIP);
}

static void split_codes(rule_gen_t *g, const uint8_t *c)
{
    rule_buf_t *o = &g->sec[SEC_CODES];
    size_t at = 0;
    uint64_t count = rule_read(c, &at);

    o->len = 0;
    o->count = 0;
    put_leb(g, o, count);
    for (uint64_t i = 0; i < count; i++) {
        uint64_t len = rule_read(c, &at);

        split_body(g, c + at, (size_t)len);
        at += len;
    }
    put_byte(g, &g->module, 10);
    put_leb(g, &g->module, o->len);
    put(g, &g->module, o->b, o->len, FIELD_SKIP);
}

/* A copy of the accessor module with its locals split: each function still
** matches its accessor, so the check loads it. */
static int rule_try_split(uint64_t x0, uint64_t seed)
{
    rule_gen_t *g = &rule_gen;
    size_t len;
    const uint8_t *acc = scan_acc(&len);
    size_t at = 8;

    g->x = x0;
    g->s = (rule_shape_t){ .cut_section = -1, .function = -1, .role = -1 };
    g->module.len = 0;
    put(g, &g->module, acc, 8, FIELD_SKIP);
    while (at < len) {
        uint8_t id = acc[at++];
        uint64_t size = rule_read(acc, &at);

        if (id == 10)
            split_codes(g, acc + at);
        else {
            put_byte(g, &g->module, id);
            put_leb(g, &g->module, size);
            put(g, &g->module, acc + at, (size_t)size, FIELD_SKIP);
        }
        at += size;
    }
    rule_reach[REACH_KIND + KIND_SPLIT]++;
    rule_reach[REACH_TEXT + TEXT_LOADS]++;
    rule_reach[REACH_VALID + VALID_SPLIT] += g->s.splits;
    if (g->s.overflow)
        return (printf("seed %llu: the split copy is too long\n",
            (unsigned long long)seed), 1);
    return (rule_check(g->module.b, g->module.len, TEXT_LOADS, 0,
        rule_acc_mutables, "a module of the kind split", seed));
}

/* The chain of 65536 functions, as the check limits them: each function from
** 3 calls the next one, and the functions 0 to 2 and the last one give 0. */
static int rule_try_chain(uint64_t seed, bool broken)
{
    static const uint8_t HEAD[15] = {
        0, 'a', 's', 'm', 1, 0, 0, 0, 1, 5, 1, 0x60, 0, 1, 0x7F
    };
    static const uint8_t EXPORTS[30] = {
        0x07, 0x1C, 0x03, 0x04, 'i', 'n', 'i', 't', 0x00, 0x00, 0x08, 's',
        'h', 'u', 't', 'd', 'o', 'w', 'n', 0x00, 0x01, 0x06, 'r', 'e', 'l',
        'o', 'a', 'd', 0x00, 0x02
    };
    rule_gen_t *g = &rule_gen;
    rule_buf_t *c = &g->sec[SEC_CODES];
    rule_buf_t *m = &g->module;
    uint8_t zero = 0;

    g->s = (rule_shape_t){ .cut_section = -1, .function = -1, .role = -1 };
    m->len = 0;
    c->len = 0;
    c->count = 0;
    put(g, m, HEAD, sizeof(HEAD), FIELD_SKIP);
    put_leb(g, c, RULE_EDGE);
    for (uint32_t f = 0; f < RULE_EDGE; f++)
        put(g, c, &zero, 1, FIELD_SKIP);
    put_byte(g, m, 3);
    put_leb(g, m, c->len);
    put(g, m, c->b, c->len, FIELD_SKIP);
    put(g, m, EXPORTS, sizeof(EXPORTS), FIELD_SKIP);
    c->len = 0;
    put_leb(g, c, RULE_EDGE);
    for (uint32_t f = 0; f < RULE_EDGE; f++) {
        uint8_t body[8] = { 0x00, 0x41, 0x00, 0x0B };
        size_t len = 4;

        if (broken && f + 1 == RULE_EDGE) {
            body[1] = 0x06;
            body[2] = 0x0B;
            len = 3;
        } else if (f >= 3 && f + 1 < RULE_EDGE) {
            body[1] = 0x10;
            len = 2 + leb_put(&body[2], f + 1, false,
                leb_least(f + 1, false));
            body[len++] = 0x0B;
        }
        put_leb(g, c, len);
        put(g, c, body, len, FIELD_SKIP);
    }
    put_byte(g, m, 10);
    put_leb(g, m, c->len);
    put(g, m, c->b, c->len, FIELD_SKIP);
    rule_reach[REACH_KIND + KIND_CHAIN]++;
    rule_reach[REACH_TEXT + TEXT_LOADS]++;
    if (g->s.overflow)
        return (printf("seed %llu: the chain is too long\n",
            (unsigned long long)seed), 1);
    return (rule_check(m->b, m->len, TEXT_LOADS, 0, 0,
        "a module of the kind chain", seed));
}

static int rule_try(const rule_plan_t *p, uint64_t *x, uint64_t seed)
{
    rule_gen_t *g = &rule_gen;
    uint64_t x0 = rule_next(x);
    bool number = p->kind == KIND_U32 || p->kind == KIND_ELEVEN;
    char what[160];
    enum rule_text t;
    uint32_t n;
    bool made;

    g->plan = p;
    g->big = p->kind == KIND_EDGE || p->kind == KIND_MOST;
    g->pad = !g->big;
    g->target = UINT32_MAX;
    g->target_function = -1;
    g->counting = number;
    if (p->kind == KIND_SPLIT)
        return (rule_try_split(x0, seed));
    if (p->kind == KIND_CHAIN)
        return (rule_try_chain(seed, false));
    made = rule_make(g, x0);
    g->counting = false;
    if (number && made)
        made = rule_target(g, x) && rule_make(g, x0);
    if (!made) {
        printf("seed %llu: no module of the kind %s\n",
            (unsigned long long)seed, RULE_KIND_NAMES[p->kind]);
        return (1);
    }
    t = rule_expect(g, &n);
    rule_count(g, t);
    rule_describe(g, what, sizeof(what));
    return (rule_check(g->module.b, g->module.len, t, n,
        t == TEXT_LOADS ? g->s.mutables : 0, what, seed));
}

static rule_plan_t rule_plan(enum rule_kind kind)
{
    return ((rule_plan_t){ kind, -1, -1, -1, 0, -1 });
}

/* The inputs of a seed: 1 of each kind, place, instruction and offset, then
** inputs of a kind of the seed. */
static int rule_seed(uint64_t seed, bool first)
{
    uint64_t x = seed * 0x9E3779B97F4A7C15u + 1;
    int failed = 0;
    rule_plan_t p;

    for (int k = 0; k < KIND_KINDS; k++) {
        p = rule_plan((enum rule_kind)k);
        if (first || (k != KIND_EDGE && k != KIND_MOST && k != KIND_CHAIN))
            failed |= rule_try(&p, &x, seed);
    }
    for (int l = 0; l < LABEL_COUNT; l++) {
        p = rule_plan(KIND_BODY_CUT);
        p.label = l;
        failed |= rule_try(&p, &x, seed);
    }
    for (int s = 0; s <= SEC_COUNT + FIELD_KINDS; s++) {
        p = rule_plan(KIND_SECTION_CUT);
        if (s < SEC_COUNT)
            p.section = s;
        else if (s < SEC_COUNT + FIELD_KINDS)
            p.field = s - SEC_COUNT;
        else {
            p.section = SEC_IMPORTS;
            p.field = FIELD_SKIP;
            p.label = RULE_NAMED;
        }
        failed |= rule_try(&p, &x, seed);
    }
    for (int r = 0; r < ROLE_KINDS + 4 + 3; r++) {
        p = rule_plan(r < ROLE_KINDS ? KIND_ROLE : (r < ROLE_KINDS + 4
            ? (r < ROLE_KINDS + 2 ? KIND_U32 : KIND_ELEVEN) : KIND_VALID));
        p.label = r < ROLE_KINDS ? r : -1;
        p.place = r < ROLE_KINDS || r >= ROLE_KINDS + 4 ? 0 : 1 + r % 2;
        p.offset = r >= ROLE_KINDS + 4 ? r - ROLE_KINDS - 4 : -1;
        failed |= rule_try(&p, &x, seed);
    }
    for (int o = 0; o < RULE_OTHERS; o++) {
        p = rule_plan(KIND_GLOBAL_OP);
        p.field = o;
        failed |= rule_try(&p, &x, seed);
    }
    for (int sub = 0; first && sub < 256; sub++) {
        p = rule_plan(KIND_GLOBAL_OP);
        p.field = RULE_OTHERS - 1;
        p.place = 1 + sub;
        failed |= sub != 12 && rule_try(&p, &x, seed);
    }
    for (int t = 0; t < RULE_RANDOM; t++) {
        enum rule_kind k = (enum rule_kind)(rule_next(&x) % KIND_KINDS);

        if (k == KIND_EDGE || k == KIND_MOST || k == KIND_CHAIN)
            k = KIND_VALID;
        p = rule_plan(k);
        failed |= rule_try(&p, &x, seed);
    }
    p = rule_plan(KIND_U32);
    p.label = RULE_SUB;
    failed |= rule_try(&p, &x, seed);
    p = rule_plan(KIND_ELEVEN);
    p.label = RULE_WIDE;
    failed |= rule_try(&p, &x, seed);
    return (failed);
}

static int rule_group(const char *head, int base, const char *const *names,
    int n)
{
    int missed = 0;

    printf("reach %s:", head);
    for (int i = 0; i < n; i++)
        printf(" %s %u", names[i], rule_reach[base + i]);
    printf("\n");
    for (int i = 0; i < n; i++) {
        if (!rule_reach[base + i]) {
            printf("the seeds did not reach the %s %s\n", head, names[i]);
            missed = 1;
        }
    }
    return (missed);
}

static int rule_reached(void)
{
    return (rule_group("kinds", REACH_KIND, RULE_KIND_NAMES, KIND_KINDS)
        | rule_group("texts", REACH_TEXT, RULE_TEXT_NAMES, TEXT_COUNT)
        | rule_group("body-cuts", REACH_LABEL, RULE_LABEL_NAMES, LABEL_COUNT)
        | rule_group("section-cuts", REACH_SECTION, RULE_SECTION_NAMES,
            SEC_COUNT)
        | rule_group("fields", REACH_FIELD, RULE_FIELD_NAMES, FIELD_KINDS)
        | rule_group("roles", REACH_ROLE, RULE_ROLE_NAMES, ROLE_KINDS)
        | rule_group("places", REACH_PLACE, RULE_PLACE_NAMES, 6)
        | rule_group("valid", REACH_VALID, RULE_VALID_NAMES, VALID_KINDS)
        | rule_group("names", REACH_NAME, RULE_NAME_NAMES, 1));
}

static void rule_buffers(void)
{
    for (int s = 0; s < SEC_COUNT; s++)
        rule_gen.sec[s] = (rule_buf_t){ rule_room[s], 0, RULE_ROOM,
            rule_logs[s], 0, 0 };
    rule_gen.body = (rule_buf_t){ rule_room[SEC_COUNT], 0, RULE_ROOM,
        rule_logs[SEC_COUNT], 0, 0 };
    rule_gen.module = (rule_buf_t){ rule_room[SEC_COUNT + 1], 0, RULE_ROOM,
        nullptr, 0, 0 };
}

static int rule_main(int argc, char **argv)
{
    char why[SCAN_REFUSED_WHY];
    size_t len;
    const uint8_t *acc = scan_acc(&len);
    unsigned long long seed;
    int seeds = 0;
    int fail = 0;
    const char *only = argc == 3 ? argv[1] : nullptr;
    bool broken = only && !strcmp(only, "chain-broken");
    FILE *f = (argc == 2 || broken || (only && !strcmp(only, "chain")))
        ? fopen(argv[argc - 1], "r") : nullptr;

    rule_buffers();
    if (!f || !rule_pages_make()
        || scan_refused(acc, len, why, &rule_acc_mutables)) {
        printf("scan_refusals: no seed file, or the accessor module is "
            "refused\n");
        return (f && fclose(f), 1);
    }
    while (fscanf(f, "%llu", &seed) == 1) {
        if (!only)
            fail += rule_seed(seed, seeds == 0);
        else if (!seeds)
            fail += rule_try_chain(seed, broken);
        seeds++;
    }
    fclose(f);
    fail += only ? rule_group("kinds", REACH_KIND + KIND_CHAIN,
        &RULE_KIND_NAMES[KIND_CHAIN], 1) : rule_reached();
    printf("scan_refusals: %d seeds, %d fail\n", seeds, fail);
    return (fail ? 1 : 0);
}

int main(int argc, char **argv)
{
    return (cut_main(argc, argv, rule_main));
}

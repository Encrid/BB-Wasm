/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: each refused call of each kind, at each call number, makes the step
** of the API that made the call fail with the text of that call, and the same
** step then runs again. No other step fails, and a turn with no refused call
** runs whole, with the right answer of each call of a module.
** The seed chooses the shape of the steps: 1 or 2 adopted blocks, the order
** of the 3 modules, 1 or 2 instances of the module of the block, and 0 to 2
** other host functions before the one that the module imports. For each kind
** but realloc, the turns refuse each call number in turn, until a turn makes
** fewer calls. Each compile makes many calls of realloc, so the turns refuse
** its call 1, and 2 call numbers that the seed chooses.
** The create step runs alone in its turns. The other steps share 1 backend in
** each seed, so a refused call that leaves a fault behind fails a later turn.
** Each step and kind of the table of texts must be reached across the seeds.
** The run of the leaks checks that a refused call keeps nothing.
** The case states each kind in sweep: the calls fail only in the build of the
** failed calls, .toolchain/docs/sweep.h.md.
** A refused malloc or reservation in a call fails the instantiation of the
** module, and its store then makes no second instance: the run of the lane
** showed it. Thus that call does not run again on the same instance: as
** Bridge does, the turn destroys it and makes a new instance, which must
** define, find and call each function with the right answers.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rule.h"
#include "sweep.h"

constexpr unsigned REFUSE_MOST = 400;
constexpr int REFUSE_STEPS = 32;
constexpr int REFUSE_MODULES = 3;

enum refuse_op : uint8_t {
    OP_CREATE = 0,
    OP_ADOPT,
    OP_COMPILE,
    OP_INSTANCE,
    OP_DEFINE,
    OP_GETFUNC,
    OP_CALL
};

enum refuse_kind : uint8_t {
    K_CALLOC = 0,
    K_MALLOC,
    K_REALLOC,
    K_EVENT,
    K_MUTEX,
    K_THREAD,
    K_RESERVE,
    K_COMMIT,
    K_STACK,
    K_COUNT
};

static const char *const REFUSE_CALLS[K_COUNT] = {
    "calloc", "malloc", "realloc", "os_event_create", "os_mutex_create",
    "os_thread_start", "os_reserve", "os_commit", "os_thread_stack_left"
};

static const char *const REFUSE_OPS[] = {
    "backend_create", "memory_adopt", "module_compile", "instance_create",
    "define_func", "instance_get_func", "call"
};

enum refuse_reach : uint8_t {
    R_CREATE = 0,
    R_EVENT,
    R_MUTEX,
    R_THREAD,
    R_ADOPT_FIRST,
    R_ADOPT_SECOND,
    R_COMPILE_1,
    R_COMPILE_6 = R_COMPILE_1 + 5,
    R_COMPILE_MALLOC,
    R_COMPILE_REALLOC,
    R_INSTANCE,
    R_DEFINE,
    R_GETFUNC,
    R_CALL_STACK,
    R_CALL_MALLOC,
    R_CALL_RESERVE,
    R_CALL_COMMIT,
    R_COUNT
};

static const char *const REFUSE_REACH[R_COUNT] = {
    "create-calloc", "create-event", "create-mutex", "create-thread",
    "adopt-first-calloc", "adopt-second-calloc", "compile-calloc-1",
    "compile-calloc-2", "compile-calloc-3", "compile-calloc-4",
    "compile-calloc-5", "compile-calloc-6", "compile-malloc",
    "compile-realloc", "instance-calloc", "define-calloc", "getfunc-calloc",
    "call-stack", "call-malloc", "call-reserve", "call-commit"
};

static const char REFUSE_NO_MEMORY[] = "out of memory";
static const char REFUSE_WATCH[] = "the operating system gave no event, mutex "
    "or thread to the watchdog";
static const char REFUSE_CHECK[] = "out of memory in the check of the module";
static const char REFUSE_OWN[] = "made no instance: out of memory";
static const char REFUSE_ROOM[] = "made no instance: no room for a module's "
    "own memory: it starts past the reservation, or the address space is full";

enum refuse_module : uint8_t {
    M_BLOCK = 0,
    M_HOST,
    M_GROW
};

static const char *const REFUSE_PATHS[REFUSE_MODULES] = {
    MODULE_DIR "/adopt.wasm", MODULE_DIR "/host.wasm", MODULE_DIR "/grow.wasm"
};

typedef struct {
    void *bytes[REFUSE_MODULES];
    size_t len[REFUSE_MODULES];
    void *block[2];
    char stack_text[256];
} refuse_data_t;

typedef struct {
    uint32_t blocks;
    uint32_t order[REFUSE_MODULES];
    uint32_t instances;
    uint32_t decoys;
    unsigned picks[2];
} refuse_shape_t;

typedef struct {
    rule_t *r;
    const refuse_shape_t *shape;
    enum refuse_kind kind;
    unsigned at;
    int step;
    int faults;
    unsigned *first;
    backend_t *be;
    backend_memory_t *mem[2];
    backend_module_t *mod[REFUSE_MODULES];
    backend_instance_t *inst;
    backend_func_t *f;
    backend_err_t err;
    int32_t status;
    int32_t want;
    uint32_t target;
    uint32_t adopted;
    uint32_t field;
    bool fresh;
} refuse_turn_t;

typedef int (*refuse_fn_t)(refuse_turn_t *t);

static int ping([[maybe_unused]] void *ud, const uint64_t *args,
    uint64_t *results)
{
    results[0] = args[0] + args[1];
    return (0);
}

/* The text of a refused call of a kind in a step, or none for a call that
** the step must not make. The index counts the calls of the kind in the step,
** from 1: the first calloc of module_compile is the module, and the next ones
** are the check. */
static const char *expect(const refuse_turn_t *t, enum refuse_op op,
    unsigned index, int *reach)
{
    const refuse_data_t *d = t->r->data;

    *reach = -1;
    if (op == OP_CREATE && t->kind == K_CALLOC)
        return (*reach = R_CREATE, REFUSE_NO_MEMORY);
    if (op == OP_CREATE && t->kind >= K_EVENT && t->kind <= K_THREAD)
        return (*reach = R_EVENT + (t->kind - K_EVENT), REFUSE_WATCH);
    if (op == OP_ADOPT && t->kind == K_CALLOC)
        return (*reach = t->adopted ? R_ADOPT_SECOND : R_ADOPT_FIRST,
            REFUSE_NO_MEMORY);
    if (op == OP_COMPILE && t->kind == K_CALLOC && index <= 6)
        *reach = R_COMPILE_1 + (int)index - 1;
    if (op == OP_COMPILE && t->kind == K_CALLOC)
        return (index == 1 ? REFUSE_NO_MEMORY : REFUSE_CHECK);
    if (op == OP_COMPILE && (t->kind == K_MALLOC || t->kind == K_REALLOC))
        return (*reach = t->kind == K_MALLOC ? R_COMPILE_MALLOC
            : R_COMPILE_REALLOC, REFUSE_CHECK);
    if (t->kind == K_CALLOC && op >= OP_INSTANCE && op <= OP_GETFUNC)
        return (*reach = R_INSTANCE + (op - OP_INSTANCE), REFUSE_NO_MEMORY);
    if (op == OP_CALL && t->kind == K_STACK)
        return (*reach = R_CALL_STACK, d->stack_text);
    if (op == OP_CALL && t->kind == K_MALLOC)
        return (*reach = R_CALL_MALLOC, REFUSE_OWN);
    if (op == OP_CALL && t->kind == K_RESERVE)
        return (*reach = R_CALL_RESERVE, REFUSE_ROOM);
    return (nullptr);
}

static void fault(refuse_turn_t *t, enum refuse_op op, const char *what)
{
    t->faults++;
    rule_say("seed %llu: refused %s=%u, step %d %s: %s\n", t->r->seed,
        REFUSE_CALLS[t->kind], t->at, t->step, REFUSE_OPS[op], what);
}

/* A refused commit makes the grow of the module fail, and it answers 7. */
static bool judge_commit(refuse_turn_t *t, int failed)
{
    if (failed || t->status != 7) {
        fault(t, OP_CALL, failed ? t->err.text : "the grow did not fail");
        return (false);
    }
    t->r->reach[R_CALL_COMMIT]++;
    return (true);
}

static int judge(refuse_turn_t *t, enum refuse_op op, int failed, int pos)
{
    char line[512];
    int reach;
    const char *want;

    if (!t->first[pos])
        t->first[pos] = t->at;
    want = expect(t, op, t->at - t->first[pos] + 1, &reach);
    if (op == OP_CALL && t->kind == K_COMMIT && t->target == M_GROW)
        return (judge_commit(t, failed) ? 1 : 0);
    if (!want)
        fault(t, op, "the step makes a call that the table has not");
    else if (!failed)
        fault(t, op, "the step ran, and gave no refusal");
    else if (strcmp(t->err.text, want)) {
        snprintf(line, sizeof(line), "'%s', and the rule wants '%s'",
            t->err.text, want);
        fault(t, op, line);
    } else if (reach >= 0)
        t->r->reach[reach]++;
    return (failed ? 1 : 0);
}

/* Runs a step, judges a refused call in it, and runs it again after one, or
** marks the instance to be made again after a refused instantiation. */
static int attempt(refuse_turn_t *t, enum refuse_op op, refuse_fn_t fn)
{
    bool was = sweep_is_refused();
    int pos = t->step < REFUSE_STEPS ? t->step : REFUSE_STEPS - 1;
    int failed;
    bool again = false;

    t->err.text[0] = 0;
    failed = fn(t);
    if (sweep_is_refused() && !was)
        again = judge(t, op, failed, pos) != 0;
    else if (failed)
        fault(t, op, t->err.text);
    else if (op == OP_CALL && t->status != t->want)
        fault(t, op, "a wrong answer");
    if (again && op == OP_CALL && (t->kind == K_MALLOC
        || t->kind == K_RESERVE)) {
        t->fresh = true;
        again = false;
    }
    if (again) {
        t->err.text[0] = 0;
        failed = fn(t);
        if (failed || (op == OP_CALL && t->status != t->want))
            fault(t, op, "the step failed after a refused call");
    }
    t->step++;
    return (failed);
}

static int do_create(refuse_turn_t *t)
{
    t->be = rule_backend(t->r, &t->err);
    return (!t->be);
}

static int do_adopt(refuse_turn_t *t)
{
    const refuse_data_t *d = t->r->data;
    uint32_t k = t->adopted;

    t->mem[k] = t->r->api.memory_adopt(t->be, d->block[k],
        (k ? 1 : 2) * (uint64_t)RULE_PAGE, &t->err);
    return (!t->mem[k]);
}

static int do_compile(refuse_turn_t *t)
{
    const refuse_data_t *d = t->r->data;
    uint32_t m = t->target;

    t->mod[m] = rule_compile(t->r, t->be, d->bytes[m], d->len[m], &t->err);
    return (!t->mod[m]);
}

static int do_instance(refuse_turn_t *t)
{
    backend_memory_import_t given[2] = {{ "bridge", "block", t->mem[0] },
        { "bridge", "spare", t->mem[1] }};
    uint32_t count = t->target == M_BLOCK ? t->shape->blocks : 0;

    t->inst = t->r->api.instance_create(t->mod[t->target], given, count,
        &t->err);
    return (!t->inst);
}

static int do_define(refuse_turn_t *t)
{
    static const enum backend_type two[2] = { BACKEND_I32, BACKEND_I64 };
    static const enum backend_type one[1] = { BACKEND_I32 };
    static const backend_sig_t sig = { .params = two, .param_count = 2,
        .results = one, .result_count = 1 };
    static const char *const fields[3] = { "decoy0", "decoy1", "ping" };
    backend_entry_t entry = { "bridge", fields[t->field], ping, nullptr,
        &sig };

    return (t->r->api.define_func(t->inst, &entry, &t->err) != 0);
}

static int do_getfunc(refuse_turn_t *t)
{
    t->f = t->r->api.instance_get_func(t->inst, t->target == M_BLOCK ? "write"
        : "init", &t->err);
    return (!t->f);
}

static int do_call(refuse_turn_t *t)
{
    t->status = -1;
    return (t->r->api.call(t->f, &t->status, &t->err) != 0);
}

/* The steps of 1 instance: make it, define its host functions, call it. */
static void use_module(refuse_turn_t *t)
{
    static const int32_t answers[REFUSE_MODULES] = { 0, 16, 0 };
    uint32_t defines = t->target == M_HOST ? t->shape->decoys + 1 : 0;

    t->inst = nullptr;
    if (attempt(t, OP_INSTANCE, do_instance))
        return;
    for (uint32_t k = 0; k < defines; k++) {
        t->field = k + 1 == defines ? 2 : k;
        (void)attempt(t, OP_DEFINE, do_define);
    }
    t->want = answers[t->target];
    if (!attempt(t, OP_GETFUNC, do_getfunc))
        (void)attempt(t, OP_CALL, do_call);
    t->r->api.instance_destroy(t->inst);
    if (t->fresh) {
        t->fresh = false;
        use_module(t);
    }
}

static void run_steps(refuse_turn_t *t)
{
    const refuse_shape_t *s = t->shape;
    uint32_t m;

    for (t->adopted = 0; t->adopted < s->blocks; t->adopted++)
        (void)attempt(t, OP_ADOPT, do_adopt);
    for (int k = 0; k < REFUSE_MODULES; k++) {
        t->target = s->order[k];
        (void)attempt(t, OP_COMPILE, do_compile);
    }
    for (int k = 0; k < REFUSE_MODULES; k++) {
        m = t->target = s->order[k];
        for (uint32_t n = 0; t->mod[m] && n < (m == M_BLOCK ? s->instances
            : 1); n++)
            use_module(t);
    }
    for (int k = 0; k < REFUSE_MODULES; k++) {
        if (t->mod[k])
            t->r->api.module_destroy(t->mod[k]);
    }
    for (uint32_t k = 0; k < s->blocks; k++) {
        if (t->mem[k])
            t->r->api.memory_release(t->mem[k]);
    }
}

/* 1 turn: refuse the call number at of the kind, run the steps, and tell
** whether a call was refused. */
static bool run_turn(refuse_turn_t *t, unsigned at, bool create)
{
    bool told;

    t->at = at;
    t->step = 0;
    memset(t->mem, 0, sizeof(t->mem));
    memset(t->mod, 0, sizeof(t->mod));
    sweep_refuse(REFUSE_CALLS[t->kind], at);
    if (create) {
        t->be = nullptr;
        if (!attempt(t, OP_CREATE, do_create) && t->be)
            t->r->api.backend_destroy(t->be);
    } else
        run_steps(t);
    told = sweep_is_refused();
    sweep_plan("");
    return (told);
}

static void sweep_kind(refuse_turn_t *t, enum refuse_kind kind, bool create)
{
    unsigned first[REFUSE_STEPS] = {};
    unsigned at = 1;

    t->kind = kind;
    t->first = first;
    if (kind == K_REALLOC) {
        (void)run_turn(t, 1, create);
        (void)run_turn(t, t->shape->picks[0], create);
        (void)run_turn(t, t->shape->picks[1], create);
        return;
    }
    while (run_turn(t, at, create) && at < REFUSE_MOST && !t->faults)
        at++;
    if (at == REFUSE_MOST) {
        t->faults++;
        rule_say("seed %llu: %s is refused at each call number up to %u\n",
            t->r->seed, REFUSE_CALLS[kind], REFUSE_MOST);
    }
}

static void make_shape(rule_t *r, refuse_shape_t *s)
{
    uint32_t k;
    uint32_t swap;
    uint32_t held;

    s->blocks = 1 + (uint32_t)(r->position % 2);
    for (k = 0; k < REFUSE_MODULES; k++)
        s->order[k] = k;
    for (k = REFUSE_MODULES - 1; k > 0; k--) {
        swap = rule_below(r, k + 1);
        held = s->order[swap];
        s->order[swap] = s->order[k];
        s->order[k] = held;
    }
    s->instances = 1 + rule_below(r, 2);
    s->decoys = rule_below(r, 3);
    s->picks[0] = 2 + rule_below(r, 40);
    s->picks[1] = 42 + rule_below(r, 400);
}

static int refuse_seed(rule_t *r)
{
    static const enum refuse_kind alone[4] = { K_CALLOC, K_EVENT, K_MUTEX,
        K_THREAD };
    static const enum refuse_kind shared[6] = { K_CALLOC, K_MALLOC,
        K_REALLOC, K_RESERVE, K_COMMIT, K_STACK };
    refuse_shape_t shape = {};
    refuse_turn_t t = { .r = r, .shape = &shape };
    backend_err_t err = {};

    make_shape(r, &shape);
    for (int k = 0; k < 4 && !t.faults; k++)
        sweep_kind(&t, alone[k], true);
    sweep_plan("");
    t.be = rule_backend(r, &err);
    if (!t.be)
        return (rule_say("seed %llu: backend_create: %s\n", r->seed, err.text),
            1);
    for (int k = 0; k < 6 && !t.faults; k++)
        sweep_kind(&t, shared[k], false);
    r->api.backend_destroy(t.be);
    return (t.faults != 0);
}

static int refuse_start(rule_t *r)
{
    static refuse_data_t d;
    int failed = 0;

    d = (refuse_data_t){};
    r->data = &d;
    snprintf(d.stack_text, sizeof(d.stack_text), "did not run: the thread "
        "has 0 bytes of stack left, and max_wasm_stack and stack_margin need "
        "%llu", (unsigned long long)(RULE_WASM_STACK + RULE_MARGIN));
    for (int k = 0; k < REFUSE_MODULES; k++) {
        d.bytes[k] = rule_read_file(REFUSE_PATHS[k], &d.len[k]);
        failed |= !d.bytes[k];
    }
    d.block[0] = rule_block_make(2 * (size_t)RULE_PAGE);
    d.block[1] = rule_block_make(RULE_PAGE);
    failed |= !d.block[0] || !d.block[1];
    if (failed)
        rule_say("the modules of %s, or the blocks, are not there\n",
            MODULE_DIR);
    return (failed);
}

static void refuse_stop(rule_t *r)
{
    refuse_data_t *d = r->data;

    for (int k = 0; k < REFUSE_MODULES; k++)
        free(d->bytes[k]);
    rule_block_free(d->block[0]);
    rule_block_free(d->block[1]);
}

const rule_kind_t RULE_REFUSE = {
    "refuse", "the refused calls", REFUSE_REACH, R_COUNT, refuse_start,
    refuse_seed, refuse_stop
};

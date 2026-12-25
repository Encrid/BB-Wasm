/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the call around a call is the latest running call of the same backend
** on the same thread, and a call has the nearer of its own end and the end of
** that call. An end past 64 bits is the last time of the clock. The chain of a
** backend holds each running timed call, and no other call. A timed call takes
** the lock 1 time at its start and 1 time at its end, and a call that is not
** timed takes no lock.
** Usage: around-rules <seed file>
** 3 threads start and end calls of 2 backends, in an order that the seed
** gives, 1 step at a time. The calls of 1 thread end in reverse order, and
** the calls of 2 threads end in any order. This program links wasm_around.c
** alone. It stands in for the lock, the clock, the fuel, the deadline and the
** watch, so each step has 1 result on each machine.
** Each kind of step must be reached across the seeds, else the rule fails.
*/
#include <inttypes.h>
#include <stdatomic.h>
#include <stdio.h>

#include "cut_main.h"
#include "wasm_inside.h"

constexpr int THREADS = 3;
constexpr int BACKENDS = 2;
constexpr int KINDS = 3;
constexpr int DEPTH = 5;
constexpr int STEPS = 96;
constexpr uint64_t WAIT = 1'000'000'000;
constexpr size_t STACK = 256 << 10;

enum reach : uint8_t {
    REACH_TIMED,
    REACH_FREE,
    REACH_BOUND,
    REACH_FAR_END,
    REACH_OTHER_BACKEND,
    REACH_MIDDLE,
    REACH_FIRST,
    REACH_BACK,
    REACH_PAST_64,
    REACH_COUNT
};

static const char *const REACH_NAMES[REACH_COUNT] = {
    "a-timed-call", "a-call-that-is-not-timed", "an-end-of-the-call-around",
    "an-own-end-that-is-nearer", "a-call-inside-a-call-of-another-backend",
    "an-end-behind-a-later-call", "an-end-of-the-latest-call",
    "a-deadline-given-back", "a-timeout-whose-end-is-past-64-bits"
};

/* What the rule expects of a running call. */
typedef struct {
    wasm_around_t a;
    backend_instance_t *i;
    int around;
    uint64_t until;
    uint64_t order;
    bool timed;
} frame_t;

typedef struct {
    os_thread_t *t;
    os_event_t *go;
    atomic_int todo;
    backend_instance_t i[BACKENDS][KINDS];
    frame_t f[DEPTH];
    int depth;
} worker_t;

enum todo : uint8_t { TODO_NONE, TODO_START, TODO_END, TODO_QUIT };

static uint32_t reach[REACH_COUNT];
static backend_t backends[BACKENDS];
static worker_t workers[THREADS];
static os_event_t *done;
static uint64_t now = 1;
static uint64_t started;
static int locks;
static int held;
static int unheld_picks;
static backend_instance_t *given_back;
static uint64_t given_until;

/* These replace the calls of os.h by the defines of the program. */
void os_mutex_lock([[maybe_unused]] os_mutex_t *m)
{
    locks++;
    held++;
}

void os_mutex_unlock([[maybe_unused]] os_mutex_t *m)
{
    held--;
}

uint64_t os_get_now(void)
{
    return (now);
}

void wasm_take_fuel([[maybe_unused]] backend_instance_t *i,
    [[maybe_unused]] wasm_around_t *a)
{
}

void wasm_give_fuel([[maybe_unused]] backend_instance_t *i,
    [[maybe_unused]] const wasm_around_t *a)
{
}

void wasm_arm_deadline([[maybe_unused]] backend_instance_t *i,
    [[maybe_unused]] const wasm_around_t *a)
{
}

void wasm_set_deadline(backend_instance_t *i, uint64_t until)
{
    given_back = i;
    given_until = until;
}

void wasm_pick_watch([[maybe_unused]] backend_t *b,
    [[maybe_unused]] uint64_t thread)
{
    unheld_picks += held != 1;
}

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static size_t pick(uint64_t *x, size_t n)
{
    return ((size_t)(next(x) % n));
}

static void work(void *arg)
{
    worker_t *w = arg;
    int todo = TODO_NONE;

    while (todo != TODO_QUIT) {
        todo = atomic_load(&w->todo);
        if (todo == TODO_NONE) {
            os_event_wait(w->go, WAIT);
            continue;
        }
        if (todo == TODO_START)
            wasm_arm(w->f[w->depth].i, &w->f[w->depth].a);
        if (todo == TODO_END)
            wasm_disarm(w->f[w->depth].i, &w->f[w->depth].a);
        atomic_store(&w->todo, TODO_NONE);
        os_event_set(done);
    }
}

/* Gives the thread 1 step, and waits for its end. */
static void step(worker_t *w, enum todo todo)
{
    locks = 0;
    unheld_picks = 0;
    given_back = nullptr;
    atomic_store(&w->todo, todo);
    os_event_set(w->go);
    while (atomic_load(&w->todo) != TODO_NONE)
        os_event_wait(done, WAIT);
}

/* The latest call before the frame at depth that is of the backend b, or -1. */
static int find_around(const worker_t *w, const backend_t *b)
{
    int k = w->depth - 1;

    while (k >= 0 && w->f[k].i->b != b)
        k--;
    return (k);
}

static void expect(worker_t *w, uint64_t nanos)
{
    frame_t *f = &w->f[w->depth];
    bool past = nanos > UINT64_MAX - now;
    uint64_t own = past ? UINT64_MAX : nanos ? now + nanos : 0;
    uint64_t end = 0;

    f->around = find_around(w, f->i->b);
    end = f->around >= 0 ? w->f[f->around].until : 0;
    f->until = !end || (own && own < end) ? own : end;
    f->timed = f->until && f->i->m->kind == WASM_INTERRUPTIBLE;
    f->order = ++started;
    reach[f->timed ? REACH_TIMED : REACH_FREE]++;
    reach[REACH_PAST_64] += past;
    reach[REACH_BOUND] += end && f->until == end;
    reach[REACH_FAR_END] += end && f->until != end;
    reach[REACH_OTHER_BACKEND] += w->depth && f->around != w->depth - 1;
}

/* The timed calls of the backend that run, and those that started later. */
static int count_timed(const backend_t *b, uint64_t order)
{
    int n = 0;

    for (int t = 0; t < THREADS; t++)
        for (int k = 0; k < workers[t].depth; k++)
            n += workers[t].f[k].timed && workers[t].f[k].i->b == b
                && workers[t].f[k].order > order;
    return (n);
}

static bool runs_timed(const backend_t *b, const wasm_around_t *a)
{
    for (int t = 0; t < THREADS; t++)
        for (int k = 0; k < workers[t].depth; k++)
            if (&workers[t].f[k].a == a)
                return (workers[t].f[k].timed && workers[t].f[k].i->b == b);
    return (false);
}

static int check_chain(const backend_t *b)
{
    int want = count_timed(b, 0);
    int n = 0;

    for (const wasm_around_t *a = b->running; a && n <= want; a = a->next) {
        if (!runs_timed(b, a))
            return (printf("the chain holds a call that is not a running "
                "timed call\n"), 1);
        n++;
    }
    if (n != want)
        return (printf("the chain holds %d timed calls, and %d run\n", n,
            want), 1);
    return (0);
}

static int check_step(bool timed)
{
    if (locks != timed)
        return (printf("a call that is %s took the lock %d times\n",
            timed ? "timed" : "not timed", locks), 1);
    if (held || unheld_picks)
        return (printf("the watch was given outside the lock\n"), 1);
    return (check_chain(&backends[0]) || check_chain(&backends[1]));
}

/* No timeout, a short one, or one that ends near or past the last time. */
static uint64_t pick_nanos(uint64_t *x)
{
    if (pick(x, 2))
        return (0);
    if (pick(x, 6))
        return (1 + pick(x, 1'000));
    return (UINT64_MAX - pick(x, 2 * (size_t)now));
}

static int start_one(uint64_t *x, worker_t *w)
{
    frame_t *f = &w->f[w->depth];
    const wasm_around_t *around = nullptr;
    uint64_t nanos = pick_nanos(x);

    f->i = &w->i[pick(x, BACKENDS)][pick(x, KINDS)];
    f->i->deadline = nanos;
    expect(w, nanos);
    around = f->around >= 0 ? &w->f[f->around].a : nullptr;
    step(w, TODO_START);
    w->depth++;
    if (f->a.around != around)
        return (printf("a call has another call around it than the latest "
            "of its backend\n"), 1);
    if (f->a.until != f->until || f->a.timed != f->timed)
        return (printf("a call ends at %" PRIu64 ", and it must end at %"
            PRIu64 "\n", f->a.until, f->until), 1);
    if (f->i->deadline)
        return (printf("a call left its timeout for the next call\n"), 1);
    return (check_step(f->timed));
}

static int end_one(worker_t *w)
{
    const frame_t *f = &w->f[--w->depth];
    int o = f->around;

    if (f->timed)
        reach[count_timed(f->i->b, f->order) ? REACH_MIDDLE : REACH_FIRST]++;
    while (o >= 0 && w->f[o].i != f->i)
        o = w->f[o].around;
    step(w, TODO_END);
    reach[REACH_BACK] += o >= 0;
    if (given_back != (o >= 0 ? f->i : nullptr)
        || (o >= 0 && given_until != w->f[o].until))
        return (printf("the call around a call did not get its deadline "
            "back\n"), 1);
    return (check_step(f->timed));
}

/* Runs the steps of the seed, then ends each call that still runs. */
static int check_seed(uint64_t seed)
{
    uint64_t x = seed * 0x9e3779b97f4a7c15ull + 0x2545f4914f6cdd1dull;
    int bad = 0;

    if (!x)
        x = 1;
    for (int k = 0; k < STEPS && !bad; k++) {
        worker_t *w = &workers[pick(&x, THREADS)];
        bool start = !w->depth || (w->depth < DEPTH && pick(&x, 2));

        now += pick(&x, 300);
        bad = start ? start_one(&x, w) : end_one(w);
    }
    for (int t = 0; t < THREADS; t++) {
        while (workers[t].depth) {
            workers[t].depth--;
            step(&workers[t], TODO_END);
        }
    }
    backends[0].running = nullptr;
    backends[1].running = nullptr;
    if (bad)
        printf("seed %" PRIu64 " fails\n", seed);
    return (bad);
}

static bool open_workers(void)
{
    static backend_module_t modules[KINDS] = {
        { .kind = WASM_INTERRUPTIBLE }, { .kind = WASM_INTERRUPTIBLE }, {}
    };
    bool good = (done = os_event_create()) != nullptr;

    for (int b = 0; b < BACKENDS; b++)
        good = (backends[b].wake = os_event_create()) != nullptr && good;
    for (int t = 0; t < THREADS && good; t++) {
        for (int k = 0; k < BACKENDS * KINDS; k++) {
            workers[t].i[k / KINDS][k % KINDS].b = &backends[k / KINDS];
            workers[t].i[k / KINDS][k % KINDS].m = &modules[k % KINDS];
        }
        workers[t].go = os_event_create();
        if (workers[t].go)
            workers[t].t = os_thread_start(work, &workers[t], STACK);
        good = workers[t].t != nullptr;
    }
    return (good);
}

static void close_workers(void)
{
    for (int t = 0; t < THREADS; t++) {
        if (workers[t].t) {
            step(&workers[t], TODO_QUIT);
            os_thread_join(workers[t].t);
        }
        if (workers[t].go)
            os_event_free(workers[t].go);
    }
    for (int b = 0; b < BACKENDS; b++)
        if (backends[b].wake)
            os_event_free(backends[b].wake);
    if (done)
        os_event_free(done);
}

static int reached(void)
{
    int missed = 0;

    for (int r = 0; r < REACH_COUNT; r++) {
        if (!reach[r]) {
            printf("the seeds did not reach %s\n", REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

static int rule_main(int argc, char **argv)
{
    unsigned long long seed;
    FILE *file = argc == 2 ? fopen(argv[1], "r") : nullptr;
    int seeds = 0;
    int fails = 0;

    if (!file)
        return (printf("usage: around-rules <seeds>\n"), 2);
    if (!open_workers()) {
        printf("the system gave no event or thread\n");
        fails++;
    }
    while (!fails && fscanf(file, "%llu", &seed) == 1) {
        fails += check_seed(seed);
        seeds++;
    }
    close_workers();
    fclose(file);
    if (!fails)
        fails += reached();
    printf("the calls around a call: %d seeds, %d fail\n", seeds, fails);
    return (fails != 0);
}

int main(int argc, char **argv)
{
    return (cut_main(argc, argv, rule_main));
}

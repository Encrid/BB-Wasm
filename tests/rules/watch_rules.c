/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the watchdog ticks each timed call at its end, then again each
** WASM_RETICK until the call ends, and it ticks no other call. Between 2
** ticks it sleeps until the first time at which a call needs a tick, and with
** no call it sleeps with no end.
** Usage: watch-rules <seed file>
** This program links wasm_engine.c and wasm_watch.c, and runs the loop of the
** watchdog on its 1 thread. It stands in for the lock, the clock, the event
** and the epoch. Each call has an engine of its own here, so a tick names its
** call: wasm_on_epoch protects the other calls of an engine that calls share.
** A call can start or end at each point where the watchdog does not hold the
** lock, as a call of another thread does. So each step has 1 result on each
** machine.
** Each kind of step must be reached across the seeds, else the rule fails.
*/
#include <inttypes.h>
#include <stdio.h>

#include "cut_main.h"
#include "wasm_inside.h"

constexpr int CALLS = 5;
constexpr int CHANGES = 160;
constexpr int TURNS = 20'000;
constexpr uint64_t LONGEST = 5'000'000;
constexpr uint64_t LATE = 1'500'000;

enum reach : uint8_t {
    REACH_FIRST,
    REACH_AGAIN,
    REACH_BESIDE,
    REACH_TOGETHER,
    REACH_ENDED,
    REACH_WOKEN,
    REACH_IDLE,
    REACH_NEVER,
    REACH_COUNT
};

static const char *const REACH_NAMES[REACH_COUNT] = {
    "a-first-tick", "a-later-tick", "a-tick-beside-a-call-before-its-end",
    "a-tick-of-2-calls", "a-tick-after-the-end-of-its-call",
    "a-change-while-the-watchdog-sleeps", "a-sleep-with-no-call",
    "a-call-that-never-ends-by-its-time"
};

/* A call, and what the rule expects of it. */
typedef struct {
    wasm_around_t a;
    backend_instance_t i;
    uint64_t due;
    uint32_t ticks;
    bool runs;
    bool ticked;
} call_t;

static uint32_t reach[REACH_COUNT];
static backend_t backend;
static call_t calls[CALLS];
static uint64_t now;
static uint64_t rng;
static uint64_t tick_at;
static int left;
static int turns;
static int bad;
static bool held;
static bool ticks;
static bool woken;

static size_t pick(size_t n)
{
    rng ^= rng << 13;
    rng ^= rng >> 7;
    rng ^= rng << 17;
    return ((size_t)(rng % n));
}

/* The first fault of a seed stops the watchdog. */
static void fail(const char *what, uint64_t got, uint64_t want)
{
    if (!bad)
        printf("%s: %" PRIu64 ", and it must be %" PRIu64 "\n", what, got,
            want);
    bad = 1;
    backend.quit = 1;
}

static void start_call(call_t *c)
{
    uint64_t nanos = pick(6) ? pick(LONGEST) : UINT64_MAX - now;

    c->i = (backend_instance_t){ .b = &backend,
        .engine = (wasm_engine_t *)c };
    c->a = (wasm_around_t){ .i = &c->i, .until = now + nanos, .timed = true,
        .thread = 1 + pick(3), .next = backend.running };
    c->due = c->a.until;
    c->ticked = false;
    c->runs = true;
    backend.running = &c->a;
    reach[REACH_NEVER] += c->due == UINT64_MAX;
}

static void end_call(call_t *c)
{
    wasm_around_t **at = &backend.running;

    while (*at != &c->a)
        at = &(*at)->next;
    *at = c->a.next;
    c->runs = false;
}

/* Starts or ends 1 call of another thread, and wakes the watchdog. */
static void change(void)
{
    call_t *c = &calls[pick(CALLS)];

    if (!left--) {
        backend.quit = 1;
        woken = true;
        return;
    }
    if (c->runs)
        end_call(c);
    else
        start_call(c);
    wasm_pick_watch(&backend, c->a.thread);
    woken = true;
}

/* The time that passes, and the change, while the lock is free. */
static void pass(void)
{
    if (!backend.quit && !pick(5))
        change();
    if (!pick(3))
        now += pick(LATE);
}

/* After a tick: each call past its end got 1 tick, and no other call did. */
static void check_tick(void)
{
    int due = 0;
    int early = 0;

    for (call_t *c = calls; c < calls + CALLS; c++) {
        bool want = c->runs && c->a.until <= tick_at;

        if (c->ticks != want)
            fail(want ? "the ticks of a call past its end"
                : "the ticks of a call that is not past its end", c->ticks,
                want);
        early += c->runs && !want;
        due += want;
        if (want) {
            reach[c->ticked ? REACH_AGAIN : REACH_FIRST]++;
            c->ticked = true;
            c->due = tick_at + WASM_RETICK;
        }
        c->ticks = 0;
    }
    reach[REACH_BESIDE] += due && early;
    reach[REACH_TOGETHER] += due > 1;
    reach[REACH_ENDED] += !due;
}

/* These replace the calls of os.h by the defines of the program. */
void os_mutex_lock([[maybe_unused]] os_mutex_t *m)
{
    held = true;
    if (++turns > TURNS)
        fail("the turns of the watchdog with no sleep", (uint64_t)turns,
            (uint64_t)TURNS);
}

void os_mutex_unlock([[maybe_unused]] os_mutex_t *m)
{
    held = false;
    if (ticks)
        check_tick();
    ticks = false;
    pass();
}

uint64_t os_get_now(void)
{
    if (!held) {
        pass();
        return (now);
    }
    ticks = true;
    tick_at = now;
    return (now);
}

/* The time that the watchdog must sleep now. */
static uint64_t get_sleep(void)
{
    uint64_t due = 0;

    for (const call_t *c = calls; c < calls + CALLS; c++)
        if (c->runs && (!due || c->due < due))
            due = c->due;
    if (!due)
        return (OS_FOREVER);
    return (due > now ? due - now : 0);
}

void os_event_wait([[maybe_unused]] os_event_t *e, uint64_t nanos)
{
    uint64_t want = get_sleep();

    turns = 0;
    if (woken || backend.quit) {
        woken = false;
        return;
    }
    if (nanos != want)
        fail("the sleep of the watchdog in ns", nanos, want);
    reach[REACH_IDLE] += nanos == OS_FOREVER;
    if (nanos > LONGEST || !pick(3)) {
        now += pick(nanos < LONGEST ? nanos + 1 : LONGEST);
        change();
        reach[REACH_WOKEN]++;
        woken = false;
        return;
    }
    now += nanos + (pick(2) ? pick(LATE) : 0);
}

/* The epoch of the engine of a call: its engine is the call itself. */
void wasmtime_engine_increment_epoch(const wasm_engine_t *engine)
{
    if (!held)
        fail("the locks held at a tick", 0, 1);
    ((call_t *)engine)->ticks++;
}

int wasm_fail([[maybe_unused]] backend_err_t *err,
    [[maybe_unused]] const char *what,
    [[maybe_unused]] wasmtime_error_t *error,
    [[maybe_unused]] wasm_trap_t *trap)
{
    return (-1);
}

static int check_seed(uint64_t seed)
{
    rng = seed * 0x9e3779b97f4a7c15ull + 0x2545f4914f6cdd1dull;
    if (!rng)
        rng = 1;
    backend = (backend_t){};
    for (int k = 0; k < CALLS; k++)
        calls[k] = (call_t){};
    now = 1 + pick(LONGEST);
    left = CHANGES;
    turns = 0;
    bad = 0;
    ticks = false;
    woken = false;
    wasm_watch(&backend);
    if (bad)
        printf("seed %" PRIu64 " fails\n", seed);
    return (bad);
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
        return (printf("usage: watch-rules <seeds>\n"), 2);
    while (!fails && fscanf(file, "%llu", &seed) == 1) {
        fails += check_seed(seed);
        seeds++;
    }
    fclose(file);
    if (!fails)
        fails += reached();
    printf("the ticks of the watchdog: %d seeds, %d fail\n", seeds, fails);
    return (fails != 0);
}

int main(int argc, char **argv)
{
    return (cut_main(argc, argv, rule_main));
}

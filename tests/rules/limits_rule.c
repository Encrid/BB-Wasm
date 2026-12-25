/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rules of the limits of the backend, each over seeded loads of a module.
** Usage: limits-rules <seeds>, then 1 row a line on the input:
**   work <backend>   each system call ends at its work_limit when it spins
**                    past it, and runs to its end when it does not; and the
**                    call after one that ran out of fuel, a shutdown too, has
**                    the whole of its own limit.
**   time <backend>   each init and each shutdown that spins past its timeout
**                    is interrupted, the teardown goes on, and a call that
**                    ends in time is not interrupted.
**   texts <backend>  each load that the backend refuses gives the text of its
**                    reason, and leaves nothing: no bytes, bytes of length 0,
**                    no export 'reload', and no export 'shutdown'. A load of
**                    a whole module after each refusal loads.
** <backend> is bridge_wasm, the cut build bridge_wasm_cut, or the name of a
** cut that the cut build chooses, which must fail by the claim: the host
** gives it the setting cut last, tests/rules/cut_backend.h.
** Each seed starts with forced loads that reach each edge, then seeded ones.
** Each edge must be reached across the seeds, else the rule fails.
** A spin of the time rule is a bounded loop of 2^31 turns, so a build whose
** timeout is cut ends the loop in about 1 to 4 s, and does not hang. A spin
** has a timeout of 5 to 20 ms, and each other init or shutdown has 90 s.
** An init is interrupted when its load is refused with an interrupt, in the
** call or in the instance made before it, so the time that the instance
** takes changes no claim. A build with a cut stops at its first seed that
** fails, so it runs 1 whole spin at most.
** Bridge may say fewer failed calls than there are, so the work rule claims
** each frame by the line "ran" of the module, and only the presence of the
** text of the fuel.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut_backend.h"
#include "host.h"
#include "memo.h"
#include "rows.h"

constexpr uint32_t FRAMES = 16;
constexpr int64_t SPIN_WORK = 1ll << 26;
constexpr int64_t SPIN_TIME = 1ll << 31;
constexpr int64_t IN_TIME = 90'000 * HOST_MS;
constexpr char LIMITS[] = "test:limits@0.1.0";

enum rule_reach : uint8_t {
    REACH_WORK_RAN = 0,
    REACH_WORK_FUEL,
    REACH_WORK_AFTER_FUEL,
    REACH_SHUTDOWN_AFTER_FUEL,
    REACH_INIT_INTERRUPTED,
    REACH_SHUTDOWN_INTERRUPTED,
    REACH_IN_TIME,
    REACH_TEXT_NONE,
    REACH_TEXT_EMPTY,
    REACH_TEXT_RELOAD,
    REACH_TEXT_SHUTDOWN,
    REACH_WHOLE_LOADED,
    REACH_COUNT
};

static const char *const RULE_REACH_NAMES[REACH_COUNT] = {
    "work-ran", "work-fuel", "work-after-fuel", "shutdown-after-fuel",
    "init-interrupted", "shutdown-interrupted", "in-time", "text-none",
    "text-empty", "text-reload", "text-shutdown", "whole-loaded"
};

static uint32_t rule_reach[REACH_COUNT];

typedef struct {
    uint32_t ran;
    uint32_t ran_count;
    uint32_t fuel;
    bool init_interrupted;
    bool shutdown_trapped;
    bool shutdown_interrupted;
    char refused[512];
} rule_heard_t;

typedef struct {
    int64_t init;
    int64_t shutdown;
    int64_t frames[FRAMES];
    uint32_t count;
    int64_t work_limit;
    int64_t init_timeout;
    int64_t shutdown_timeout;
} rule_load_t;

static host_t rule_host;
static const char *rule_seeds;
static char rule_backend[1024];
static uint64_t rule_seed;

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static bool has_text(const bridge_record_t *r, const char *needle)
{
    size_t n = strlen(needle);

    for (size_t i = 0; r->text && i + n <= r->len; i++) {
        if (!memcmp(r->text + i, needle, n))
            return (true);
    }
    return (false);
}

static void hear(void *ud, const bridge_record_t *r)
{
    rule_heard_t *got = ud;
    size_t len = r->len < sizeof(got->refused) - 1 ? r->len
        : sizeof(got->refused) - 1;

    if (r->len == 3 && r->text && !memcmp(r->text, "ran", 3)
        && r->arg[0] < 32) {
        got->ran |= 1u << r->arg[0];
        got->ran_count++;
    }
    got->fuel += has_text(r, "all fuel consumed")
        && !has_text(r, "shutdown");
    got->init_interrupted |= has_text(r, "did not load: its init")
        && has_text(r, "interrupt");
    got->shutdown_trapped |= has_text(r, "its shutdown trapped");
    got->shutdown_interrupted |= has_text(r,
        "its shutdown trapped: interrupt");
    if (has_text(r, "did not load: ") && r->text) {
        memcpy(got->refused, r->text, len);
        got->refused[len] = 0;
    }
}

static int fail(const char *what)
{
    memo_say("seed %llu: %s\n", (unsigned long long)rule_seed, what);
    return (1);
}

static bridge_world_t *open_world(rule_heard_t *got)
{
    *got = (rule_heard_t){};
    rule_host.backends[0].library = rule_backend;
    return (bridge_create(&rule_host.cfg, hear, got));
}

static int count_modules(bridge_world_t *w)
{
    bridge_module_info_t info[8];

    return (bridge_list_modules(w, info, 8));
}

/* Loads wlimits as the load states, and runs a frame for each frame of it. */
static int run_limits(const rule_load_t *l, rule_heard_t *got, bool *loaded)
{
    bridge_value_t items[FRAMES];
    bridge_setting_list_t list = { .item = BRIDGE_INT, .count = l->count,
        .items = items };
    bridge_setting_t s[3] = {
        { .key = "init", .kind = BRIDGE_INT, .v = { .i = l->init } },
        { .key = "shutdown", .kind = BRIDGE_INT, .v = { .i = l->shutdown } },
        { .key = "frames", .kind = BRIDGE_LIST, .v = { .l = &list } }
    };
    bridge_world_t *w = open_world(got);
    bridge_artifact_t a;
    int bad = 0;

    if (!w)
        return (fail("bridge_create refused"));
    for (uint32_t i = 0; i < l->count; i++)
        items[i].i = l->frames[i];
    host_state_wasm(&a, LIMITS, "wlimits");
    a.cfg.settings = s;
    a.cfg.setting_count = 3;
    a.cfg.max_system_failures = BRIDGE_NO_LIMIT;
    a.cfg.work_limit = l->work_limit;
    a.cfg.init_timeout = l->init_timeout;
    a.cfg.shutdown_timeout = l->shutdown_timeout;
    *loaded = !bridge_load(w, &a);
    if (*loaded)
        host_run_frames_unsaid(w, (int)l->count);
    if (*loaded && bridge_unload(w, LIMITS))
        bad = fail("the unload was refused");
    if (!bad && count_modules(w) != 0)
        bad = fail("the module stays after its unload");
    (void)bridge_destroy(w);
    return (bad);
}

static int check_work(const rule_load_t *l)
{
    rule_heard_t got;
    bool loaded;
    uint32_t want_ran = 0;
    uint32_t want_fuel = 0;

    if (run_limits(l, &got, &loaded))
        return (1);
    if (!loaded)
        return (fail("the module of the work rule did not load"));
    for (uint32_t f = 0; f < l->count; f++) {
        bool spins = l->frames[f] == SPIN_WORK;

        want_ran |= spins ? 0u : 1u << f;
        want_fuel += spins;
        rule_reach[spins ? REACH_WORK_FUEL : REACH_WORK_RAN]++;
        rule_reach[REACH_WORK_AFTER_FUEL] += !spins && f > 0
            && l->frames[f - 1] == SPIN_WORK;
    }
    rule_reach[REACH_SHUTDOWN_AFTER_FUEL] += l->count > 0
        && l->frames[l->count - 1] == SPIN_WORK;
    if (got.ran != want_ran || (got.fuel > 0) != (want_fuel > 0)
        || got.fuel > want_fuel)
        return (fail("a system call did not end at its work_limit, or did "
            "not run to its end below it"));
    if (got.shutdown_trapped)
        return (fail("the shutdown after the frames trapped"));
    return (0);
}

static void make_work(uint64_t *x, rule_load_t *l)
{
    *l = (rule_load_t){ .shutdown = (int64_t)(next(x) % 200),
        .count = 2 + (uint32_t)(next(x) % 5),
        .work_limit = 20'000 + (int64_t)(next(x) % 180'000),
        .init_timeout = BRIDGE_NO_LIMIT, .shutdown_timeout = BRIDGE_NO_LIMIT };
    for (uint32_t f = 0; f < l->count; f++)
        l->frames[f] = next(x) % 4 == 0 ? SPIN_WORK
            : (int64_t)(next(x) % 50);
}

static int seed_work(uint64_t *x)
{
    rule_load_t l;
    int bad;

    make_work(x, &l);
    l.count = 2;
    l.frames[0] = 10;
    l.frames[1] = SPIN_WORK;
    bad = check_work(&l);
    l.frames[0] = SPIN_WORK;
    l.frames[1] = 10;
    bad = bad || check_work(&l);
    make_work(x, &l);
    return (bad || check_work(&l));
}

static int seed_time(uint64_t *x)
{
    int64_t spin = (1 + (int64_t)(next(x) % 4)) * 5 * HOST_MS;
    rule_load_t l = { .count = 0, .work_limit = 10'000'000,
        .init_timeout = spin, .shutdown_timeout = IN_TIME };
    rule_heard_t got;
    bool loaded;

    l.init = SPIN_TIME;
    if (run_limits(&l, &got, &loaded))
        return (1);
    if (loaded || !got.init_interrupted)
        return (fail("an init that spins past its init_timeout was not "
            "interrupted"));
    rule_reach[REACH_INIT_INTERRUPTED]++;
    l.init = (int64_t)(next(x) % 100);
    l.init_timeout = IN_TIME;
    l.shutdown = SPIN_TIME;
    l.shutdown_timeout = spin;
    if (run_limits(&l, &got, &loaded))
        return (1);
    if (!loaded || !got.shutdown_interrupted)
        return (fail("a shutdown that spins past its shutdown_timeout was "
            "not interrupted, or its teardown stopped"));
    rule_reach[REACH_SHUTDOWN_INTERRUPTED]++;
    l.shutdown = (int64_t)(next(x) % 100);
    l.shutdown_timeout = IN_TIME;
    if (run_limits(&l, &got, &loaded))
        return (1);
    if (!loaded || got.init_interrupted || got.shutdown_trapped)
        return (fail("an init or a shutdown that ends in time was "
            "interrupted"));
    rule_reach[REACH_IN_TIME]++;
    return (0);
}

enum rule_trigger : uint8_t {
    TRIGGER_NONE = 0,
    TRIGGER_EMPTY,
    TRIGGER_RELOAD,
    TRIGGER_SHUTDOWN,
    TRIGGER_COUNT
};

/* The texts of the reasons of the backend to refuse a load. */
static const struct {
    const char *identity;
    const char *file;
    const char *text;
} TRIGGERS[TRIGGER_COUNT] = {
    { "test:ok@0.1.0", "ok", "this backend compiles a module from its bytes, "
        "and was handed none" },
    { "test:ok@0.1.0", "ok", "this backend compiles a module from its bytes, "
        "and was handed none" },
    { "test:noreload@0.1.0", "noreload", "no exported function 'reload'" },
    { "test:noshutdown@0.1.0", "noshutdown",
        "no exported function 'shutdown'" }
};

static int check_trigger(bridge_world_t *w, rule_heard_t *got,
    enum rule_trigger t)
{
    bridge_artifact_t a;
    char want[256];

    host_state_wasm(&a, TRIGGERS[t].identity, TRIGGERS[t].file);
    if (t == TRIGGER_NONE)
        a.bytes = nullptr;
    if (t <= TRIGGER_EMPTY)
        a.len = 0;
    got->refused[0] = 0;
    snprintf(want, sizeof(want), "did not load: %s", TRIGGERS[t].text);
    if (!bridge_load(w, &a) || !strstr(got->refused, want))
        return (fail("a refused load did not give the text of its reason"));
    if (count_modules(w) != 0)
        return (fail("a refused load left its module"));
    rule_reach[REACH_TEXT_NONE + t]++;
    host_state_wasm(&a, "test:ok@0.1.0", "ok");
    if (bridge_load(w, &a) || count_modules(w) != 1
        || bridge_unload(w, "test:ok@0.1.0"))
        return (fail("a whole module did not load after a refused load"));
    rule_reach[REACH_WHOLE_LOADED]++;
    return (0);
}

static int seed_texts(uint64_t *x)
{
    rule_heard_t got;
    bridge_world_t *w = open_world(&got);
    uint32_t first = (uint32_t)(next(x) % TRIGGER_COUNT);
    int bad = 0;

    if (!w)
        return (fail("bridge_create refused"));
    for (uint32_t i = 0; i < TRIGGER_COUNT && !bad; i++)
        bad = check_trigger(w, &got,
            (enum rule_trigger)((first + i) % TRIGGER_COUNT));
    for (uint32_t i = 0; i < 4 && !bad; i++)
        bad = check_trigger(w, &got,
            (enum rule_trigger)(next(x) % TRIGGER_COUNT));
    (void)bridge_destroy(w);
    return (bad);
}

static int reached(const char *part)
{
    static const uint8_t needs[3][2] = {
        { REACH_WORK_RAN, REACH_INIT_INTERRUPTED },
        { REACH_INIT_INTERRUPTED, REACH_TEXT_NONE },
        { REACH_TEXT_NONE, REACH_COUNT } };
    int p = part[0] == 'w' ? 0 : part[1] == 'i' ? 1 : 2;
    int missed = 0;

    memo_say("reach:");
    for (int r = needs[p][0]; r < needs[p][1]; r++)
        memo_say(" %s %u", RULE_REACH_NAMES[r], rule_reach[r]);
    memo_say("\n");
    for (int r = needs[p][0]; r < needs[p][1]; r++) {
        if (!rule_reach[r]) {
            memo_say("the seeds did not reach %s\n", RULE_REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

/* The path of the build of the name, beside the clean build, and the setting
** of its cut. */
static bool set_backend(const char *name)
{
    const char *path = BACKEND_PATH;
    const char *stem = strstr(path, "bridge_wasm");
    const char *cut = cut_of(name);
    int n;

    if (!stem || strchr(name, '/') || strchr(name, '\\'))
        return (false);
    rule_host.settings[HOST_SETTINGS] = (bridge_setting_t){ .key = "cut",
        .kind = BRIDGE_STRING, .v = { .s = cut } };
    rule_host.backends[0].setting_count = HOST_SETTINGS + (cut ? 1 : 0);
    n = snprintf(rule_backend, sizeof(rule_backend), "%.*s%s%s",
        (int)(stem - path), path, cut_build(name),
        stem + strlen("bridge_wasm"));
    return (n > 0 && (size_t)n < sizeof(rule_backend));
}

static int run_part(const char *part, uint64_t seed)
{
    uint64_t x = seed * 0x9E3779B97F4A7C15ull | 1u;

    rule_seed = seed;
    if (!strcmp(part, "work"))
        return (seed_work(&x));
    if (!strcmp(part, "time"))
        return (seed_time(&x));
    return (seed_texts(&x));
}

static int run(int count, char **words)
{
    static char kept[8];
    FILE *f = fopen(rule_seeds, "r");
    bool known = count == 3 && (!strcmp(words[1], "work")
        || !strcmp(words[1], "time") || !strcmp(words[1], "texts"));
    bool clean = known && !strcmp(words[2], "bridge_wasm")
        && (!kept[0] || !strcmp(kept, words[1]));
    unsigned long long seed = 0;
    uint32_t seeds = 0;
    int failed = 0;
    int status;

    if (!f || !known || !set_backend(words[2])) {
        memo_say("limits-rules: give work, time or texts, and a backend\n");
        return (f && fclose(f), 2);
    }
    if (clean && memo_again(&status))
        return (fclose(f), status);
    if (clean)
        snprintf(kept, sizeof(kept), "%s", words[1]);
    memset(rule_reach, 0, sizeof(rule_reach));
    while ((!failed || !strcmp(words[2], "bridge_wasm"))
        && fscanf(f, "%llu", &seed) == 1) {
        failed += run_part(words[1], seed);
        seeds++;
    }
    fclose(f);
    failed += reached(words[1]);
    memo_say("the %s rule: %u seeds, %d fail\n", words[1], seeds, failed);
    status = failed ? 1 : 0;
    return (clean ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    int status;

    if (argc != 2)
        return (memo_say("usage: limits-rules <seeds>\n"), 2);
    rule_seeds = argv[1];
    setvbuf(stdout, nullptr, _IONBF, 0);
    host_init(&rule_host, 0, argv);
    status = rows_run(run);
    host_free_modules();
    return (status);
}

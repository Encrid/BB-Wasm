/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: bridge_take_scratch gives the next free offset rounded up to 8, and
** moves the used length past the bytes it takes; bridge_lend gives the same
** offset and moves nothing; and each one traps exactly when the bytes do not
** fit in what is left of the scratch arena.
** Usage: scratch-rules <seeds>, then 1 row a line on the input: the name of
** the module to load, wscratch or a module of a cut.
** For each seed, 1 load learns what is left after the given settings. Then
** forced loads reach each edge: a take after an odd length, a lend then a
** take, a take of exactly what is left, a take and a lend after that, and a
** take of 1 byte more than is left. Then 4 loads of seeded ops. The module wscratch
** answers 1 sum of the offsets, or its init traps; the rule makes the same
** sum, and the same trap, in its model. Each edge must be reached across the
** seeds, else the rule fails. A module built with a check of the scratch cut
** out must fail by this claim.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "memo.h"
#include "rows.h"

constexpr uint32_t OPS = 16;
constexpr int64_t SKIP = -100000;
constexpr int64_t EXACT = 0;
constexpr int64_t OVER = -1;
constexpr uint32_t SCRATCH = 2048;
constexpr uint32_t SEEDED_LOADS = 4;

enum rule_reach : uint8_t {
    REACH_TAKE = 0,
    REACH_ALIGN,
    REACH_EXACT,
    REACH_AFTER_FULL,
    REACH_OVER,
    REACH_LEND,
    REACH_LEND_TAKE,
    REACH_LEND_OVER,
    REACH_ANSWERED,
    REACH_TRAPPED,
    REACH_COUNT
};

static const char *const RULE_REACH_NAMES[REACH_COUNT] = {
    "take", "align", "exact", "after-full", "over", "lend", "lend-then-take",
    "lend-over", "answered", "trapped"
};

static uint32_t rule_reach[REACH_COUNT];

typedef struct {
    bool answered;
    bool trapped;
    long answer;
} rule_heard_t;

typedef struct {
    bool trapped;
    uint32_t answer;
} rule_want_t;

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static const char *find_text(const bridge_record_t *r, const char *needle)
{
    size_t n = strlen(needle);

    for (size_t i = 0; r->text && i + n <= r->len; i++) {
        if (!memcmp(r->text + i, needle, n))
            return (r->text + i + n);
    }
    return (nullptr);
}

static void hear(void *ud, const bridge_record_t *r)
{
    static const char answered[] = "its init answered ";
    rule_heard_t *got = ud;
    const char *at = find_text(r, answered);
    char digits[16] = "";
    size_t n = 0;

    if (find_text(r, "its init the module failed a check: a take of the "
        "scratch arena past its room"))
        got->trapped = true;
    if (!at)
        return;
    while (n + 1 < sizeof(digits) && at + n < r->text + r->len
        && at[n] >= '0' && at[n] <= '9') {
        digits[n] = at[n];
        n++;
    }
    got->answered = n > 0;
    got->answer = strtol(digits, nullptr, 10);
}

static uint32_t align8(uint32_t r)
{
    return ((r + 7u) & ~7u);
}

/* The answer or the trap of the ops, with what is left at the start. */
static rule_want_t model(const int64_t *ops, uint32_t left)
{
    uint32_t h = 2166136261u;
    uint32_t r = 0;
    bool full = false;
    bool lent = false;

    for (uint32_t i = 0; i < OPS; i++) {
        uint32_t u = align8(r);
        uint32_t room = u > left ? 0 : left - u;
        uint32_t len = ops[i] > 0 ? (uint32_t)ops[i] : ops[i] == EXACT ? room
            : ops[i] == OVER ? room + 1u : (uint32_t)(-2 - ops[i]);
        bool lend = ops[i] < OVER;

        if (ops[i] == SKIP)
            continue;
        rule_reach[REACH_ALIGN] += ops[i] > 0 && u != r;
        rule_reach[REACH_LEND_TAKE] += ops[i] > 0 && lent;
        if (u > left || len > room) {
            rule_reach[lend ? REACH_LEND_OVER : full && ops[i] > 0
                ? REACH_AFTER_FULL : REACH_OVER]++;
            return ((rule_want_t){ .trapped = true });
        }
        rule_reach[lend ? REACH_LEND : ops[i] == EXACT ? REACH_EXACT
            : REACH_TAKE]++;
        h = (h ^ u) * 16777619u;
        lent = lend;
        full |= !lend && len == room && len > 0;
        if (!lend)
            r = u + len;
    }
    return ((rule_want_t){ .answer = (h & 0x3fffffffu) + 1u });
}

static void make_ops(uint64_t *x, int64_t *ops)
{
    uint32_t count = 1 + (uint32_t)(next(x) % 12);

    for (uint32_t i = 0; i < OPS; i++) {
        uint64_t pick = next(x) % 100;

        ops[i] = SKIP;
        if (i >= count)
            continue;
        if (pick < 70)
            ops[i] = 1 + (int64_t)(next(x) % 200);
        else if (pick < 85)
            ops[i] = -2 - (int64_t)(next(x) % 300);
        else if (pick < 97)
            ops[i] = EXACT;
        else
            ops[i] = OVER;
    }
}

static int load_ops(host_t *h, const char *module, const int64_t *ops,
    rule_heard_t *got)
{
    bridge_value_t items[OPS];
    bridge_setting_list_t list = { .item = BRIDGE_INT, .count = OPS,
        .items = items };
    bridge_setting_t s = { .key = "ops", .kind = BRIDGE_LIST,
        .v = { .l = &list } };
    bridge_artifact_t a;
    bridge_world_t *w;

    *got = (rule_heard_t){};
    w = bridge_create(&h->cfg, hear, got);
    if (!w)
        return (1);
    for (uint32_t i = 0; i < OPS; i++)
        items[i].i = ops[i];
    host_state_wasm(&a, "test:scratch@0.1.0", module);
    a.cfg.settings = &s;
    a.cfg.setting_count = 1;
    a.cfg.scratch = SCRATCH;
    (void)bridge_load(w, &a);
    (void)bridge_destroy(w);
    return (0);
}

static int check_ops(host_t *h, const char *module, uint64_t seed,
    const int64_t *ops, uint32_t left)
{
    rule_want_t want = model(ops, left);
    rule_heard_t got;

    if (load_ops(h, module, ops, &got))
        return (memo_say("seed %llu: bridge_create refused\n",
            (unsigned long long)seed), 1);
    rule_reach[want.trapped ? REACH_TRAPPED : REACH_ANSWERED]++;
    if (want.trapped && (!got.trapped || got.answered))
        return (memo_say("seed %llu: the ops ran past the room of the scratch "
            "(answer %ld)\n", (unsigned long long)seed, got.answer), 1);
    if (!want.trapped && (got.trapped || !got.answered
        || (uint32_t)got.answer != want.answer))
        return (memo_say("seed %llu: the offsets differ from the model "
            "(answer %ld, want %u, trapped %d)\n", (unsigned long long)seed,
            got.answer, want.answer, got.trapped), 1);
    return (0);
}

static int check_seed(host_t *h, const char *module, uint64_t seed)
{
    static const int64_t forced[4][OPS] = {
        { 5, 3, -9, 9, EXACT, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP,
            SKIP, SKIP, SKIP },
        { 5, 3, -9, 9, EXACT, 4, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP,
            SKIP, SKIP, SKIP },
        { 12, OVER, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP,
            SKIP, SKIP, SKIP, SKIP, SKIP },
        { EXACT, -7, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP, SKIP,
            SKIP, SKIP, SKIP, SKIP, SKIP }
    };
    int64_t ops[OPS];
    uint64_t x = seed * 0x9E3779B97F4A7C15ull | 1u;
    rule_heard_t probe;
    uint32_t left;
    int bad = 0;

    for (uint32_t i = 0; i < OPS; i++)
        ops[i] = SKIP;
    if (load_ops(h, module, ops, &probe) || !probe.answered
        || probe.answer < 1)
        return (memo_say("seed %llu: the load of no ops gave no room\n",
            (unsigned long long)seed), 1);
    left = (uint32_t)probe.answer - 1u;
    for (int f = 0; f < 4 && !bad; f++)
        bad = check_ops(h, module, seed, forced[f], left);
    for (uint32_t n = 0; n < SEEDED_LOADS && !bad; n++) {
        make_ops(&x, ops);
        bad = check_ops(h, module, seed, ops, left);
    }
    return (bad);
}

static int reached(const uint32_t *reach)
{
    int missed = 0;

    memo_say("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        memo_say(" %s %u", RULE_REACH_NAMES[r], reach[r]);
    memo_say("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!reach[r]) {
            memo_say("the seeds did not reach %s\n", RULE_REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

static host_t rule_host;
static const char *rule_seeds;

static int run(int count, char **words)
{
    FILE *f = fopen(rule_seeds, "r");
    bool clean = count == 2 && !strcmp(words[1], "wscratch");
    unsigned long long seed = 0;
    uint32_t seeds = 0;
    int fail = 0;
    int status;

    if (!f || count != 2) {
        memo_say("scratch-rules: give the name of a module\n");
        return (f && fclose(f), 2);
    }
    if (clean && memo_again(&status))
        return (fclose(f), status);
    memset(rule_reach, 0, sizeof(rule_reach));
    while (fscanf(f, "%llu", &seed) == 1) {
        fail += check_seed(&rule_host, words[1], seed);
        seeds++;
    }
    fclose(f);
    fail += reached(rule_reach);
    memo_say("the scratch takes: %u seeds, %d fail\n", seeds, fail);
    status = fail ? 1 : 0;
    return (clean ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    int status;

    if (argc != 2)
        return (memo_say("usage: scratch-rules <seeds>\n"), 2);
    rule_seeds = argv[1];
    setvbuf(stdout, nullptr, _IONBF, 0);
    host_init(&rule_host, 0, argv);
    status = rows_run(run);
    host_free_modules();
    return (status);
}

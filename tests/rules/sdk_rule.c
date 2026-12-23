/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rules of 2 calls of the SDK, on the module wsdk:
** - log: each line that a module logs at a level at or below its log_level
**   reaches the sink, in order, with that level as its severity. No line
**   above the log_level reaches it, and no line above 7.
** - room: bridge_copy_description copies the description only into a room of
**   its size or more, always gives the size, and writes no byte past the
**   room.
** Usage: sdk-rules <seeds>, then 1 row a line on the input: log <module> or
** room <module>, with the module wsdk or a module of a cut.
** For each seed, 4 loads with lines, each at a log_level of 1 to 7, and 1
** load with rooms. Each load of lines starts with a line at the log_level and
** a line above it. The load of rooms starts with the room 0 and the rooms 1
** byte short, of the size, and 1 byte over. Each log_level, each severity
** that a line reaches, and each kind of room must be reached across the
** seeds, else the rule fails. A module built with a check of the SDK cut out
** must fail by this claim.
*/
#include <stdio.h>
#include <string.h>

#include "host.h"
#include "memo.h"
#include "rows.h"

constexpr uint32_t LINES_MOST = 12;
constexpr uint32_t ROOMS_MOST = 8;
constexpr uint32_t LOADS = 4;
constexpr uint32_t LEVELS = 10;
constexpr uint32_t HEARD = 2 * LINES_MOST;

enum rule_reach : uint8_t {
    REACH_SEVERITY = 0,
    REACH_LOG_LEVEL = REACH_SEVERITY + BRIDGE_LEVEL_MOST + 1,
    REACH_DROPPED = REACH_LOG_LEVEL + BRIDGE_LEVEL_MOST,
    REACH_LOUD,
    REACH_EDGE,
    REACH_LOG_COUNT
};

enum room_reach : uint8_t {
    ROOM_NONE = 0,
    ROOM_SHORT,
    ROOM_EXACT,
    ROOM_OVER,
    ROOM_COUNT
};

static const char *const ROOM_NAMES[ROOM_COUNT] = {
    "room-0", "short", "exact", "over"
};

typedef struct {
    uint32_t count;
    uint32_t level[HEARD];
    uint32_t a0[HEARD];
    uint32_t a1[HEARD];
    uint32_t size;
    bool sized;
    bool odd;
} rule_heard_t;

typedef struct {
    bridge_setting_t s;
    bridge_setting_list_t l;
    bridge_value_t items[LINES_MOST];
    uint32_t count;
} rule_input_t;

static uint32_t log_reach[REACH_LOG_COUNT];
static uint32_t room_reach[ROOM_COUNT];

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static bool is_text(const bridge_record_t *r, const char *text)
{
    return (r->len == strlen(text) && !memcmp(r->text, text, r->len));
}

static void hear(void *ud, const bridge_record_t *r)
{
    rule_heard_t *got = ud;
    uint32_t n = got->count;

    if (is_text(r, "size")) {
        got->sized = true;
        got->size = r->arg[0];
    }
    if (!is_text(r, "line") && !is_text(r, "room"))
        return;
    if (n >= HEARD) {
        got->odd = true;
        return;
    }
    got->level[n] = r->level;
    got->a0[n] = r->arg[0];
    got->a1[n] = r->arg[1];
    got->count++;
}

static void make_list(rule_input_t *in, const char *key)
{
    in->l = (bridge_setting_list_t){ .item = BRIDGE_INT, .count = in->count,
        .items = in->items };
    in->s = (bridge_setting_t){ .key = key, .kind = BRIDGE_LIST,
        .v.l = &in->l };
}

/* A load with the given setting; false when no world can be made. */
static bool load(host_t *h, const char *module, const rule_input_t *in,
    uint8_t log_level, rule_heard_t *got)
{
    bridge_artifact_t a;
    bridge_world_t *w;

    *got = (rule_heard_t){ };
    w = bridge_create(&h->cfg, hear, got);
    if (!w)
        return (false);
    host_state_wasm(&a, "game:sdk@0.1.0", module);
    a.cfg.log_level = log_level;
    a.cfg.settings = &in->s;
    a.cfg.setting_count = 1;
    (void)bridge_load(w, &a);
    (void)bridge_run_phase(w, "update");
    (void)bridge_destroy(w);
    return (true);
}

/* Lines: the first at the log_level, the second above it, then any level. */
static uint8_t make_lines(uint64_t *x, rule_input_t *in, uint32_t load_number)
{
    uint8_t log_level = (uint8_t)(1 + load_number % BRIDGE_LEVEL_MOST);

    in->count = 2 + (uint32_t)(next(x) % (LINES_MOST - 1));
    in->items[0].i = log_level;
    in->items[1].i = log_level + 1;
    for (uint32_t i = 2; i < in->count; i++)
        in->items[i].i = (int64_t)(next(x) % LEVELS);
    make_list(in, "lines");
    log_reach[REACH_LOG_LEVEL + log_level - 1]++;
    return (log_level);
}

static int check_lines(host_t *h, const char *module, uint64_t seed,
    uint64_t *x, uint32_t load_number)
{
    rule_input_t in;
    rule_heard_t got;
    uint8_t log_level = make_lines(x, &in, load_number);
    uint32_t n = 0;

    if (!load(h, module, &in, log_level, &got))
        return (memo_say("seed %llu: bridge_create refused\n",
            (unsigned long long)seed), 1);
    for (uint32_t i = 0; i < in.count; i++) {
        uint32_t level = (uint32_t)in.items[i].i;

        log_reach[REACH_LOUD] += level > BRIDGE_LEVEL_MOST;
        log_reach[REACH_DROPPED] += level > log_level
            && level <= BRIDGE_LEVEL_MOST;
        if (level > log_level)
            continue;
        log_reach[REACH_EDGE] += level == log_level;
        log_reach[REACH_SEVERITY + level]++;
        if (n >= got.count || got.a0[n] != i || got.a1[n] != level
            || got.level[n] != level)
            return (memo_say("seed %llu: at log_level %u, the line %u of level "
                "%u is not the line %u heard\n", (unsigned long long)seed,
                log_level, i, level, n), 1);
        n++;
    }
    if (n != got.count || got.odd)
        return (memo_say("seed %llu: at log_level %u, %u lines heard, and %u "
            "are at or below it\n", (unsigned long long)seed, log_level,
            got.count, n), 1);
    return (0);
}

/* Rooms: 0, 1 byte short, the size, 1 byte over, then changes of -9 to 9. */
static void make_rooms(uint64_t *x, rule_input_t *in)
{
    static const int64_t forced[4] = { -1000000, -1, 0, 1 };

    in->count = 4 + (uint32_t)(next(x) % (ROOMS_MOST - 3));
    for (uint32_t i = 0; i < in->count; i++)
        in->items[i].i = i < 4 ? forced[i] : (int64_t)(next(x) % 19) - 9;
    make_list(in, "rooms");
}

/* What the module tells of a room: see tests/modules/wsdk.c. */
static uint32_t room_told(uint32_t size, uint32_t room)
{
    return (1u | (size <= room) << 1 | 1u << 2 | (size > room) << 3);
}

static int check_rooms(host_t *h, const char *module, uint64_t seed,
    uint64_t *x)
{
    rule_input_t in;
    rule_heard_t got;
    int64_t want;
    uint32_t room;

    make_rooms(x, &in);
    if (!load(h, module, &in, BRIDGE_LEVEL_MOST, &got))
        return (memo_say("seed %llu: bridge_create refused\n",
            (unsigned long long)seed), 1);
    if (!got.sized || !got.size || got.count != in.count || got.odd)
        return (memo_say("seed %llu: %u rooms told of %u, size %u\n",
            (unsigned long long)seed, got.count, in.count, got.size), 1);
    for (uint32_t i = 0; i < in.count; i++) {
        want = (int64_t)got.size + in.items[i].i;
        room = want < 0 ? 0 : (uint32_t)want;
        room_reach[!room ? ROOM_NONE : room < got.size ? ROOM_SHORT
            : room == got.size ? ROOM_EXACT : ROOM_OVER]++;
        if (got.a0[i] != room || got.a1[i] != room_told(got.size, room))
            return (memo_say("seed %llu: the room %u of the size %u told %x, "
                "the rule gives %x\n", (unsigned long long)seed, room,
                got.size, got.a1[i], room_told(got.size, room)), 1);
    }
    return (0);
}

static int check_seed(host_t *h, bool lines, const char *module,
    uint64_t seed)
{
    uint64_t x = seed * 0x9E3779B97F4A7C15ull | 1u;
    int bad = 0;

    if (!lines)
        return (check_rooms(h, module, seed, &x));
    for (uint32_t i = 0; i < LOADS && !bad; i++)
        bad = check_lines(h, module, seed, &x, (uint32_t)seed * LOADS + i);
    return (bad);
}

static int reached(bool lines)
{
    char name[32];
    int missed = 0;
    uint32_t count = lines ? REACH_LOG_COUNT : ROOM_COUNT;
    const uint32_t *reach = lines ? log_reach : room_reach;

    memo_say("reach:");
    for (uint32_t r = 0; r < count; r++) {
        if (!lines)
            snprintf(name, sizeof(name), "%s", ROOM_NAMES[r]);
        else if (r < REACH_LOG_LEVEL)
            snprintf(name, sizeof(name), "severity-%u", r);
        else if (r < REACH_DROPPED)
            snprintf(name, sizeof(name), "log_level-%u", r - REACH_LOG_LEVEL
                + 1);
        else
            snprintf(name, sizeof(name), "%s", r == REACH_DROPPED ? "dropped"
                : r == REACH_LOUD ? "above-7" : "at-the-log_level");
        memo_say(" %s %u", name, reach[r]);
        missed |= !reach[r];
    }
    memo_say("\n");
    if (missed)
        memo_say("the seeds did not reach each kind\n");
    return (missed);
}

static host_t rule_host;
static const char *rule_seeds;

static int run(int count, char **words)
{
    FILE *f = fopen(rule_seeds, "r");
    bool lines = count == 3 && !strcmp(words[1], "log");
    bool clean = count == 3 && !strcmp(words[2], "wsdk");
    unsigned long long seed = 0;
    uint32_t seeds = 0;
    int fail = 0;
    int status;

    if (!f || count != 3 || (!lines && strcmp(words[1], "room"))) {
        memo_say("sdk-rules: give log or room, and the name of a module\n");
        return (f && fclose(f), 2);
    }
    if (clean && memo_again(&status))
        return (fclose(f), status);
    memset(log_reach, 0, sizeof(log_reach));
    memset(room_reach, 0, sizeof(room_reach));
    while (fscanf(f, "%llu", &seed) == 1) {
        fail += check_seed(&rule_host, lines, words[2], seed);
        seeds++;
    }
    fclose(f);
    fail += reached(lines);
    memo_say("%s: %u seeds, %d fail\n", lines ? "the log lines"
        : "the described copies", seeds, fail);
    status = fail ? 1 : 0;
    return (clean ? memo_keep(status) : status);
}

int main(int argc, char **argv)
{
    int status;

    if (argc != 2)
        return (memo_say("usage: sdk-rules <seeds>\n"), 2);
    rule_seeds = argv[1];
    setvbuf(stdout, nullptr, _IONBF, 0);
    host_init(&rule_host, 0, argv);
    status = rows_run(run);
    host_free_modules();
    return (status);
}

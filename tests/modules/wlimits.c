/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_wasm.h"
#include "wasm_idle.h"

/*
** Spins as its settings state, so that the rule of tests/rules/limits_rule.c
** can compare what ended each call to its model. The setting "init" is the
** count of turns of init, "shutdown" the count of turns of shutdown, and
** "frames" a list with the count of turns of the system "work" in each frame.
** Each turn stores to a volatile, so no build drops the loop. After the turns
** of a frame, the system says "ran" and the number of the frame.
*/

constexpr uint32_t WLIMITS_FRAMES = 16;

static uint64_t bytes[64];
static volatile uint32_t turned;
static int64_t frames[WLIMITS_FRAMES];
static uint32_t frame_count;
static uint32_t frame;
static int64_t shutdown_turns;

static void turn(int64_t count)
{
    for (int64_t i = 0; i < count; i++)
        turned = (uint32_t)i;
}

static int64_t find_int(const bridge_given_copy_t *c, const char *key,
    uint32_t len)
{
    const bridge_given_t *g = bridge_find_given(c, key, len);

    return (g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0);
}

BRIDGE_EXPORT(work) int work(void)
{
    uint32_t at = frame++;

    turn(at < frame_count ? frames[at] : 0);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "ran", at, 0);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_given_copy_t c = { bytes, sizeof(bytes), 0, 0 };
    const bridge_given_t *list;
    const bridge_given_value_t *items;
    int none = 0;

    (void)bridge_copy_given(&c);
    list = bridge_find_given(&c, "frames", 6);
    if (list && list->kind == BRIDGE_GIVEN_LIST) {
        items = bridge_get_given_at(&c, list->v.list.at);
        while (frame_count < list->v.list.count
            && frame_count < WLIMITS_FRAMES) {
            frames[frame_count] = items[frame_count].i;
            frame_count++;
        }
    }
    shutdown_turns = find_int(&c, "shutdown", 8);
    turn(find_int(&c, "init", 4));
    BRIDGE_ADD_SYSTEM("work", "update", &none, 0, nullptr, 0, nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    turn(shutdown_turns);
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (0);
}

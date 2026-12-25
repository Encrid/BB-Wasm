/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_wasm.h"
#include "shield.h"
#include "wasm_idle.h"

/*
** Logs the lines and asks for the descriptions that its settings state, so
** that the rules of tests/rules/sdk_rule.c can compare what the host hears to
** the settings. Each item of the list "lines" is an index of LEVELS: init logs
** 1 line at that level for each item. Each item of the list "rooms" is a
** change of the size of the description of game:Shield: the system "rooms"
** asks for that description into each room, and tells what the copy did.
*/

constexpr uint32_t ROOM = 2048;
constexpr uint8_t BLANK = 0xA5;
constexpr uint32_t ROOMS = 16;

static const uint32_t LEVELS[10] = { 0, 1, 2, BRIDGE_LOG_ERR,
    BRIDGE_LOG_WARN, BRIDGE_LOG_NOTICE, BRIDGE_LOG_INFO, BRIDGE_LOG_DEBUG, 8,
    9 };

static uint64_t given[128];
static bridge_given_copy_t copy = { given, sizeof(given), 0, 0 };
static uint64_t bytes[ROOM / 8];
static uint64_t first[ROOM / 8];

static const bridge_given_value_t *items_of(const char *key, uint32_t len,
    uint32_t *count)
{
    const bridge_given_t *g = bridge_find_given(&copy, key, len);

    *count = 0;
    if (!g || g->kind != BRIDGE_GIVEN_LIST || g->item != BRIDGE_GIVEN_INT)
        return (nullptr);
    *count = g->v.list.count;
    return (*count ? bridge_get_given_at(&copy, g->v.list.at) : nullptr);
}

static uint32_t ask(uint32_t room)
{
    uint8_t *b = (uint8_t *)bytes;
    bridge_ask_t a = { "game:Shield", 11, 0, bytes, room };

    for (uint32_t i = 0; i < ROOM; i++)
        b[i] = BLANK;
    return (bridge_copy_description(&a));
}

/* Bit 0: the same size; 1: the copy; 2: no byte past the room; 3: no byte. */
static uint32_t told(uint32_t size, uint32_t got, uint32_t room)
{
    const uint8_t *b = (const uint8_t *)bytes;
    const uint8_t *f = (const uint8_t *)first;
    uint32_t copied = size != 0;
    uint32_t past = 1;
    uint32_t none = 1;

    for (uint32_t i = 0; i < size; i++)
        copied &= b[i] == f[i];
    for (uint32_t i = 0; i < ROOM; i++) {
        none &= b[i] == BLANK;
        past &= i < room || b[i] == BLANK;
    }
    return ((got == size) | copied << 1 | past << 2 | none << 3);
}

/*
** Each ask comes before each log: a line puts its text in the scratch arena,
** and the offsets of a description count from the scratch arena. So each
** copy, and the first, starts at the same place.
*/
BRIDGE_EXPORT(rooms) int rooms(void)
{
    uint32_t count;
    const bridge_given_value_t *v = items_of("rooms", 5, &count);
    uint32_t room[ROOMS];
    uint32_t flags[ROOMS];
    uint32_t size;
    int64_t want;

    count = count < ROOMS ? count : ROOMS;
    size = count ? ask(ROOM - 64) : 0;
    for (uint32_t i = 0; i < ROOM / 8; i++)
        first[i] = bytes[i];
    for (uint32_t i = 0; i < count && size; i++) {
        want = (int64_t)size + v[i].i;
        room[i] = want < 0 ? 0 : want > ROOM - 64 ? ROOM - 64
            : (uint32_t)want;
        flags[i] = told(size, ask(room[i]), room[i]);
    }
    if (count)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "size", size, 0);
    for (uint32_t i = 0; i < count && size; i++)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "room", room[i], flags[i]);
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    uint32_t count;
    const bridge_given_value_t *v;

    BRIDGE_COMPONENT("game:Shield", shield_t, BRIDGE_DELETE, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
    (void)bridge_copy_given(&copy);
    v = items_of("lines", 5, &count);
    for (uint32_t i = 0; i < count; i++)
        BRIDGE_LOG(LEVELS[(uint64_t)v[i].i % 10], "line", i,
            (uint32_t)v[i].i);
    BRIDGE_ADD_SYSTEM("rooms", "update", nullptr, 0, nullptr, 0, nullptr, 0);
    return (0);
}

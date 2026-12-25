/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "game.h"

BRIDGE_MODULE;

static uint32_t weight;
static uint32_t seed;

[[gnu::noinline]] static uint32_t place_of_room(void)
{
    volatile uint8_t room[64];

    room[0] = 1;
    return ((uint32_t)(uintptr_t)room + room[0] - 1u);
}

/*
** Each slice gives where its room on the stack is. Each call returns the
** stack pointer to its start, so a worker gives the place of slice 0. FALL
** adds the system fall, which traps with a frame on the stack. The backend
** puts the exported stack pointer back after the trap. stacked-open does not
** export it, so the backend refuses each later call of the instance, and the
** stack does not get lower at each trap. Each slice also
** gives the seed that init wrote into the own memory: a worker has it only
** from the copy. LATE writes the seed in act, after the copy, so only slice 0
** has it.
*/
BRIDGE_FUNC(walk)
{
    uint32_t slice = bridge_get_slice().slice;

    BRIDGE_LOG(BRIDGE_LOG_INFO, "stack of slice", slice, place_of_room());
    BRIDGE_LOG(BRIDGE_LOG_INFO, "seed of slice", slice, seed);
    return (0);
}

BRIDGE_FUNC(fall)
{
    volatile uint8_t room[64];

    room[0] = 1;
    BRIDGE_LOG(BRIDGE_LOG_INFO, "fall at", (uint32_t)(uintptr_t)room, room[0]);
    __builtin_trap();
}

BRIDGE_FUNC(act)
{
    marked_t v = { 1 };

    if (LATE)
        seed = 7;
    for (uint32_t i = 0; i < 4; i++)
        BRIDGE_ATTACH(BRIDGE_SPAWN(), weight, v);
    return (0);
}

BRIDGE_FUNC(init)
{
    bridge_term_t heavy[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    seed = LATE ? 0 : 7;
    weight = BRIDGE_COMPONENT("game:Weight", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    heavy[0].slot = weight;
    (void)BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, &weight, 1, nullptr, 0);
    if (FALL)
        (void)BRIDGE_ADD_SYSTEM("fall", "act", nullptr, 0, nullptr, 0,
            nullptr, 0);
    (void)BRIDGE_ADD_SYSTEM_AS("walk", "walk", heavy, 1, nullptr, 0, nullptr,
        0, BRIDGE_IDLE_RUN, BRIDGE_RUN_SPLIT);
    return (0);
}

BRIDGE_FUNC(reload)
{
    return (0);
}

BRIDGE_FUNC(shutdown)
{
    return (0);
}

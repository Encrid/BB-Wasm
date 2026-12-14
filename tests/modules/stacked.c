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

[[gnu::noinline]] static uint32_t place_one_deeper(void)
{
    volatile uint8_t pad[64];

    pad[0] = 0;
    return (place_of_room() + pad[0]);
}

/*
** Each slice gives where its room on the stack is. A worker that starts at
** the stack pointer of the module gives the place of slice 0. DEEPER moves
** the room of slice 1 one frame down, as a worker with another stack pointer
** would. Each slice also gives the seed that init wrote into the own memory:
** a worker has it only from the copy. DEEPER writes no seed, as a worker
** without the copy would read.
*/
BRIDGE_FUNC(walk)
{
    uint32_t slice = bridge_get_slice().slice;
    uint32_t place = DEEPER && slice ? place_one_deeper() : place_of_room();

    BRIDGE_LOG(BRIDGE_LOG_INFO, "stack of slice", slice, place);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "seed of slice", slice, seed);
    return (0);
}

BRIDGE_FUNC(act)
{
    marked_t v = { 1 };

    for (uint32_t i = 0; i < 4; i++)
        BRIDGE_ATTACH(BRIDGE_SPAWN(), weight, v);
    return (0);
}

BRIDGE_FUNC(init)
{
    bridge_term_t heavy[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    seed = DEEPER ? 0 : 7;
    weight = BRIDGE_COMPONENT("game:Weight", marked_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    heavy[0].slot = weight;
    (void)BRIDGE_ADD_SYSTEM("act", "act", nullptr, 0, &weight, 1, nullptr, 0);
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

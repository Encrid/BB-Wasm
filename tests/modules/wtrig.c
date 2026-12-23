/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_wasm.h"
#include "game.h"
#include "wasm_idle.h"

/*
** Does the steps of the setting 'steps', each in its frame, and says what its
** 2 observers read of their triggers, so that the rule of
** tests/rules/triggers.c can compare it to its model.
** A step is frame * 256 + entity * 4 + kind: the kind 1 attaches game:Marked,
** 2 detaches it, and 3 destroys the entity.
** The observer 'all' hears each event, and the observer 'left' only a leave.
** Each call says 'seen', the count of its triggers and 1 sum of them. Each
** trigger adds the index of its id in the spawned entities, its events, and
** 1 when the table of the entity holds game:Marked, 0 when it does not, or 2
** when the entity is dead.
** The setting 'probe' 1 asks 'all' for the trigger at its count, and 2 asks
** for the list past the last observer. Each must trap: after it, the module
** says 'untrapped'.
*/

constexpr uint32_t TRIG_ENTITIES = 16;

static uint64_t bytes[512];
static const bridge_given_value_t *steps;
static uint32_t step_count;
static int64_t probe;
static uint64_t ids[TRIG_ENTITIES];
static uint32_t marked;
static uint32_t on_all;
static uint32_t on_left;
static uint32_t frame;

static uint32_t mix(uint32_t h, uint32_t v)
{
    for (uint32_t i = 0; i < 4; i++)
        h = (h ^ ((v >> (8 * i)) & 0xffu)) * 16777619u;
    return (h);
}

/* The index of the id in the spawned entities, or TRIG_ENTITIES. */
static uint32_t find_index(uint64_t id)
{
    uint32_t i = 0;

    while (i < TRIG_ENTITIES && ids[i] != id)
        i++;
    return (i);
}

static uint32_t hash_trigger(uint32_t trigger)
{
    uint64_t id = bridge_get_trigger_id(trigger);
    uint32_t held = 2;
    uint32_t h = 2166136261u;

    if (bridge_is_alive(id))
        held = (uint32_t)bridge_has_column(marked,
            bridge_get_entity_table(bridge_get_location(id)));
    h = mix(h, find_index(id));
    h = mix(h, bridge_get_trigger_events(trigger));
    return (mix(h, held));
}

static void say_seen(uint32_t observer)
{
    uint32_t count = bridge_get_trigger_count(observer);
    uint32_t sum = 0;

    for (uint32_t i = 0; i < count; i++)
        sum += hash_trigger(bridge_get_trigger(observer, i));
    BRIDGE_LOG(BRIDGE_LOG_INFO, "seen", count, sum);
}

BRIDGE_EXPORT(all) int all(void)
{
    say_seen(on_all);
    if (probe == 1)
        (void)bridge_get_trigger(on_all, bridge_get_trigger_count(on_all));
    if (probe == 2)
        (void)bridge_get_trigger_count(on_left + 1u);
    if (probe)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "untrapped", (uint32_t)probe, 0);
    return (0);
}

BRIDGE_EXPORT(left) int left(void)
{
    say_seen(on_left);
    return (0);
}

static void do_step(uint32_t step)
{
    uint64_t id = ids[(step >> 2) & (TRIG_ENTITIES - 1u)];
    marked_t m = { frame + 1u };

    if ((step & 3u) == 1u)
        BRIDGE_ATTACH(id, marked, m);
    else if ((step & 3u) == 2u)
        bridge_detach(id, marked);
    else
        bridge_destroy(id);
}

BRIDGE_EXPORT(act) int act(void)
{
    for (uint32_t i = 0; i < step_count; i++) {
        if ((uint32_t)steps[i].i >> 8 == frame)
            do_step((uint32_t)steps[i].i);
    }
    frame++;
    return (0);
}

static void read_settings(const bridge_given_copy_t *c)
{
    const bridge_given_t *s = bridge_find_given(c, "steps", 5);
    const bridge_given_t *p = bridge_find_given(c, "probe", 5);

    if (s && s->kind == BRIDGE_GIVEN_LIST && s->v.list.count) {
        steps = bridge_get_given_at(c, s->v.list.at);
        step_count = s->v.list.count;
    }
    if (p && p->kind == BRIDGE_GIVEN_INT)
        probe = p->v.i;
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_given_copy_t c = { bytes, sizeof(bytes), 0, 0 };
    bridge_term_t terms[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    int none = 0;

    (void)bridge_copy_given(&c);
    read_settings(&c);
    marked = BRIDGE_COMPONENT("game:Marked", marked_t, BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    terms[0].slot = marked;
    BRIDGE_ADD_SYSTEM("act", "update", &none, 0, &marked, 1, nullptr, 0);
    on_all = BRIDGE_OBSERVER("all",
        BRIDGE_ON_ENTER | BRIDGE_ON_ATTACH | BRIDGE_ON_LEAVE, terms, 1,
        nullptr, 0, nullptr, 0);
    on_left = BRIDGE_OBSERVER("left", BRIDGE_ON_LEAVE, terms, 1, nullptr, 0,
        nullptr, 0);
    for (uint32_t i = 0; i < TRIG_ENTITIES; i++)
        ids[i] = bridge_spawn();
    return (0);
}

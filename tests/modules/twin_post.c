/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin.h"

    #define HIT_FIELDS { uint32_t who; uint32_t damage; }

BRIDGE_SCHEMA_STRUCT_TYPE(hit_t, HIT_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(hit_t, HIT_FIELDS);

BRIDGE_MODULE;

static uint32_t hit;
static uint32_t ping;
static uint32_t heard;
static uint32_t pinged;
static uint32_t frame;
static int64_t probe;

static void send_hits(uint32_t count, uint32_t first)
{
    hit_t h = { probe == 20 ? 8u : 7u, 0 };

    for (uint32_t i = 0; i < count; i++) {
        h.damage = first + i;
        BRIDGE_SEND(hit, h);
    }
}

BRIDGE_FUNC(shoot)
{
    uint32_t odd = 5;

    frame++;
    if (frame == 1)
        send_hits(3, 1);
    if (frame == 3)
        send_hits(2, 10);
    if (frame == 1 && probe == 1)
        BRIDGE_SEND(hit, odd);
    if (frame == 1 && probe == 3)
        BRIDGE_SEND(99u, odd);
    return (0);
}

BRIDGE_FUNC(hear)
{
    uint32_t count = BRIDGE_MESSAGES(heard);
    uint32_t sum = 0;
    uint32_t who = 0;

    for (uint32_t i = 0; i < count; i++) {
        sum += BRIDGE_MESSAGE_GET(hit_t, heard, i).damage;
        who = BRIDGE_MESSAGE_GET(hit_t, heard, i).who;
    }
    if (probe == 2)
        (void)BRIDGE_MESSAGE_GET(hit_t, heard, count);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "heard", count, sum + who * 100u);
    BRIDGE_SEND_ZEROED(ping);
    if (probe == 21)
        BRIDGE_SEND_ZEROED(ping);
    return (0);
}

BRIDGE_FUNC(pong)
{
    BRIDGE_LOG(BRIDGE_LOG_INFO, "pinged", BRIDGE_MESSAGES(pinged), 0);
    return (0);
}

static void declare_all(void)
{
    uint32_t sent[2];
    bridge_term_t t[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};

    hit = BRIDGE_COMPONENT("game:Hit", hit_t, BRIDGE_DELETE, BRIDGE_MESSAGE,
        BRIDGE_ON_DESTROY_REMOVE);
    ping = BRIDGE_DECLARE_TAG("game:Ping", BRIDGE_DELETE, BRIDGE_MESSAGE,
        BRIDGE_ON_DESTROY_REMOVE);
    sent[0] = hit;
    sent[1] = ping;
    (void)BRIDGE_ADD_SYSTEM("shoot", "shoot", nullptr, 0, sent, 1, nullptr,
        0);
    t[0].slot = hit;
    heard = BRIDGE_OBSERVER("hear", BRIDGE_ON_MESSAGE, t, 1, &sent[1], 1,
        nullptr, 0);
    t[0].slot = ping;
    pinged = BRIDGE_OBSERVER("pong", BRIDGE_ON_MESSAGE, t, 1, nullptr, 0,
        nullptr, 0);
}

BRIDGE_FUNC(init)
{
    uint64_t room[16];
    bridge_given_copy_t c = { room, sizeof(room), 0, 0 };
    const bridge_given_t *g;

    BRIDGE_COPY_GIVEN(&c);
    g = BRIDGE_FIND_GIVEN(&c, "probe");
    probe = g && g->kind == BRIDGE_GIVEN_INT ? g->v.i : 0;
    frame = 0;
    declare_all();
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

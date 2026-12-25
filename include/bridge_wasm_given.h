/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_GIVEN_H
    #define BRIDGE_WASM_GIVEN_H

    #if defined(BRIDGE_GIVEN_CUT_NONE) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_NONE is a cut of a test build only"
    #endif
    #if defined(BRIDGE_GIVEN_CUT_TEXT) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_TEXT is a cut of a test build only"
    #endif
    #if defined(BRIDGE_GIVEN_CUT_LIST) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_LIST is a cut of a test build only"
    #endif
    #if defined(BRIDGE_GIVEN_CUT_EMPTY) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_EMPTY is a cut of a test build only"
    #endif
    #if defined(BRIDGE_GIVEN_CUT_ITEM) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_ITEM is a cut of a test build only"
    #endif
    #if defined(BRIDGE_GIVEN_CUT_VALUE) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_VALUE is a cut of a test build only"
    #endif
    #if defined(BRIDGE_GIVEN_CUT_ROOM) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_ROOM is a cut of a test build only"
    #endif
    #if defined(BRIDGE_GIVEN_CUT_ROOM_EDGE) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_ROOM_EDGE is a cut of a test build only"
    #endif
    #if defined(BRIDGE_GIVEN_CUT_KEY) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_GIVEN_CUT_KEY is a cut of a test build only"
    #endif

    #include "bridge_wasm_acc.h"

    #ifdef BRIDGE_GIVEN_CUT_NONE
constexpr bool BRIDGE_GIVEN_NO_NONE = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_NONE = false;
    #endif
    #ifdef BRIDGE_GIVEN_CUT_TEXT
constexpr bool BRIDGE_GIVEN_NO_TEXT = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_TEXT = false;
    #endif
    #ifdef BRIDGE_GIVEN_CUT_LIST
constexpr bool BRIDGE_GIVEN_NO_LIST = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_LIST = false;
    #endif
    #ifdef BRIDGE_GIVEN_CUT_EMPTY
constexpr bool BRIDGE_GIVEN_NO_EMPTY = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_EMPTY = false;
    #endif
    #ifdef BRIDGE_GIVEN_CUT_ITEM
constexpr bool BRIDGE_GIVEN_NO_ITEM = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_ITEM = false;
    #endif
    #ifdef BRIDGE_GIVEN_CUT_VALUE
constexpr bool BRIDGE_GIVEN_NO_VALUE = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_VALUE = false;
    #endif
    #ifdef BRIDGE_GIVEN_CUT_ROOM
constexpr bool BRIDGE_GIVEN_NO_ROOM = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_ROOM = false;
    #endif
    #ifdef BRIDGE_GIVEN_CUT_ROOM_EDGE
constexpr bool BRIDGE_GIVEN_NO_ROOM_EDGE = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_ROOM_EDGE = false;
    #endif
    #ifdef BRIDGE_GIVEN_CUT_KEY
constexpr bool BRIDGE_GIVEN_NO_KEY = true;
    #else
constexpr bool BRIDGE_GIVEN_NO_KEY = false;
    #endif

typedef struct {
    void *to;
    uint32_t room;
    uint32_t at;
    uint32_t count;
} bridge_given_copy_t;

static inline uint32_t bridge_end_given(uint32_t last)
{
    uint32_t kind = acc_get_own_32(last + offsetof(bridge_given_t, kind));
    uint32_t v = last + (uint32_t)offsetof(bridge_given_t, v);
    uint32_t count = acc_get_own_32(v + 4u);
    uint32_t item = v;

    if (kind == BRIDGE_GIVEN_LIST && !BRIDGE_GIVEN_NO_LIST
        && (count || BRIDGE_GIVEN_NO_EMPTY)
        && (acc_get_own_32(last + offsetof(bridge_given_t, item))
        == BRIDGE_GIVEN_TEXT || BRIDGE_GIVEN_NO_ITEM))
        item = acc_get_own_32(v) + (count - 1u) * 8u;
    if ((kind == BRIDGE_GIVEN_TEXT && !BRIDGE_GIVEN_NO_TEXT) || item != v
        || (BRIDGE_GIVEN_NO_VALUE && kind != BRIDGE_GIVEN_LIST))
        return (acc_get_own_32(item) + acc_get_own_32(item + 4u));
    return (acc_get_own_32(last) + acc_get_own_32(last + 4u));
}

static inline uint32_t bridge_copy_given(bridge_given_copy_t *c)
{
    uint32_t count = BRIDGE_HEADER(setting_count);
    uint32_t size = 0;

    c->at = BRIDGE_HEADER(settings);
    c->count = 0;
    if (count || BRIDGE_GIVEN_NO_NONE)
        size = bridge_end_given(c->at + (count - 1u)
            * (uint32_t)sizeof(bridge_given_t)) - c->at;
    if (size && (size <= c->room || BRIDGE_GIVEN_NO_ROOM)
        && (size < c->room || !BRIDGE_GIVEN_NO_ROOM_EDGE)) {
        acc_copy_from_private(c->to, c->at, size);
        c->count = count;
    }
    return (size);
}

static inline const void *bridge_get_given_at(const bridge_given_copy_t *c,
    uint32_t at)
{
    return ((const uint8_t *)c->to + (at - c->at));
}

static inline bool bridge_is_given_key(const bridge_given_copy_t *c,
    const bridge_given_t *g, const char *key, uint32_t key_len)
{
    const char *has = bridge_get_given_at(c, g->key);
    uint32_t i = 0;

    if (g->key_len != key_len)
        return (false);
    while (i < key_len && (has[i] == key[i] || BRIDGE_GIVEN_NO_KEY))
        i++;
    return (i == key_len);
}

static inline const bridge_given_t *bridge_find_given(
    const bridge_given_copy_t *c, const char *key, uint32_t key_len)
{
    const bridge_given_t *list = c->to;

    for (uint32_t i = 0; i < c->count; i++) {
        if (bridge_is_given_key(c, &list[i], key, key_len))
            return (&list[i]);
    }
    return (nullptr);
}

#endif

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_OBSERVER_H
    #define BRIDGE_WASM_OBSERVER_H

    #if defined(BRIDGE_TRIGGER_CUT_LIST_BOUND) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_TRIGGER_CUT_LIST_BOUND is a cut of a test build only"
    #endif
    #if defined(BRIDGE_TRIGGER_CUT_LIST) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_TRIGGER_CUT_LIST is a cut of a test build only"
    #endif
    #if defined(BRIDGE_TRIGGER_CUT_BOUND) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_TRIGGER_CUT_BOUND is a cut of a test build only"
    #endif
    #if defined(BRIDGE_TRIGGER_CUT_EACH) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_TRIGGER_CUT_EACH is a cut of a test build only"
    #endif
    #if defined(BRIDGE_TRIGGER_CUT_ID) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_TRIGGER_CUT_ID is a cut of a test build only"
    #endif
    #if defined(BRIDGE_TRIGGER_CUT_EVENTS) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_TRIGGER_CUT_EVENTS is a cut of a test build only"
    #endif

    #include "bridge_wasm_acc.h"

    #ifdef BRIDGE_TRIGGER_CUT_LIST_BOUND
constexpr bool BRIDGE_TRIGGER_NO_LIST_BOUND = true;
    #else
constexpr bool BRIDGE_TRIGGER_NO_LIST_BOUND = false;
    #endif
    #ifdef BRIDGE_TRIGGER_CUT_LIST
constexpr bool BRIDGE_TRIGGER_NO_LIST = true;
    #else
constexpr bool BRIDGE_TRIGGER_NO_LIST = false;
    #endif
    #ifdef BRIDGE_TRIGGER_CUT_BOUND
constexpr bool BRIDGE_TRIGGER_NO_BOUND = true;
    #else
constexpr bool BRIDGE_TRIGGER_NO_BOUND = false;
    #endif
    #ifdef BRIDGE_TRIGGER_CUT_EACH
constexpr bool BRIDGE_TRIGGER_NO_EACH = true;
    #else
constexpr bool BRIDGE_TRIGGER_NO_EACH = false;
    #endif
    #ifdef BRIDGE_TRIGGER_CUT_ID
constexpr bool BRIDGE_TRIGGER_NO_ID = true;
    #else
constexpr bool BRIDGE_TRIGGER_NO_ID = false;
    #endif
    #ifdef BRIDGE_TRIGGER_CUT_EVENTS
constexpr bool BRIDGE_TRIGGER_NO_EVENTS = true;
    #else
constexpr bool BRIDGE_TRIGGER_NO_EVENTS = false;
    #endif

static inline uint32_t bridge_get_list(uint32_t observer)
{
    uint32_t at = BRIDGE_HEADER(observers);

    if (observer >= (BRIDGE_HEADER(column_base) - at) / sizeof(bridge_list_t)
        && !BRIDGE_TRIGGER_NO_LIST_BOUND)
        bridge_check_failed(BRIDGE_CHECK_OBSERVER);
    return (at + (BRIDGE_TRIGGER_NO_LIST ? 0u : observer)
        * (uint32_t)sizeof(bridge_list_t));
}

static inline uint32_t bridge_get_trigger_count(uint32_t observer)
{
    return (acc_get_own_32(bridge_get_list(observer)));
}

static inline uint32_t bridge_get_trigger(uint32_t observer, uint32_t i)
{
    uint32_t at = bridge_get_list(observer);

    if (i >= acc_get_own_32(at) && !BRIDGE_TRIGGER_NO_BOUND)
        bridge_check_failed(BRIDGE_CHECK_TRIGGER);
    return (acc_get_own_32(at + 4u) + (BRIDGE_TRIGGER_NO_EACH ? 0u : i)
        * (uint32_t)sizeof(bridge_trigger_t));
}

static inline uint64_t bridge_get_trigger_id(uint32_t trigger)
{
    uint32_t at = trigger + (uint32_t)offsetof(bridge_trigger_t, id);

    if (BRIDGE_TRIGGER_NO_ID)
        return (acc_get_own_32(at));
    return (acc_get_own_64(at));
}

static inline uint32_t bridge_get_trigger_events(uint32_t trigger)
{
    return (acc_get_own_32(trigger + (BRIDGE_TRIGGER_NO_EVENTS ? 0u
        : (uint32_t)offsetof(bridge_trigger_t, events))));
}

#endif

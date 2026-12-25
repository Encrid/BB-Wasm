/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_LOG_H
    #define BRIDGE_WASM_LOG_H

    #if defined(BRIDGE_LOG_CUT_LEVEL) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_LOG_CUT_LEVEL is a cut of a test build only"
    #endif
    #if defined(BRIDGE_LOG_CUT_EDGE) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_LOG_CUT_EDGE is a cut of a test build only"
    #endif
    #if defined(BRIDGE_LOG_CUT_SEVERITY) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_LOG_CUT_SEVERITY is a cut of a test build only"
    #endif

    #include "bridge_wasm_scratch.h"

    #ifdef BRIDGE_LOG_CUT_LEVEL
constexpr bool BRIDGE_LOG_NO_LEVEL = true;
    #else
constexpr bool BRIDGE_LOG_NO_LEVEL = false;
    #endif
    #ifdef BRIDGE_LOG_CUT_EDGE
constexpr bool BRIDGE_LOG_NO_EDGE = true;
    #else
constexpr bool BRIDGE_LOG_NO_EDGE = false;
    #endif
    #ifdef BRIDGE_LOG_CUT_SEVERITY
constexpr bool BRIDGE_LOG_NO_SEVERITY = true;
    #else
constexpr bool BRIDGE_LOG_NO_SEVERITY = false;
    #endif

    #define BRIDGE_LOG(level, text, a0, a1) \
        bridge_log(level, &(bridge_line_t){ text, BRIDGE_TEXT_BYTES(text), \
            a0, a1 })
    #define BRIDGE_RECORD(field) \
        ((uint32_t)offsetof(bridge_log_record_t, field))

typedef struct {
    const char *text;
    uint32_t len;
    uint32_t a0;
    uint32_t a1;
} bridge_line_t;

static inline bool bridge_is_log_kept(uint32_t level)
{
    return (BRIDGE_LOG_NO_LEVEL
        || level + (uint32_t)BRIDGE_LOG_NO_EDGE <= BRIDGE_HEADER(log_level));
}

static inline uint32_t bridge_log_observer(uint32_t level)
{
    return ((BRIDGE_HEADER(observer) & 0xffu)
        | (BRIDGE_LOG_NO_SEVERITY ? 0u : (level & 0xffu) << 8));
}

static inline void bridge_log(uint32_t level, const bridge_line_t *line)
{
    constexpr uint32_t size = sizeof(bridge_log_record_t);
    uint32_t head;
    uint32_t at;

    if (!bridge_is_log_kept(level))
        return;
    head = BRIDGE_HEADER(ring_head);
    acc_set_own_32(offsetof(bridge_header_t, ring_head), head + 1u);
    if (head - BRIDGE_HEADER(ring_tail) >= BRIDGE_HEADER(ring_len))
        return;
    at = BRIDGE_HEADER(ring) + (head % BRIDGE_HEADER(ring_len)) * size;
    acc_set_own_32(at + BRIDGE_RECORD(barriers), BRIDGE_HEADER(barriers));
    acc_set_own_32(at + BRIDGE_RECORD(place), BRIDGE_HEADER(place));
    acc_set_own_32(at + BRIDGE_RECORD(system), BRIDGE_HEADER(system));
    acc_set_own_32(at + BRIDGE_RECORD(observer), bridge_log_observer(level));
    acc_set_own_32(at + BRIDGE_RECORD(text), bridge_put(line->text, line->len));
    acc_set_own_32(at + BRIDGE_RECORD(len), line->len);
    acc_set_own_32(at + BRIDGE_RECORD(arg[0]), line->a0);
    acc_set_own_32(at + BRIDGE_RECORD(arg[1]), line->a1);
}

#endif

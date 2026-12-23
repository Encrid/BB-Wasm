/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_SLICE_H
    #define BRIDGE_WASM_SLICE_H

    #if defined(BRIDGE_SLICE_CUT_PAST) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_SLICE_CUT_PAST is a cut of a test build only"
    #endif
    #if defined(BRIDGE_SLICE_CUT_ZERO) && !defined(BB_WASM_TEST_BUILD)
        #error "BRIDGE_SLICE_CUT_ZERO is a cut of a test build only"
    #endif

    #include "bridge_wasm_acc.h"

    #ifdef BRIDGE_SLICE_CUT_PAST
constexpr bool BRIDGE_SLICE_NO_PAST = true;
    #else
constexpr bool BRIDGE_SLICE_NO_PAST = false;
    #endif
    #ifdef BRIDGE_SLICE_CUT_ZERO
constexpr bool BRIDGE_SLICE_ZERO_ALL = true;
    #else
constexpr bool BRIDGE_SLICE_ZERO_ALL = false;
    #endif

static inline bridge_slice_t bridge_get_slice(void)
{
    uint32_t packed;
    bridge_slice_t s = { 0, 1 };

    if (BRIDGE_HEADER(size) != BRIDGE_HEADER_SPLIT)
        return (s);
    packed = acc_get_own_32(BRIDGE_SLICE_AT);
    s.slice = (uint16_t)packed;
    s.slices = (uint16_t)(packed >> 16);
    if (!s.slices && BRIDGE_SLICE_ZERO_ALL)
        return ((bridge_slice_t){ 0, 1 });
    if (!s.slices || (s.slice >= s.slices && !BRIDGE_SLICE_NO_PAST))
        return ((bridge_slice_t){ 0, 0 });
    return (s);
}

static inline uint32_t bridge_slice_first(uint32_t rows)
{
    bridge_slice_t s = bridge_get_slice();

    if (!s.slices)
        return (0);
    return ((uint32_t)((uint64_t)rows * s.slice / s.slices));
}

static inline uint32_t bridge_slice_end(uint32_t rows)
{
    bridge_slice_t s = bridge_get_slice();

    if (!s.slices)
        return (0);
    return ((uint32_t)((uint64_t)rows * (s.slice + 1u) / s.slices));
}

#endif

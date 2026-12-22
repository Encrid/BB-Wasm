/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_BACKENDS_WASM_CUTS_H
    #define BRIDGE_BACKENDS_WASM_CUTS_H

    #if (defined(WASM_CUT_NO_RESTORE) || defined(WASM_CUT_NO_LOWER) \
        || defined(WASM_CUT_STACK_OLD) || defined(WASM_CUT_SAVE_ONCE) \
        || defined(WASM_CUT_HEADER_SIZE)) && !defined(WASM_TEST_BUILD)
        #error WASM_CUT_* is for the test builds of BB-Wasm only
    #endif
    #ifdef WASM_CUT_NO_RESTORE
constexpr bool WASM_NO_RESTORE = true;
    #else
constexpr bool WASM_NO_RESTORE = false;
    #endif
    #ifdef WASM_CUT_NO_LOWER
constexpr bool WASM_NO_LOWER = true;
    #else
constexpr bool WASM_NO_LOWER = false;
    #endif
    #ifdef WASM_CUT_STACK_OLD
constexpr bool WASM_STACK_OLD = true;
    #else
constexpr bool WASM_STACK_OLD = false;
    #endif
    #ifdef WASM_CUT_SAVE_ONCE
constexpr bool WASM_SAVE_ONCE = true;
    #else
constexpr bool WASM_SAVE_ONCE = false;
    #endif
    #ifdef WASM_CUT_HEADER_SIZE
constexpr bool WASM_ANY_HEADER = true;
    #else
constexpr bool WASM_ANY_HEADER = false;
    #endif

#endif

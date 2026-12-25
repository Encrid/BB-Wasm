/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_BACKENDS_WASM_INSIDE_H
    #define BRIDGE_BACKENDS_WASM_INSIDE_H

    #if defined(WASM_CUT_NO_RESTORE) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_RESTORE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_LOWER) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_LOWER is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_STACK_OLD) && !defined(TEST_BUILD)
        #error "WASM_CUT_STACK_OLD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAVE_ONCE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAVE_ONCE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_KEY_TEXT) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_KEY_TEXT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_KIND) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_KIND is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_RANGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_RANGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_STACK_LEAST) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_STACK_LEAST is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_EDGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_EDGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_LEVEL) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_LEVEL is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_UNSET_TEXT) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_UNSET_TEXT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_FLAG_FIELD) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_FLAG_FIELD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_TIME_BACK) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_TIME_BACK is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_WATCH_BACK) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_WATCH_BACK is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_TIME_MIN) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_TIME_MIN is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_FUEL_BACK) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_FUEL_BACK is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_FUEL_MIN) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_FUEL_MIN is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_CHARGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_CHARGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_WORK_NOW) && !defined(TEST_BUILD)
        #error "WASM_CUT_WORK_NOW is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_PAYER) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_PAYER is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_ANY_EPOCH) && !defined(TEST_BUILD)
        #error "WASM_CUT_ANY_EPOCH is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OLD_END) && !defined(TEST_BUILD)
        #error "WASM_CUT_OLD_END is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_THREAD) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_THREAD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_FIRST_OFF) && !defined(TEST_BUILD)
        #error "WASM_CUT_FIRST_OFF is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_END_WRAP) && !defined(TEST_BUILD)
        #error "WASM_CUT_END_WRAP is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_RETICK) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_RETICK is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_TICK_ALL) && !defined(TEST_BUILD)
        #error "WASM_CUT_TICK_ALL is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_PRIVATE_SPACE) && !defined(TEST_BUILD)
        #error "WASM_CUT_PRIVATE_SPACE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_PRIVATE_KIND) && !defined(TEST_BUILD)
        #error "WASM_CUT_PRIVATE_KIND is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_ANY_BACKEND) && !defined(TEST_BUILD)
        #error "WASM_CUT_ANY_BACKEND is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_LOCK_ALL) && !defined(TEST_BUILD)
        #error "WASM_CUT_LOCK_ALL is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_REASON) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_REASON is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_CHECK_ZERO) && !defined(TEST_BUILD)
        #error "WASM_CUT_CHECK_ZERO is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_CHECK_PAST) && !defined(TEST_BUILD)
        #error "WASM_CUT_CHECK_PAST is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_CHECK_START) && !defined(TEST_BUILD)
        #error "WASM_CUT_CHECK_START is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_METER) && !defined(TEST_BUILD)
        #error "WASM_CUT_METER is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_REFILL) && !defined(TEST_BUILD)
        #error "WASM_CUT_REFILL is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_TIMEOUT) && !defined(TEST_BUILD)
        #error "WASM_CUT_TIMEOUT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_WATCH) && !defined(TEST_BUILD)
        #error "WASM_CUT_WATCH is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_GIVEN_LEN) && !defined(TEST_BUILD)
        #error "WASM_CUT_GIVEN_LEN is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_EXPORT_FIND) && !defined(TEST_BUILD)
        #error "WASM_CUT_EXPORT_FIND is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_LEVEL_NONE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_LEVEL_NONE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_LEVEL_SIZE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_LEVEL_SIZE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_START) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_START is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_START_EDGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_START_EDGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_GROW) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_GROW is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_GROW_EDGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_GROW_EDGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_STACK_FIXED) && !defined(TEST_BUILD)
        #error "WASM_CUT_STACK_FIXED is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_IMPORT_MEMORY) && !defined(TEST_BUILD)
        #error "WASM_CUT_IMPORT_MEMORY is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_IMPORT_FUNC) && !defined(TEST_BUILD)
        #error "WASM_CUT_IMPORT_FUNC is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_IMPORT_FIELD) && !defined(TEST_BUILD)
        #error "WASM_CUT_IMPORT_FIELD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_IMPORT_LIST) && !defined(TEST_BUILD)
        #error "WASM_CUT_IMPORT_LIST is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_IMPORT_MAX) && !defined(TEST_BUILD)
        #error "WASM_CUT_IMPORT_MAX is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_IMPORT_COUNT) && !defined(TEST_BUILD)
        #error "WASM_CUT_IMPORT_COUNT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SHAPE_PARAMS) && !defined(TEST_BUILD)
        #error "WASM_CUT_SHAPE_PARAMS is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SHAPE_RESULT) && !defined(TEST_BUILD)
        #error "WASM_CUT_SHAPE_RESULT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_EXPORT_TEXT) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_EXPORT_TEXT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_MEMORY_LIMIT) && !defined(TEST_BUILD)
        #error "WASM_CUT_MEMORY_LIMIT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_MEMORIES) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_MEMORIES is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_TABLES) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_TABLES is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_TRAP) && !defined(TEST_BUILD)
        #error "WASM_CUT_TRAP is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_IMPORT_OTHER) && !defined(TEST_BUILD)
        #error "WASM_CUT_IMPORT_OTHER is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_ANSWER_UNKNOWN) && !defined(TEST_BUILD)
        #error "WASM_CUT_ANSWER_UNKNOWN is a cut of a test build only"
    #endif

    #if defined(WASM_CUT_SAY_CREATE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_CREATE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_EVENT) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_EVENT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_MUTEX) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_MUTEX is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_THREAD) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_THREAD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_ADOPT) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_ADOPT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_MODULE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_MODULE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_INSTANCE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_INSTANCE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_DEFINE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_DEFINE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_OWN) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_OWN is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAY_RESERVE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAY_RESERVE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_COMMIT) && !defined(TEST_BUILD)
        #error "WASM_CUT_COMMIT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_STACK_LEFT) && !defined(TEST_BUILD)
        #error "WASM_CUT_STACK_LEFT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_MARGIN_EDGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_MARGIN_EDGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_HEADER_ANY) && !defined(TEST_BUILD)
        #error "WASM_CUT_HEADER_ANY is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_HEADER_148) && !defined(TEST_BUILD)
        #error "WASM_CUT_HEADER_148 is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_HEADER_152) && !defined(TEST_BUILD)
        #error "WASM_CUT_HEADER_152 is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_HEADER_LATE) && !defined(TEST_BUILD)
        #error "WASM_CUT_HEADER_LATE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_BARE) && !defined(TEST_BUILD)
        #error "WASM_CUT_BARE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_FIND_PRIVATE) && !defined(TEST_BUILD)
        #error "WASM_CUT_FIND_PRIVATE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_IMPORTS_PRIVATE) && !defined(TEST_BUILD)
        #error "WASM_CUT_IMPORTS_PRIVATE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NULL_TEXT) && !defined(TEST_BUILD)
        #error "WASM_CUT_NULL_TEXT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NULL_PRIVATE) && !defined(TEST_BUILD)
        #error "WASM_CUT_NULL_PRIVATE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NAMESPACE) && !defined(TEST_BUILD)
        #error "WASM_CUT_NAMESPACE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_TWICE) && !defined(TEST_BUILD)
        #error "WASM_CUT_TWICE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_TYPE_I32) && !defined(TEST_BUILD)
        #error "WASM_CUT_TYPE_I32 is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_TYPE_I64) && !defined(TEST_BUILD)
        #error "WASM_CUT_TYPE_I64 is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SIG_PARAMS) && !defined(TEST_BUILD)
        #error "WASM_CUT_SIG_PARAMS is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_FIELD) && !defined(TEST_BUILD)
        #error "WASM_CUT_FIELD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NS) && !defined(TEST_BUILD)
        #error "WASM_CUT_NS is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_DEFINE_SKIP) && !defined(TEST_BUILD)
        #error "WASM_CUT_DEFINE_SKIP is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_BLOCK) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_BLOCK is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_GIVE) && !defined(TEST_BUILD)
        #error "WASM_CUT_GIVE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_TRAP_REASON) && !defined(TEST_BUILD)
        #error "WASM_CUT_TRAP_REASON is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SHAPE_GUARD) && !defined(TEST_BUILD)
        #error "WASM_CUT_SHAPE_GUARD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_COPY_GROW) && !defined(TEST_BUILD)
        #error "WASM_CUT_COPY_GROW is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_COPY_START) && !defined(TEST_BUILD)
        #error "WASM_CUT_COPY_START is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_COPY_GLOBAL) && !defined(TEST_BUILD)
        #error "WASM_CUT_COPY_GLOBAL is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_LOWER_ALL) && !defined(TEST_BUILD)
        #error "WASM_CUT_LOWER_ALL is a cut of a test build only"
    #endif
    #include <wasm.h>
    #include <wasmtime.h>

    #include "bridge_backend.h"
    #include "bridge_check.h"
    #include "os.h"

    #ifdef WASM_CUT_NO_RESTORE
constexpr bool WASM_NO_RESTORE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_RESTORE;
    #else
constexpr bool WASM_NO_RESTORE = false;
    #endif
    #ifdef WASM_CUT_NO_LOWER
constexpr bool WASM_NO_LOWER = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_LOWER;
    #else
constexpr bool WASM_NO_LOWER = false;
    #endif
    #ifdef WASM_CUT_STACK_OLD
constexpr bool WASM_STACK_OLD = true;
    #elif defined(TEST_BUILD)
extern bool WASM_STACK_OLD;
    #else
constexpr bool WASM_STACK_OLD = false;
    #endif
    #ifdef WASM_CUT_SAVE_ONCE
constexpr bool WASM_SAVE_ONCE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SAVE_ONCE;
    #else
constexpr bool WASM_SAVE_ONCE = false;
    #endif
    #ifdef WASM_CUT_SETTING_KEY_TEXT
constexpr bool WASM_NO_KEY_TEXT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_KEY_TEXT;
    #else
constexpr bool WASM_NO_KEY_TEXT = false;
    #endif
    #ifdef WASM_CUT_SETTING_KIND
constexpr bool WASM_NO_KIND = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_KIND;
    #else
constexpr bool WASM_NO_KIND = false;
    #endif
    #ifdef WASM_CUT_SETTING_RANGE
constexpr bool WASM_NO_RANGE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_RANGE;
    #else
constexpr bool WASM_NO_RANGE = false;
    #endif
    #ifdef WASM_CUT_SETTING_STACK_LEAST
constexpr bool WASM_NO_STACK_LEAST = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_STACK_LEAST;
    #else
constexpr bool WASM_NO_STACK_LEAST = false;
    #endif
    #ifdef WASM_CUT_SETTING_EDGE
constexpr bool WASM_NO_EDGE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_EDGE;
    #else
constexpr bool WASM_NO_EDGE = false;
    #endif
    #ifdef WASM_CUT_SETTING_LEVEL
constexpr bool WASM_NO_LEVEL = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_LEVEL;
    #else
constexpr bool WASM_NO_LEVEL = false;
    #endif
    #ifdef WASM_CUT_SETTING_UNSET_TEXT
constexpr bool WASM_NO_UNSET_TEXT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_UNSET_TEXT;
    #else
constexpr bool WASM_NO_UNSET_TEXT = false;
    #endif
    #ifdef WASM_CUT_SETTING_FLAG_FIELD
constexpr bool WASM_NO_FLAG_FIELD = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_FLAG_FIELD;
    #else
constexpr bool WASM_NO_FLAG_FIELD = false;
    #endif
    #ifdef WASM_CUT_NO_TIME_BACK
constexpr bool WASM_NO_TIME_BACK = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_TIME_BACK;
    #else
constexpr bool WASM_NO_TIME_BACK = false;
    #endif
    #ifdef WASM_CUT_NO_WATCH_BACK
constexpr bool WASM_NO_WATCH_BACK = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_WATCH_BACK;
    #else
constexpr bool WASM_NO_WATCH_BACK = false;
    #endif
    #ifdef WASM_CUT_NO_TIME_MIN
constexpr bool WASM_NO_TIME_MIN = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_TIME_MIN;
    #else
constexpr bool WASM_NO_TIME_MIN = false;
    #endif
    #ifdef WASM_CUT_NO_FUEL_BACK
constexpr bool WASM_NO_FUEL_BACK = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_FUEL_BACK;
    #else
constexpr bool WASM_NO_FUEL_BACK = false;
    #endif
    #ifdef WASM_CUT_NO_FUEL_MIN
constexpr bool WASM_NO_FUEL_MIN = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_FUEL_MIN;
    #else
constexpr bool WASM_NO_FUEL_MIN = false;
    #endif
    #ifdef WASM_CUT_NO_CHARGE
constexpr bool WASM_NO_CHARGE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_CHARGE;
    #else
constexpr bool WASM_NO_CHARGE = false;
    #endif
    #ifdef WASM_CUT_WORK_NOW
constexpr bool WASM_WORK_NOW = true;
    #elif defined(TEST_BUILD)
extern bool WASM_WORK_NOW;
    #else
constexpr bool WASM_WORK_NOW = false;
    #endif
    #ifdef WASM_CUT_NO_PAYER
constexpr bool WASM_NO_PAYER = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_PAYER;
    #else
constexpr bool WASM_NO_PAYER = false;
    #endif
    #ifdef WASM_CUT_ANY_EPOCH
constexpr bool WASM_ANY_EPOCH = true;
    #elif defined(TEST_BUILD)
extern bool WASM_ANY_EPOCH;
    #else
constexpr bool WASM_ANY_EPOCH = false;
    #endif
    #ifdef WASM_CUT_OLD_END
constexpr bool WASM_OLD_END = true;
    #elif defined(TEST_BUILD)
extern bool WASM_OLD_END;
    #else
constexpr bool WASM_OLD_END = false;
    #endif
    #ifdef WASM_CUT_OWN_THREAD
constexpr bool WASM_OWN_THREAD = true;
    #elif defined(TEST_BUILD)
extern bool WASM_OWN_THREAD;
    #else
constexpr bool WASM_OWN_THREAD = false;
    #endif
    #ifdef WASM_CUT_FIRST_OFF
constexpr bool WASM_FIRST_OFF = true;
    #elif defined(TEST_BUILD)
extern bool WASM_FIRST_OFF;
    #else
constexpr bool WASM_FIRST_OFF = false;
    #endif
    #ifdef WASM_CUT_END_WRAP
constexpr bool WASM_END_WRAP = true;
    #elif defined(TEST_BUILD)
extern bool WASM_END_WRAP;
    #else
constexpr bool WASM_END_WRAP = false;
    #endif
    #ifdef WASM_CUT_NO_RETICK
constexpr bool WASM_NO_RETICK = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_RETICK;
    #else
constexpr bool WASM_NO_RETICK = false;
    #endif
    #ifdef WASM_CUT_TICK_ALL
constexpr bool WASM_TICK_ALL = true;
    #elif defined(TEST_BUILD)
extern bool WASM_TICK_ALL;
    #else
constexpr bool WASM_TICK_ALL = false;
    #endif
    #ifdef WASM_CUT_PRIVATE_SPACE
constexpr bool WASM_ANY_PRIVATE_SPACE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_ANY_PRIVATE_SPACE;
    #else
constexpr bool WASM_ANY_PRIVATE_SPACE = false;
    #endif
    #ifdef WASM_CUT_PRIVATE_KIND
constexpr bool WASM_ANY_PRIVATE_KIND = true;
    #elif defined(TEST_BUILD)
extern bool WASM_ANY_PRIVATE_KIND;
    #else
constexpr bool WASM_ANY_PRIVATE_KIND = false;
    #endif
    #ifdef WASM_CUT_ANY_BACKEND
constexpr bool WASM_ANY_BACKEND = true;
    #elif defined(TEST_BUILD)
extern bool WASM_ANY_BACKEND;
    #else
constexpr bool WASM_ANY_BACKEND = false;
    #endif
    #ifdef WASM_CUT_LOCK_ALL
constexpr bool WASM_LOCK_ALL = true;
    #elif defined(TEST_BUILD)
extern bool WASM_LOCK_ALL;
    #else
constexpr bool WASM_LOCK_ALL = false;
    #endif
    #ifdef WASM_CUT_NO_REASON
constexpr bool WASM_NO_CHECK_TEXT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_CHECK_TEXT;
    #else
constexpr bool WASM_NO_CHECK_TEXT = false;
    #endif
    #ifdef WASM_CUT_CHECK_ZERO
constexpr bool WASM_CHECK_ZERO = true;
    #elif defined(TEST_BUILD)
extern bool WASM_CHECK_ZERO;
    #else
constexpr bool WASM_CHECK_ZERO = false;
    #endif
    #ifdef WASM_CUT_CHECK_PAST
constexpr bool WASM_CHECK_PAST = true;
    #elif defined(TEST_BUILD)
extern bool WASM_CHECK_PAST;
    #else
constexpr bool WASM_CHECK_PAST = false;
    #endif
    #ifdef WASM_CUT_CHECK_START
constexpr bool WASM_CHECK_START = true;
    #elif defined(TEST_BUILD)
extern bool WASM_CHECK_START;
    #else
constexpr bool WASM_CHECK_START = false;
    #endif
    #ifdef WASM_CUT_METER
constexpr bool WASM_NO_METER = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_METER;
    #else
constexpr bool WASM_NO_METER = false;
    #endif
    #ifdef WASM_CUT_REFILL
constexpr bool WASM_NO_REFILL = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_REFILL;
    #else
constexpr bool WASM_NO_REFILL = false;
    #endif
    #ifdef WASM_CUT_TIMEOUT
constexpr bool WASM_NO_TIMEOUT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_TIMEOUT;
    #else
constexpr bool WASM_NO_TIMEOUT = false;
    #endif
    #ifdef WASM_CUT_WATCH
constexpr bool WASM_NO_WATCH = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_WATCH;
    #else
constexpr bool WASM_NO_WATCH = false;
    #endif
    #ifdef WASM_CUT_GIVEN_LEN
constexpr bool WASM_NO_GIVEN_LEN = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_GIVEN_LEN;
    #else
constexpr bool WASM_NO_GIVEN_LEN = false;
    #endif
    #ifdef WASM_CUT_EXPORT_FIND
constexpr bool WASM_NO_EXPORT_FIND = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_EXPORT_FIND;
    #else
constexpr bool WASM_NO_EXPORT_FIND = false;
    #endif
    #ifdef WASM_CUT_SETTING_LEVEL_NONE
constexpr bool WASM_NO_LEVEL_NONE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_LEVEL_NONE;
    #else
constexpr bool WASM_NO_LEVEL_NONE = false;
    #endif
    #ifdef WASM_CUT_SETTING_LEVEL_SIZE
constexpr bool WASM_NO_LEVEL_SIZE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_LEVEL_SIZE;
    #else
constexpr bool WASM_NO_LEVEL_SIZE = false;
    #endif
    #ifdef WASM_CUT_OWN_START
constexpr bool WASM_NO_OWN_START = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_OWN_START;
    #else
constexpr bool WASM_NO_OWN_START = false;
    #endif
    #ifdef WASM_CUT_OWN_START_EDGE
constexpr bool WASM_OWN_START_EDGE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_OWN_START_EDGE;
    #else
constexpr bool WASM_OWN_START_EDGE = false;
    #endif
    #ifdef WASM_CUT_OWN_GROW
constexpr bool WASM_NO_OWN_GROW = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_OWN_GROW;
    #else
constexpr bool WASM_NO_OWN_GROW = false;
    #endif
    #ifdef WASM_CUT_OWN_GROW_EDGE
constexpr bool WASM_OWN_GROW_EDGE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_OWN_GROW_EDGE;
    #else
constexpr bool WASM_OWN_GROW_EDGE = false;
    #endif
    #ifdef WASM_CUT_STACK_FIXED
constexpr bool WASM_STACK_FIXED = true;
    #elif defined(TEST_BUILD)
extern bool WASM_STACK_FIXED;
    #else
constexpr bool WASM_STACK_FIXED = false;
    #endif
    #ifdef WASM_CUT_IMPORT_MEMORY
constexpr bool WASM_IMPORT_NO_MEMORY = true;
    #elif defined(TEST_BUILD)
extern bool WASM_IMPORT_NO_MEMORY;
    #else
constexpr bool WASM_IMPORT_NO_MEMORY = false;
    #endif
    #ifdef WASM_CUT_IMPORT_FUNC
constexpr bool WASM_IMPORT_FUNC_MEMORY = true;
    #elif defined(TEST_BUILD)
extern bool WASM_IMPORT_FUNC_MEMORY;
    #else
constexpr bool WASM_IMPORT_FUNC_MEMORY = false;
    #endif
    #ifdef WASM_CUT_IMPORT_FIELD
constexpr bool WASM_IMPORT_FIELD_NS = true;
    #elif defined(TEST_BUILD)
extern bool WASM_IMPORT_FIELD_NS;
    #else
constexpr bool WASM_IMPORT_FIELD_NS = false;
    #endif
    #ifdef WASM_CUT_IMPORT_LIST
constexpr bool WASM_IMPORT_NO_LIST = true;
    #elif defined(TEST_BUILD)
extern bool WASM_IMPORT_NO_LIST;
    #else
constexpr bool WASM_IMPORT_NO_LIST = false;
    #endif
    #ifdef WASM_CUT_IMPORT_MAX
constexpr bool WASM_IMPORT_NO_MAX = true;
    #elif defined(TEST_BUILD)
extern bool WASM_IMPORT_NO_MAX;
    #else
constexpr bool WASM_IMPORT_NO_MAX = false;
    #endif
    #ifdef WASM_CUT_IMPORT_COUNT
constexpr bool WASM_IMPORT_COUNT_LISTED = true;
    #elif defined(TEST_BUILD)
extern bool WASM_IMPORT_COUNT_LISTED;
    #else
constexpr bool WASM_IMPORT_COUNT_LISTED = false;
    #endif
    #ifdef WASM_CUT_SHAPE_PARAMS
constexpr bool WASM_ANY_PARAMS = true;
    #elif defined(TEST_BUILD)
extern bool WASM_ANY_PARAMS;
    #else
constexpr bool WASM_ANY_PARAMS = false;
    #endif
    #ifdef WASM_CUT_SHAPE_RESULT
constexpr bool WASM_ANY_RESULT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_ANY_RESULT;
    #else
constexpr bool WASM_ANY_RESULT = false;
    #endif
    #ifdef WASM_CUT_NO_EXPORT_TEXT
constexpr bool WASM_NO_EXPORT_TEXT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_EXPORT_TEXT;
    #else
constexpr bool WASM_NO_EXPORT_TEXT = false;
    #endif
    #ifdef WASM_CUT_MEMORY_LIMIT
constexpr bool WASM_NO_MEMORY_LIMIT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_MEMORY_LIMIT;
    #else
constexpr bool WASM_NO_MEMORY_LIMIT = false;
    #endif
    #ifdef WASM_CUT_OWN_MEMORIES
constexpr bool WASM_NO_MEMORY_COUNT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_MEMORY_COUNT;
    #else
constexpr bool WASM_NO_MEMORY_COUNT = false;
    #endif
    #ifdef WASM_CUT_OWN_TABLES
constexpr bool WASM_NO_TABLE_COUNT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_TABLE_COUNT;
    #else
constexpr bool WASM_NO_TABLE_COUNT = false;
    #endif
    #ifdef WASM_CUT_TRAP
constexpr bool WASM_NO_TRAP = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_TRAP;
    #else
constexpr bool WASM_NO_TRAP = false;
    #endif
    #ifdef WASM_CUT_IMPORT_OTHER
constexpr bool WASM_OTHER_AS_FUNC = true;
    #elif defined(TEST_BUILD)
extern bool WASM_OTHER_AS_FUNC;
    #else
constexpr bool WASM_OTHER_AS_FUNC = false;
    #endif
    #ifdef WASM_CUT_ANSWER_UNKNOWN
constexpr bool WASM_ANSWER_UNKNOWN = true;
    #elif defined(TEST_BUILD)
extern bool WASM_ANSWER_UNKNOWN;
    #else
constexpr bool WASM_ANSWER_UNKNOWN = false;
    #endif

constexpr uint32_t WASM_PAGE = 65'536;
constexpr size_t WASM_BASE_STACK = 524'288;

constexpr uint64_t WASM_FAR = (uint64_t)1 << 62;
constexpr uint64_t WASM_RETICK = 1'000'000;
constexpr uint64_t WASM_FUEL = UINT64_MAX;
constexpr int64_t WASM_OWN = 1;

constexpr char WASM_NO_MEMORY[] = "out of memory";
constexpr char WASM_STACK[] = "__stack_pointer";
constexpr char WASM_GIVE[] = "cannot give a module the memory it imports";
constexpr char WASM_LOWERED[] = "did not run: a trap left the stack of the "
    "module lower, and it exports no mutable i32 or i64 __stack_pointer: "
    "link it with -Wl,--export=__stack_pointer, or in Rust "
    "-C link-arg=--export=__stack_pointer";

enum wasm_engine : uint8_t {
    WASM_METERED = 1,
    WASM_INTERRUPTIBLE = 2
};

constexpr int WASM_ENGINES = 4;

enum wasm_key : uint8_t {
    WASM_KEY_RESERVATION = 0,
    WASM_KEY_GUARD = 1,
    WASM_KEY_STACK = 2,
    WASM_KEY_MARGIN = 3,
    WASM_KEY_WATCHDOG = 4,
    WASM_KEY_LEVEL = 5,
    WASM_KEY_COMPILE = 6
};

constexpr int WASM_SETTINGS = 7;

typedef struct {
    uint64_t reservation;
    uint64_t guard;
    uint64_t wasm_stack;
    uint64_t stack_margin;
    uint64_t watchdog_stack;
    wasmtime_opt_level_t opt_level;
    bool parallel_compilation;
} wasm_settings_t;

typedef struct wasm_around wasm_around_t;

struct backend {
    wasm_engine_t *engines[WASM_ENGINES];
    os_thread_t *watchdog;
    os_event_t *wake;
    os_mutex_t *lock;
    uint64_t until;
    uint64_t retick;
    wasm_around_t *running;
    backend_memory_t *adopting;
    wasm_settings_t settings;
    int quit;
};

typedef struct {
    uint64_t until;
    int quit;
} wasm_armed_t;

struct backend_memory {
    void *ptr;
    uint64_t len;
    wasmtime_module_t *holder[WASM_ENGINES];
};

struct backend_module {
    backend_t *b;
    enum wasm_engine kind;
    wasmtime_module_t *module;
    wasm_importtype_vec_t imports;
    wasm_exporttype_vec_t exports;
    uint32_t mutables;
};

struct backend_func {
    backend_instance_t *instance;
    const wasm_name_t *name;
    wasmtime_func_t func;
    backend_func_t *next;
};

struct wasm_around {
    backend_instance_t *i;
    uint64_t thread;
    bool timed;
    bool rung;
    uint64_t until;
    uint64_t fuel;
    uint64_t given;
    const wasm_around_t *payer;
    wasm_around_t *next;
    wasm_around_t *around;
    wasm_around_t *outer;
};

struct backend_instance {
    backend_t *b;
    backend_module_t *m;
    wasm_engine_t *engine;
    wasmtime_store_t *store;
    wasmtime_context_t *ctx;
    wasmtime_linker_t *linker;
    wasmtime_instance_t instance;
    int instantiated;
    bool stacked;
    bool lowered;
    wasmtime_global_t stack;
    wasmtime_val_t stack_start;
    uint64_t deadline;
    uint64_t until;
    uint64_t work;
    int64_t memory_limit;
    int64_t element_limit;
    int64_t memories;
    backend_func_t *funcs;
    uint32_t check;
};

typedef struct {
    uint8_t *base;
    size_t size;
    size_t reserve;
    size_t guard;
} wasm_own_t;

typedef struct {
    backend_fn_t fn;
    void *ud;
    uint32_t params;
    uint32_t results;
    uint8_t param_kind[16];
    uint8_t result_kind[4];
} wasm_offered_t;

void wasm_drop(wasmtime_error_t *error);

int wasm_fail(backend_err_t *err, const char *what, wasmtime_error_t *error,
    wasm_trap_t *trap);
wasmtime_error_t *wasm_define_fail(backend_instance_t *i);
int wasm_tell_check(backend_instance_t *i, backend_err_t *err,
    wasmtime_error_t *error, wasm_trap_t *trap);

int wasm_instantiate(backend_instance_t *i, backend_err_t *err);
void wasm_arm(backend_instance_t *i, wasm_around_t *a);
void wasm_disarm(backend_instance_t *i, const wasm_around_t *a);
void wasm_take_fuel(backend_instance_t *i, wasm_around_t *a);
void wasm_give_fuel(backend_instance_t *i, const wasm_around_t *a);
void wasm_set_deadline(backend_instance_t *i, uint64_t until);
void wasm_arm_deadline(backend_instance_t *i, const wasm_around_t *a);
wasmtime_error_t *wasm_on_epoch(wasmtime_context_t *ctx, void *data,
    uint64_t *delta, wasmtime_update_deadline_kind_t *kind);
void wasm_keep_stack(backend_instance_t *i);
void wasm_save_stack(backend_instance_t *i);
void wasm_mend_stack(backend_instance_t *i);

int wasm_read_settings(wasm_settings_t *s, const backend_setting_t *settings,
    uint32_t count, backend_err_t *err);
    #ifdef TEST_BUILD
int wasm_cut_pick(const char *name, char *text, size_t room);
int wasm_cut_take(const backend_setting_t *settings, uint32_t *count,
    backend_err_t *err);
    #endif

wasmtime_error_t *wasm_make_own(const backend_t *b, size_t minimum,
    wasmtime_linear_memory_t *ret);

wasmtime_error_t *wasm_adopt_into(backend_instance_t *i, backend_memory_t *mem,
    wasmtime_extern_t *item, wasm_trap_t **trap);

void wasm_watch(void *arg);
void wasm_pick_watch(backend_t *b, uint64_t thread);

int wasm_start_watch(backend_t *b, backend_err_t *err);

wasm_engine_t *wasm_get_engine(backend_t *b, enum wasm_engine kind);

wasm_offered_t *wasm_make_offered(const backend_entry_t *entry);

void wasm_make_types(wasm_valtype_vec_t *vec, const enum backend_type *kinds,
    uint32_t count);

wasm_trap_t *wasm_call_offered(void *env, wasmtime_caller_t *caller,
    wasmtime_val_raw_t *raw, size_t count);

void wasm_set_limits(backend_instance_t *i);

bool wasm_takes_memories(const backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err);

BACKEND_EXPORT void instance_set_work_limit(backend_instance_t *i,
    uint64_t units);

void wasm_find_func(backend_instance_t *i, backend_func_t *f);

    #ifdef WASM_CUT_SAY_CREATE
constexpr bool WASM_SILENT_CREATE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_CREATE;
    #else
constexpr bool WASM_SILENT_CREATE = false;
    #endif
    #ifdef WASM_CUT_SAY_EVENT
constexpr bool WASM_SILENT_EVENT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_EVENT;
    #else
constexpr bool WASM_SILENT_EVENT = false;
    #endif
    #ifdef WASM_CUT_SAY_MUTEX
constexpr bool WASM_SILENT_MUTEX = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_MUTEX;
    #else
constexpr bool WASM_SILENT_MUTEX = false;
    #endif
    #ifdef WASM_CUT_SAY_THREAD
constexpr bool WASM_SILENT_THREAD = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_THREAD;
    #else
constexpr bool WASM_SILENT_THREAD = false;
    #endif
    #ifdef WASM_CUT_SAY_ADOPT
constexpr bool WASM_SILENT_ADOPT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_ADOPT;
    #else
constexpr bool WASM_SILENT_ADOPT = false;
    #endif
    #ifdef WASM_CUT_SAY_MODULE
constexpr bool WASM_SILENT_MODULE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_MODULE;
    #else
constexpr bool WASM_SILENT_MODULE = false;
    #endif
    #ifdef WASM_CUT_SAY_INSTANCE
constexpr bool WASM_SILENT_INSTANCE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_INSTANCE;
    #else
constexpr bool WASM_SILENT_INSTANCE = false;
    #endif
    #ifdef WASM_CUT_SAY_DEFINE
constexpr bool WASM_SILENT_DEFINE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_DEFINE;
    #else
constexpr bool WASM_SILENT_DEFINE = false;
    #endif
    #ifdef WASM_CUT_SAY_OWN
constexpr bool WASM_SILENT_OWN = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_OWN;
    #else
constexpr bool WASM_SILENT_OWN = false;
    #endif
    #ifdef WASM_CUT_SAY_RESERVE
constexpr bool WASM_SILENT_RESERVE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_SILENT_RESERVE;
    #else
constexpr bool WASM_SILENT_RESERVE = false;
    #endif
    #ifdef WASM_CUT_COMMIT
constexpr bool WASM_NO_COMMIT_CHECK = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_COMMIT_CHECK;
    #else
constexpr bool WASM_NO_COMMIT_CHECK = false;
    #endif
    #ifdef WASM_CUT_STACK_LEFT
constexpr bool WASM_NO_STACK_LEFT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_STACK_LEFT;
    #else
constexpr bool WASM_NO_STACK_LEFT = false;
    #endif
    #ifdef WASM_CUT_MARGIN_EDGE
constexpr bool WASM_MARGIN_EDGE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_MARGIN_EDGE;
    #else
constexpr bool WASM_MARGIN_EDGE = false;
    #endif
    #ifdef WASM_CUT_HEADER_ANY
constexpr bool WASM_HEADER_ANY = true;
    #elif defined(TEST_BUILD)
extern bool WASM_HEADER_ANY;
    #else
constexpr bool WASM_HEADER_ANY = false;
    #endif
    #ifdef WASM_CUT_HEADER_148
constexpr bool WASM_NO_HEADER_148 = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_HEADER_148;
    #else
constexpr bool WASM_NO_HEADER_148 = false;
    #endif
    #ifdef WASM_CUT_HEADER_152
constexpr bool WASM_NO_HEADER_152 = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_HEADER_152;
    #else
constexpr bool WASM_NO_HEADER_152 = false;
    #endif
    #ifdef WASM_CUT_HEADER_LATE
constexpr bool WASM_HEADER_LATE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_HEADER_LATE;
    #else
constexpr bool WASM_HEADER_LATE = false;
    #endif
    #ifdef WASM_CUT_BARE
constexpr bool WASM_NO_BARE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_BARE;
    #else
constexpr bool WASM_NO_BARE = false;
    #endif
    #ifdef WASM_CUT_FIND_PRIVATE
constexpr bool WASM_NO_FIND_PRIVATE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_FIND_PRIVATE;
    #else
constexpr bool WASM_NO_FIND_PRIVATE = false;
    #endif
    #ifdef WASM_CUT_IMPORTS_PRIVATE
constexpr bool WASM_ALL_PRIVATE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_ALL_PRIVATE;
    #else
constexpr bool WASM_ALL_PRIVATE = false;
    #endif
    #ifdef WASM_CUT_NULL_TEXT
constexpr bool WASM_NO_NULL_TEXT = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_NULL_TEXT;
    #else
constexpr bool WASM_NO_NULL_TEXT = false;
    #endif
    #ifdef WASM_CUT_NULL_PRIVATE
constexpr bool WASM_NO_NULL_PRIVATE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_NULL_PRIVATE;
    #else
constexpr bool WASM_NO_NULL_PRIVATE = false;
    #endif
    #ifdef WASM_CUT_NAMESPACE
constexpr bool WASM_NO_NAMESPACE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_NAMESPACE;
    #else
constexpr bool WASM_NO_NAMESPACE = false;
    #endif
    #ifdef WASM_CUT_TWICE
constexpr bool WASM_NO_TWICE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_TWICE;
    #else
constexpr bool WASM_NO_TWICE = false;
    #endif
    #ifdef WASM_CUT_TYPE_I32
constexpr bool WASM_TYPE_NO_I32 = true;
    #elif defined(TEST_BUILD)
extern bool WASM_TYPE_NO_I32;
    #else
constexpr bool WASM_TYPE_NO_I32 = false;
    #endif
    #ifdef WASM_CUT_TYPE_I64
constexpr bool WASM_TYPE_NO_I64 = true;
    #elif defined(TEST_BUILD)
extern bool WASM_TYPE_NO_I64;
    #else
constexpr bool WASM_TYPE_NO_I64 = false;
    #endif
    #ifdef WASM_CUT_SIG_PARAMS
constexpr bool WASM_NO_SIG_PARAMS = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_SIG_PARAMS;
    #else
constexpr bool WASM_NO_SIG_PARAMS = false;
    #endif
    #ifdef WASM_CUT_FIELD
constexpr bool WASM_NO_FIELD = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_FIELD;
    #else
constexpr bool WASM_NO_FIELD = false;
    #endif
    #ifdef WASM_CUT_NS
constexpr bool WASM_NO_NS = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_NS;
    #else
constexpr bool WASM_NO_NS = false;
    #endif
    #ifdef WASM_CUT_DEFINE_SKIP
constexpr bool WASM_DEFINE_SKIP = true;
    #elif defined(TEST_BUILD)
extern bool WASM_DEFINE_SKIP;
    #else
constexpr bool WASM_DEFINE_SKIP = false;
    #endif
    #ifdef WASM_CUT_OWN_BLOCK
constexpr bool WASM_OWN_BLOCK = true;
    #elif defined(TEST_BUILD)
extern bool WASM_OWN_BLOCK;
    #else
constexpr bool WASM_OWN_BLOCK = false;
    #endif
    #ifdef WASM_CUT_GIVE
constexpr bool WASM_NO_GIVE = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_GIVE;
    #else
constexpr bool WASM_NO_GIVE = false;
    #endif
    #ifdef WASM_CUT_TRAP_REASON
constexpr bool WASM_NO_REASON = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_REASON;
    #else
constexpr bool WASM_NO_REASON = false;
    #endif
    #ifdef WASM_CUT_SHAPE_GUARD
constexpr bool WASM_NO_SHAPE_GUARD = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_SHAPE_GUARD;
    #else
constexpr bool WASM_NO_SHAPE_GUARD = false;
    #endif
    #ifdef WASM_CUT_COPY_GROW
constexpr bool WASM_NO_COPY_GROW = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_COPY_GROW;
    #else
constexpr bool WASM_NO_COPY_GROW = false;
    #endif
    #ifdef WASM_CUT_COPY_START
constexpr bool WASM_NO_COPY_START = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_COPY_START;
    #else
constexpr bool WASM_NO_COPY_START = false;
    #endif
    #ifdef WASM_CUT_COPY_GLOBAL
constexpr bool WASM_NO_COPY_GLOBAL = true;
    #elif defined(TEST_BUILD)
extern bool WASM_NO_COPY_GLOBAL;
    #else
constexpr bool WASM_NO_COPY_GLOBAL = false;
    #endif
    #ifdef WASM_CUT_LOWER_ALL
constexpr bool WASM_LOWER_ALL = true;
    #elif defined(TEST_BUILD)
extern bool WASM_LOWER_ALL;
    #else
constexpr bool WASM_LOWER_ALL = false;
    #endif

#endif

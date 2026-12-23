/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Each cut switch with no TEST_BUILD and no BB_WASM_TEST_BUILD: the build
** must stop at each guard.
*/
#define WASM_CUT_NO_RESTORE 1
#define WASM_CUT_NO_LOWER 1
#define WASM_CUT_STACK_OLD 1
#define WASM_CUT_SAVE_ONCE 1
#define WASM_CUT_SETTING_KEY_TEXT 1
#define WASM_CUT_SETTING_KIND 1
#define WASM_CUT_SETTING_RANGE 1
#define WASM_CUT_SETTING_STACK_LEAST 1
#define WASM_CUT_SETTING_EDGE 1
#define WASM_CUT_SETTING_LEVEL 1
#define WASM_CUT_SETTING_UNSET_TEXT 1
#define WASM_CUT_SETTING_FLAG_FIELD 1
#define WASM_CUT_HEADER_SIZE 1
#define WASM_CUT_NO_TIME_BACK 1
#define WASM_CUT_NO_WATCH_BACK 1
#define WASM_CUT_NO_TIME_MIN 1
#define WASM_CUT_NO_FUEL_BACK 1
#define WASM_CUT_NO_FUEL_MIN 1
#define WASM_CUT_NO_CHARGE 1
#define WASM_CUT_WORK_NOW 1
#define WASM_CUT_NO_PAYER 1
#define WASM_CUT_ANY_EPOCH 1
#define WASM_CUT_OWN_THREAD 1
#define WASM_CUT_NO_REASON 1
#define SCAN_CUT_VERSION 1
#define SCAN_CUT_SHORT 1
#define SCAN_CUT_SKIP 1
#define SCAN_CUT_NUMBER 1
#define SCAN_CUT_INIT_SUB 1
#define SCAN_CUT_U32_LONG 1
#define SCAN_CUT_U64_WIDE 1
#define SCAN_CUT_S64_WIDE 1
#define SCAN_CUT_S32_WIDE 1
#define SCAN_CUT_S33_WIDE 1
#define SCAN_CUT_MEM32_WIDE 1
#define SCAN_CUT_MEMARG32_WIDE 1
#define SCAN_CUT_BLOCK_NEG 1
#define SCAN_CUT_LIMIT_FLAGS 1
#define BRIDGE_GIVEN_CUT_NONE 1
#define BRIDGE_GIVEN_CUT_TEXT 1
#define BRIDGE_GIVEN_CUT_LIST 1
#define BRIDGE_GIVEN_CUT_EMPTY 1
#define BRIDGE_GIVEN_CUT_ITEM 1

#include "bridge_wasm_given.h"
#include "wasm_scan.h"
#include "wasm_inside.h"

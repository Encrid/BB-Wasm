/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Each given cut with TEST_BUILD and BB_WASM_TEST_BUILD: the guards let them
** through.
*/
#define TEST_BUILD 1
#define BB_WASM_TEST_BUILD 1
#define BRIDGE_GIVEN_CUT_NONE 1
#define BRIDGE_GIVEN_CUT_TEXT 1
#define BRIDGE_GIVEN_CUT_LIST 1
#define BRIDGE_GIVEN_CUT_EMPTY 1
#define BRIDGE_GIVEN_CUT_ITEM 1

#include "bridge_wasm_given.h"

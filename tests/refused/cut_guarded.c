/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Each cut switch of a test build: the guards let them through.
*/
#define TEST_BUILD 1
#define WASM_CUT_NO_RESTORE 1
#define WASM_CUT_NO_LOWER 1
#define WASM_CUT_STACK_OLD 1
#define WASM_CUT_SAVE_ONCE 1

#include "wasm_inside.h"

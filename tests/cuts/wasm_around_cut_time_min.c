/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The cut of the variant bridge_wasm_cut_time_min. Only this file gets the switch,
** so the variant reuses the clean objects of each other file of src.
*/
#define TEST_BUILD 1
#define WASM_CUT_NO_TIME_MIN 1

#include "../../src/wasm_around.c"

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The cut of the variant wasm-scan-rules-cut-memarg32-wide.
** Only this file gets the switch, so the variant reuses the clean objects of
** each other file.
*/
#define TEST_BUILD 1
#define SCAN_CUT_MEMARG32_WIDE 1

#include "../../src/wasm_scan_mem.c"

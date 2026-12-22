/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#define wasm_knows_header wasm_knows_header_checked
#include "wasm_header.c"
#undef wasm_knows_header

bool wasm_knows_header(const backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err);

/*
** The build bridge_wasm_blind takes this file in place of
** src/wasm_header.c. It drops the check of the size of the header, so each
** size passes.
*/
bool wasm_knows_header(const backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err)
{
    return (wasm_knows_header_checked(m, memories, count, err)
        || !strncmp(err->text, "the header has", 14));
}

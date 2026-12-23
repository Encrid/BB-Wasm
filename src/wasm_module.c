/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>

#include "wasm_inside.h"
#include "wasm_scan.h"

static wasmtime_module_t *compile(backend_module_t *m, wasm_engine_t *engine,
    const backend_source_t *source, backend_err_t *err)
{
    const char *what = "this backend compiles a module from its bytes, and "
        "was handed none";
    char why[SCAN_REFUSED_WHY] = "";
    wasmtime_module_t *module = nullptr;
    wasmtime_error_t *error = nullptr;
    bool given = source->bytes && (source->len || WASM_NO_GIVEN_LEN);

    if (given)
        what = scan_refused(source->bytes, source->len, why, &m->mutables);
    if (given && !what) {
        what = "not a module this backend can compile";
        error = wasmtime_module_new(engine, source->bytes, source->len,
            &module);
    }
    if (!module)
        wasm_fail(err, what, error, nullptr);
    return (module);
}

BACKEND_EXPORT backend_module_t *module_compile(backend_t *b,
    const backend_source_t *source, backend_err_t *err)
{
    backend_module_t *m = calloc(1, sizeof(*m));

    if (!m) {
        wasm_fail(err, WASM_SILENT_MODULE ? "" : WASM_NO_MEMORY, nullptr,
            nullptr);
        return (nullptr);
    }
    if (source->demands & BACKEND_WORK_LIMIT)
        m->kind |= WASM_METERED;
    if (source->demands & BACKEND_TIMEOUT)
        m->kind |= WASM_INTERRUPTIBLE;
    m->module = compile(m, wasm_get_engine(b, m->kind), source, err);
    if (!m->module) {
        free(m);
        return (nullptr);
    }
    m->b = b;
    wasmtime_module_imports(m->module, &m->imports);
    wasmtime_module_exports(m->module, &m->exports);
    return (m);
}

static enum backend_import_kind get_kind(const wasm_importtype_t *it)
{
    wasm_externkind_t kind = wasm_externtype_kind(wasm_importtype_type(it));

    if (kind == WASM_EXTERN_FUNC
        || (WASM_OTHER_AS_FUNC && kind != WASM_EXTERN_MEMORY))
        return (WASM_IMPORT_FUNC_MEMORY ? BACKEND_IMPORT_MEMORY
            : BACKEND_IMPORT_FUNC);
    if (kind == WASM_EXTERN_MEMORY && !WASM_IMPORT_NO_MEMORY)
        return (BACKEND_IMPORT_MEMORY);
    return (BACKEND_IMPORT_OTHER);
}

BACKEND_EXPORT uint32_t module_list_imports(backend_module_t *m,
    backend_import_t *out, uint32_t max)
{
    const wasm_importtype_t *it;
    const wasm_name_t *ns;
    const wasm_name_t *field;
    uint32_t n = (uint32_t)m->imports.size;
    uint32_t i = 0;

    while (i < n && (i < max || WASM_IMPORT_NO_MAX) && !WASM_IMPORT_NO_LIST) {
        it = m->imports.data[i];
        ns = wasm_importtype_module(it);
        field = WASM_IMPORT_FIELD_NS ? ns : wasm_importtype_name(it);
        out[i].ns = ns->data;
        out[i].ns_len = ns->size;
        out[i].field = field->data;
        out[i].field_len = field->size;
        out[i].kind = get_kind(it);
        i++;
    }
    return (WASM_IMPORT_COUNT_LISTED ? i : n);
}

BACKEND_EXPORT void module_destroy(backend_module_t *m)
{
    wasm_exporttype_vec_delete(&m->exports);
    wasm_importtype_vec_delete(&m->imports);
    wasmtime_module_delete(m->module);
    free(m);
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdlib.h>
#include <string.h>

#include "wasm_inside.h"

static wasm_functype_t *make_type(const backend_sig_t *sig)
{
    wasm_valtype_vec_t params;
    wasm_valtype_vec_t results;

    wasm_make_types(&params, sig->params, sig->param_count);
    wasm_make_types(&results, sig->results, sig->result_count);
    return (wasm_functype_new(&params, &results));
}

static wasmtime_error_t *link_func(backend_instance_t *i,
    const backend_entry_t *entry, wasm_offered_t *h)
{
    wasm_functype_t *ty = make_type(entry->sig);
    size_t ns = WASM_NO_NS ? 0 : strlen(entry->ns);
    size_t field = WASM_NO_FIELD ? 0 : strlen(entry->field);
    wasmtime_error_t *error;

    error = wasmtime_linker_define_func_unchecked(i->linker, entry->ns, ns,
        entry->field, field, ty, wasm_call_offered, h, free);
    wasm_functype_delete(ty);
    return (error);
}

BACKEND_EXPORT int define_func(backend_instance_t *i,
    const backend_entry_t *entry, backend_err_t *err)
{
    const backend_sig_t *sig = entry->sig;
    wasm_offered_t *h;
    wasmtime_error_t *error;

    if (i->instantiated || sig->param_count > 16 || sig->result_count > 4)
        return (wasm_fail(err, "define_func: after the first call of the "
            "module, or too wide", nullptr, nullptr));
    if (WASM_DEFINE_SKIP)
        return (0);
    h = wasm_make_offered(entry);
    if (!h)
        return (wasm_fail(err, WASM_SILENT_DEFINE ? "" : WASM_NO_MEMORY,
            nullptr, nullptr));
    error = link_func(i, entry, h);
    if (error)
        return (wasm_fail(err, "cannot define a function", error, nullptr));
    return (0);
}

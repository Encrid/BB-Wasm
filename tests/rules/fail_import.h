/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The import bridge.fail for a rule program that makes an instance of the
** accessors itself. It keeps the code of the failed check, and traps.
*/
#ifndef TESTS_RULES_FAIL_IMPORT_H
    #define TESTS_RULES_FAIL_IMPORT_H

    #include <stdint.h>
    #include <wasmtime.h>

static wasm_trap_t *fail_import(void *env,
    [[maybe_unused]] wasmtime_caller_t *caller, const wasmtime_val_t *args,
    [[maybe_unused]] size_t nargs, [[maybe_unused]] wasmtime_val_t *results,
    [[maybe_unused]] size_t nresults)
{
    uint32_t *failed = env;

    *failed = (uint32_t)args[0].of.i32;
    return (wasmtime_trap_new("bridge.fail", 11));
}

/* Defines the function of the import, which writes its code to failed. */
static inline void define_fail(wasmtime_context_t *ctx, uint32_t *failed,
    wasmtime_extern_t *ext)
{
    wasm_valtype_vec_t params;
    wasm_valtype_vec_t results;
    wasm_functype_t *ty;

    wasm_valtype_vec_new_uninitialized(&params, 1);
    params.data[0] = wasm_valtype_new(WASM_I32);
    wasm_valtype_vec_new_empty(&results);
    ty = wasm_functype_new(&params, &results);
    ext->kind = WASMTIME_EXTERN_FUNC;
    wasmtime_func_new(ctx, ty, fail_import, failed, nullptr, &ext->of.func);
    wasm_functype_delete(ty);
}

#endif

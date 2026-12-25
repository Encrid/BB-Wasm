/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "wasm_inside.h"

static const char WASM_FAILED[] = "bridge.fail";
static const char BRIDGE_FAIL_NS[] = "bridge";
static const char BRIDGE_FAIL_FIELD[] = "fail";

static const char *const WASM_CHECK_TEXTS[] = { BRIDGE_CHECK_TEXTS };

static_assert(sizeof(WASM_CHECK_TEXTS) / sizeof(WASM_CHECK_TEXTS[0])
    == BRIDGE_CHECKS, "bridge_check.h has one text for each check");

static wasm_trap_t *fail_import(void *env,
    [[maybe_unused]] wasmtime_caller_t *caller, wasmtime_val_raw_t *raw,
    [[maybe_unused]] size_t count)
{
    backend_instance_t *i = env;
    uint32_t check = (uint32_t)raw[0].i32;

    if (WASM_NO_CHECK_TEXT)
        return (nullptr);
    if ((!check && !WASM_CHECK_ZERO)
        || (check >= BRIDGE_CHECKS && !WASM_CHECK_PAST))
        check = BRIDGE_CHECKS;
    i->check = check;
    return (wasmtime_trap_new(WASM_FAILED, sizeof(WASM_FAILED) - 1));
}

wasmtime_error_t *wasm_define_fail(backend_instance_t *i)
{
    wasm_valtype_vec_t params;
    wasm_valtype_vec_t results;
    wasm_functype_t *ty;
    wasmtime_error_t *error;

    wasm_valtype_vec_new_uninitialized(&params, 1);
    params.data[0] = wasm_valtype_new(WASM_I32);
    wasm_valtype_vec_new_empty(&results);
    ty = wasm_functype_new(&params, &results);
    error = wasmtime_linker_define_func_unchecked(i->linker, BRIDGE_FAIL_NS,
        sizeof(BRIDGE_FAIL_NS) - 1, BRIDGE_FAIL_FIELD,
        sizeof(BRIDGE_FAIL_FIELD) - 1, ty, fail_import, i, nullptr);
    wasm_functype_delete(ty);
    return (error);
}

int wasm_tell_check(backend_instance_t *i, backend_err_t *err,
    wasmtime_error_t *error, wasm_trap_t *trap)
{
    uint32_t check = i->check;
    char text[128];

    i->check = 0;
    if (!check)
        return (0);
    wasm_fail(nullptr, "", error, trap);
    snprintf(text, sizeof(text), "the module failed a check: %s",
        WASM_CHECK_TEXTS[check % BRIDGE_CHECKS]);
    wasm_fail(err, text, nullptr, nullptr);
    return (1);
}

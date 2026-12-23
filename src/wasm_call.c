/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "wasm_inside.h"

static void answer_unknown(backend_instance_t *i)
{
    if (WASM_ANSWER_UNKNOWN)
        wasm_drop(wasmtime_linker_define_unknown_imports_as_traps(i->linker,
            i->m->module));
}

int wasm_instantiate(backend_instance_t *i, backend_err_t *err)
{
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;

    if (i->instantiated)
        return (0);
    answer_unknown(i);
    error = wasmtime_linker_instantiate(i->linker, i->ctx, i->m->module,
        &i->instance, &trap);
    if (WASM_CHECK_START)
        i->check = 0;
    if (error || trap) {
        if (wasm_tell_check(i, err, error, trap))
            return (1);
        return (wasm_fail(err, "made no instance", error, trap));
    }
    i->instantiated = 1;
    wasm_keep_stack(i);
    for (backend_func_t *f = i->funcs; f; f = f->next)
        wasm_find_func(i, f);
    return (0);
}

static int stopped(backend_instance_t *i, backend_err_t *err,
    wasmtime_error_t *error, wasm_trap_t *trap)
{
    wasm_mend_stack(i);
    if (wasm_tell_check(i, err, error, trap))
        return (1);
    return (wasm_fail(err, "trapped", error, trap));
}

static int run(const backend_func_t *f, int32_t *status, backend_err_t *err)
{
    backend_instance_t *i = f->instance;
    wasmtime_val_t result;
    wasm_trap_t *trap = nullptr;
    wasmtime_error_t *error;

    if (i->lowered)
        return (wasm_fail(err, WASM_LOWERED, nullptr, nullptr));
    wasm_save_stack(i);
    error = wasmtime_func_call(i->ctx, &f->func, nullptr, 0, &result, 1,
        &trap);
    if (WASM_NO_TRAP && !error && trap) {
        wasm_trap_delete(trap);
        return (*status = 0);
    }
    if (!error && !trap) {
        *status = result.of.i32;
        return (0);
    }
    return (stopped(i, err, error, trap));
}

BACKEND_EXPORT int call(backend_func_t *f, int32_t *status, backend_err_t *err)
{
    backend_instance_t *i = f->instance;
    const wasm_settings_t *s = &i->b->settings;
    uint64_t need = s->wasm_stack + s->stack_margin;
    uint64_t left = os_thread_stack_left();
    wasm_around_t a;
    int failed;

    if (left < need + WASM_MARGIN_EDGE && !WASM_NO_STACK_LEFT) {
        i->deadline = 0;
        i->work = WASM_FUEL;
        snprintf(err->text, sizeof(err->text), "did not run: the thread has "
            "%llu bytes of stack left, and max_wasm_stack and stack_margin "
            "need %llu", (unsigned long long)left, (unsigned long long)need);
        return (1);
    }
    wasm_arm(i, &a);
    failed = wasm_instantiate(i, err) || run(f, status, err);
    wasm_disarm(i, &a);
    return (failed);
}

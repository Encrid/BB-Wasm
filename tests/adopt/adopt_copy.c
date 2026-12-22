/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "adopt.h"

static backend_instance_t *copy_side(adopt_t *t, backend_module_t *module,
    uint64_t limit)
{
    backend_err_t err = {};
    backend_instance_t *i = t->api.instance_create(module, nullptr, 0, &err);

    if (i && limit)
        t->api.instance_set_memory_limit(i, limit);
    return (i);
}

static void copy_end(adopt_t *t, backend_instance_t *from,
    backend_instance_t *to)
{
    if (to)
        t->api.instance_destroy(to);
    if (from)
        t->api.instance_destroy(from);
}

/*
** The module grows its own memory to 4 pages in init. A worker of a limit of
** 1 page cannot hold the copy, and a worker of a limit of 1 byte cannot start.
** With copy-roomy, the worker has no limit, and it reads the global that init
** wrote.
*/
static int copy_grown(adopt_t *t, backend_copy_fn_t copy,
    backend_module_t *module)
{
    backend_err_t err = {};
    backend_instance_t *from = copy_side(t, module, 0);
    backend_instance_t *to = copy_side(t, module, t->in.copy_limit);
    int32_t status = -1;
    int failed = !from || !to || adopt_run(t, from, "init", &status);

    if (!failed && copy(to, from, &err))
        printf("a copy into a worker of too little memory: %s\n", err.text);
    else if (!failed && !adopt_run(t, to, "read", &status))
        printf("a copy into a worker of enough memory: it reads %d\n", status);
    copy_end(t, from, to);
    return (failed);
}

/*
** An instance that has had no call has the state of a new instance, so the
** copy does nothing. With copy-ran, init runs first, and the worker reads the
** global that init wrote. The line is the same in both runs.
*/
static int copy_unrun(adopt_t *t, backend_copy_fn_t copy,
    backend_module_t *module)
{
    backend_err_t err = {};
    backend_instance_t *from = copy_side(t, module, 0);
    backend_instance_t *to = copy_side(t, module, 0);
    int32_t status = -1;
    int failed = !from || !to
        || (t->in.copy_ran && adopt_run(t, from, "init", &status));

    failed = failed || copy(to, from, &err) || adopt_run(t, to, "read",
        &status);
    if (!failed)
        printf("a copy from the first instance: the worker reads %d\n",
            status);
    copy_end(t, from, to);
    return (failed);
}

/*
** init writes 9 into its mutable global. copy-grow exports the global, so the
** worker reads 9. copy-hidden does not export it, so the copy leaves it, and
** the worker reads 0, the value before init.
*/
static int copy_global(adopt_t *t, backend_copy_fn_t copy)
{
    backend_err_t err = {};
    backend_module_t *module = adopt_compile(t, t->in.copy_module, 0, &err);
    backend_instance_t *from = module ? copy_side(t, module, 0) : nullptr;
    backend_instance_t *to = module ? copy_side(t, module, 0) : nullptr;
    int32_t status = -1;
    int failed = !from || !to || adopt_run(t, from, "init", &status)
        || copy(to, from, &err) || adopt_run(t, to, "read", &status);

    if (!failed)
        printf("a copy of the mutable global: the worker reads %d\n", status);
    copy_end(t, from, to);
    if (module)
        t->api.module_destroy(module);
    return (failed);
}

int adopt_check_copy(adopt_t *t)
{
    backend_copy_fn_t copy = (backend_copy_fn_t)os_lib_get_symbol(t->lib,
        "instance_copy");
    backend_err_t err = {};
    backend_module_t *module = adopt_compile(t, MODULE_DIR "/copy-grow.wasm",
        0, &err);
    int failed = !copy || !module || copy_grown(t, copy, module)
        || copy_unrun(t, copy, module) || copy_global(t, copy);

    if (module)
        t->api.module_destroy(module);
    return (failed ? adopt_fail("copy_grow did not run: %s", err.text) : 0);
}

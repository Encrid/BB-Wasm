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
    backend_instance_t *to, backend_module_t *module)
{
    if (to)
        t->api.instance_destroy(to);
    if (from)
        t->api.instance_destroy(from);
    if (module)
        t->api.module_destroy(module);
}

/*
** The module grows its own memory to 4 pages in init. A worker of a limit of
** 1 page cannot hold the copy. With copy-roomy, the worker has no limit, and
** it reads the global that init wrote.
*/
int adopt_check_copy(adopt_t *t)
{
    backend_copy_fn_t copy = (backend_copy_fn_t)os_lib_get_symbol(t->lib,
        "instance_copy");
    backend_err_t err = {};
    backend_module_t *module = adopt_compile(t, MODULE_DIR "/copy-grow.wasm",
        0, &err);
    backend_instance_t *from = module ? copy_side(t, module, 0) : nullptr;
    backend_instance_t *to = module ? copy_side(t, module,
        t->in.roomy ? 0 : ADOPT_PAGE) : nullptr;
    int32_t status = -1;
    int failed = !copy || !from || !to || adopt_run(t, from, "init", &status);

    if (!failed && copy(to, from, &err))
        printf("a copy into a worker of too little memory: %s\n", err.text);
    else if (!failed && !adopt_run(t, to, "read", &status))
        printf("a copy into a worker of enough memory: it reads %d\n", status);
    copy_end(t, from, to, module);
    return (failed ? adopt_fail("copy_grow did not run: %s", err.text) : 0);
}

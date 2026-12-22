/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "adopt.h"

static int edge_keyless(adopt_t *t)
{
    backend_setting_t settings[1] = {{ .kind = BACKEND_BOOL }};
    backend_err_t err = {};
    backend_t *b = t->api.backend_create(settings, 1, &err);

    if (b)
        t->api.backend_destroy(b);
    return (adopt_say_refused("a setting with no key", !b, &err));
}

static int edge_wide(adopt_t *t)
{
    backend_err_t err = {};
    backend_instance_t *i = adopt_make_instance(t);
    backend_sig_t params = { .param_count = 17 };
    backend_sig_t results = { .result_count = 5 };
    backend_entry_t wide = { "bridge", "wide", nullptr, nullptr, &params };
    int failed;

    failed = adopt_say_refused("a function of seventeen parameters",
        t->api.define_func(i, &wide, &err) != 0, &err);
    wide.sig = &results;
    failed += adopt_say_refused("a function of five results",
        t->api.define_func(i, &wide, &err) != 0, &err);
    t->api.instance_destroy(i);
    return (failed != 0);
}

static int edge_source(adopt_t *t)
{
    backend_err_t err = {};
    unsigned char byte = 0;
    backend_source_t none = {};
    backend_source_t empty = { .bytes = &byte };
    int failed;

    failed = adopt_say_refused("a module from no bytes",
        !t->api.module_compile(t->be, &none, &err), &err);
    failed += adopt_say_refused("a module from empty bytes",
        !t->api.module_compile(t->be, &empty, &err), &err);
    return (failed != 0);
}

static int edge_adopt_bad(adopt_t *t)
{
    backend_err_t err = {};
    int failed;

    failed = adopt_say_refused("a block at no address",
        !t->api.memory_adopt(t->be, nullptr, 2 * ADOPT_PAGE, &err), &err);
    failed += adopt_say_refused("a block of no length",
        !t->api.memory_adopt(t->be, t->block, 0, &err), &err);
    return (failed != 0);
}

static int edge_imports(adopt_t *t)
{
    backend_import_t out[1] = {};

    if (!t->api.module_list_imports(t->module, out, 0))
        return (adopt_fail("the adopt module counts no import"));
    printf("a room of none lists none of its imports\n");
    return (0);
}

static int edge_unmetered(adopt_t *t, backend_instance_t *one)
{
    t->api.instance_set_work_limit(one, 1000);
    printf("a work limit on an unmetered module is ignored\n");
    return (0);
}

static backend_instance_t *edge_open_module(adopt_t *t, const char *path,
    backend_module_t **module)
{
    backend_err_t err = {};
    backend_memory_import_t imports[1] = {{ "bridge", "block", t->memory }};

    *module = adopt_compile(t, path, 0, &err);
    if (!*module)
        return (nullptr);
    return (t->api.instance_create(*module, imports, 1, &err));
}

static int edge_own_grow(adopt_t *t)
{
    backend_module_t *module = nullptr;
    backend_instance_t *i = edge_open_module(t, MODULE_DIR "/grow.wasm",
        &module);
    int32_t status = 7;
    int failed = 1;

    if (i && adopt_run(t, i, "init", &status) == 0 && status == 0)
        failed = 0;
    printf("a module that grows its own memory answered %d\n", status);
    if (i)
        t->api.instance_destroy(i);
    if (module)
        t->api.module_destroy(module);
    return (failed);
}

static int edge_exports(adopt_t *t)
{
    backend_module_t *module = nullptr;
    backend_instance_t *i = edge_open_module(t, MODULE_DIR "/edges.wasm",
        &module);
    int failed;

    if (!i)
        return (adopt_fail("edges did not make an instance"));
    failed = adopt_say_refused("an export that answers nothing",
        !t->api.instance_get_func(i, "voidinit", &t->err), &t->err);
    failed += adopt_say_refused("an export that is not a function",
        !t->api.instance_get_func(i, "glob", &t->err), &t->err);
    t->api.instance_destroy(i);
    t->api.module_destroy(module);
    return (failed != 0);
}

static int edge_trap(adopt_t *t)
{
    backend_module_t *module = nullptr;
    backend_instance_t *i = edge_open_module(t, MODULE_DIR "/trapstart.wasm",
        &module);
    int32_t status = 0;
    int failed;

    if (!i)
        return (adopt_fail("trapstart did not make an instance"));
    failed = adopt_say_refused("a module whose start traps",
        adopt_run(t, i, "init", &status) != 0, &t->err);
    t->api.instance_destroy(i);
    t->api.module_destroy(module);
    return (failed);
}

static int edge_trap_silent(adopt_t *t)
{
    backend_module_t *module = nullptr;
    backend_instance_t *i = edge_open_module(t, MODULE_DIR "/stray.wasm",
        &module);
    backend_func_t *f = nullptr;
    int32_t status = 0;

    if (i)
        f = t->api.instance_get_func(i, "init", nullptr);
    if (!f || !t->api.call(f, &status, nullptr))
        return (adopt_fail("a module that cannot instantiate ran its init"));
    printf("a module that cannot instantiate, with no room for a reason, is "
        "refused in silence\n");
    t->api.instance_destroy(i);
    t->api.module_destroy(module);
    return (0);
}

static int edge_three(adopt_t *t)
{
    backend_err_t err = {};
    backend_memory_import_t three[3] = {{ "bridge", "block", t->memory },
        { "bridge", "block", t->memory }, { "bridge", "spare", t->memory }};
    backend_instance_t *i = t->api.instance_create(t->module, three, 3, &err);

    if (i)
        t->api.instance_destroy(i);
    return (adopt_say_refused("three memories, the second a repeated name",
        !i, &err));
}

static int edge_header(adopt_t *t)
{
    backend_err_t err = {};
    backend_memory_import_t own[1] = {{ "bridge", "private", t->memory }};
    uint32_t kept;
    backend_instance_t *i;

    memcpy(&kept, t->block + 132, sizeof(kept));
    memcpy(t->block + 132, &t->in.header, sizeof(kept));
    i = t->api.instance_create(t->module, own, 1, &err);
    memcpy(t->block + 132, &kept, sizeof(kept));
    if (i)
        t->api.instance_destroy(i);
    printf("a header of %u bytes: %s\n", t->in.header, i ? "made" : err.text);
    return (0);
}

static int edge_bare(adopt_t *t)
{
    backend_err_t err = {};
    backend_module_t *module = adopt_compile(t, MODULE_DIR "/twin-check.wasm",
        0, &err);
    backend_memory_import_t lent[1] = {{ "bridge",
        t->in.lend ? "private" : "shared", t->memory }};
    uint32_t size = 148;
    uint32_t kept;
    backend_instance_t *i = nullptr;

    if (!module)
        return (adopt_fail("twin_check did not compile: %s", err.text));
    memcpy(&kept, t->block + 132, sizeof(kept));
    memcpy(t->block + 132, &size, sizeof(size));
    i = t->api.instance_create(module, lent, 1, &err);
    memcpy(t->block + 132, &kept, sizeof(kept));
    printf("a module that imports a private memory: %s\n",
        i ? "made" : err.text);
    if (i)
        t->api.instance_destroy(i);
    t->api.module_destroy(module);
    return (0);
}

/*
** Gives twin-check the memories of one bad input, with a header of size, and
** prints the refusal. With given-good, each input is good, and is made.
*/
static void give_one(adopt_t *t, const char *what,
    const backend_memory_import_t *given, uint32_t size)
{
    backend_err_t err = {};
    backend_module_t *module = adopt_compile(t, MODULE_DIR "/twin-check.wasm",
        0, &err);
    uint32_t kept;
    backend_instance_t *i = nullptr;

    memcpy(&kept, t->block + 132, sizeof(kept));
    memcpy(t->block + 132, &size, sizeof(size));
    i = module ? t->api.instance_create(module, given, 2, &err) : nullptr;
    memcpy(t->block + 132, &kept, sizeof(kept));
    printf("given %s: %s\n", what, i ? "made" : err.text);
    if (i)
        t->api.instance_destroy(i);
    if (module)
        t->api.module_destroy(module);
}

/*
** The order of the refusals of BB-Native: the header first, then in the
** order of the memories a null one, another namespace, and a second one.
*/
static int edge_given(adopt_t *t)
{
    bool good = t->in.given_good;
    const char *ns = good ? "bridge" : "other";
    backend_memory_import_t null[2] = { { "bridge", "shared",
        good ? t->memory : nullptr }, { "bridge", "private", t->memory } };
    backend_memory_import_t other[2] = { { ns, "private", t->memory },
        { "bridge", good ? "shared" : "private", t->memory } };
    backend_memory_import_t twice[2] = { { "bridge", "private", t->memory },
        { "bridge", good ? "shared" : "private", t->memory } };
    backend_memory_import_t bare[2] = { { "bridge", "shared", t->memory },
        { "bridge", "private", good ? t->memory : nullptr } };
    backend_memory_import_t alone[2] = { { ns, "private", t->memory },
        { "bridge", "shared", t->memory } };

    give_one(t, "a null shared memory", null, 148);
    give_one(t, "a null private memory", bare, 148);
    give_one(t, "the private memory of another namespace", alone, 148);
    give_one(t, "the private memory of another namespace, then again", other,
        148);
    give_one(t, "the private memory 2 times", twice, 148);
    give_one(t, "a header of another size of another namespace", other,
        good ? 148 : 200);
    return (0);
}

/*
** An instance gets no memory. copy-grow imports no private memory, so it is
** made with none. With plain-private, the module imports one, and is refused.
*/
static int edge_plain(adopt_t *t)
{
    backend_err_t err = {};
    backend_module_t *module = adopt_compile(t, t->in.plain_module, 0, &err);
    backend_instance_t *i = nullptr;

    if (!module)
        return (adopt_fail("%s did not compile: %s", t->in.plain_module,
            err.text));
    i = t->api.instance_create(module, nullptr, 0, &err);
    printf("a module lent no private memory: %s\n", i ? "made" : err.text);
    if (i)
        t->api.instance_destroy(i);
    t->api.module_destroy(module);
    return (0);
}

/*
** Runs init, then fall, which traps, then after. The export __stack_pointer
** of stack-func is a function, and the module has no mutable global, so after
** still runs. stack-globals also has a mutable global that it does not export,
** and stack-immutable exports an immutable one as __stack_pointer: the backend
** refuses each call after the trap. init of stack-moved moves the stack
** pointer from 1024 to 960 for good, and fall moves it to 900: after gives
** the stack pointer that the backend puts back.
*/
static int edge_stack(adopt_t *t)
{
    backend_err_t err = {};
    backend_module_t *module = adopt_compile(t, t->in.stack_module, 0, &err);
    backend_instance_t *i = nullptr;
    int32_t status = -1;

    if (!module)
        return (adopt_fail("%s did not compile: %s", t->in.stack_module,
            err.text));
    i = t->api.instance_create(module, nullptr, 0, &err);
    if (!i) {
        t->api.module_destroy(module);
        return (adopt_fail("%s made no instance: %s", t->in.stack_module,
            err.text));
    }
    (void)adopt_run(t, i, "init", &status);
    (void)adopt_run(t, i, "fall", &status);
    if (adopt_run(t, i, "after", &status))
        printf("a call after a trap: %s\n", t->err.text);
    else
        printf("a call after a trap: it gives %d\n", status);
    t->api.instance_destroy(i);
    t->api.module_destroy(module);
    return (0);
}

static int edge_no_err(adopt_t *t, backend_instance_t *one)
{
    if (t->api.instance_get_func(one, "missing", nullptr))
        return (adopt_fail("a missing export was found"));
    printf("a missing export with no room for a reason is refused in silence\n");
    return (0);
}

int adopt_check_edges(adopt_t *t, backend_instance_t *one)
{
    return (edge_keyless(t) || edge_wide(t) || edge_source(t)
        || edge_adopt_bad(t) || edge_imports(t) || edge_unmetered(t, one)
        || edge_own_grow(t) || edge_exports(t) || edge_trap(t)
        || edge_trap_silent(t) || edge_three(t) || edge_header(t) || edge_bare(t)
        || edge_plain(t) || edge_stack(t) || edge_given(t)
        || edge_no_err(t, one));
}

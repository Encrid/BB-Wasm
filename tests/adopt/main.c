/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "adopt.h"
#include "rows.h"

static int run_all(adopt_t *t)
{
    backend_instance_t *one = adopt_make_instance(t);
    int failed = adopt_check_write(t, one) || adopt_check_two_stores(t, one)
        || adopt_check_stray(t, one) || adopt_check_host_function(t)
        || adopt_check_timed_calls(t) || adopt_check_refusals(t, one)
        || adopt_check_edges(t, one) || adopt_check_margin(t, false)
        || adopt_check_slice(t) || adopt_check_copy(t);

    t->api.instance_destroy(one);
    return (failed);
}

static void say_release(adopt_t *t)
{
    uint32_t kept = 0;

    memset(t->block + 16, 0, t->in.cleared);
    t->api.memory_release(t->memory);
    memcpy(&kept, t->block + 16, sizeof(kept));
    printf("after memory_release: the block keeps %08" PRIX32 " at 16\n",
        kept);
}

static int run(int argc, char **argv)
{
    adopt_t t = {};
    int failed;

    adopt_set_input(&t, argc > 1 ? argv[1] : "");
    if (adopt_open(&t))
        return (1);
    if (argc > 1 && !strcmp(argv[1], "below"))
        failed = adopt_check_margin(&t, true);
    else
        failed = run_all(&t);
    t.api.module_destroy(t.module);
    say_release(&t);
    t.api.backend_destroy(t.be);
    os_release(t.block, t.reserved);
    backend_close(t.lib);
    return (failed);
}

int main(int argc, char **argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    return (argc > 1 ? run(argc, argv) : rows_run(run));
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "adopt.h"

static const enum backend_type ADOPT_RESULTS[1] = { BACKEND_I32 };

static int ping([[maybe_unused]] void *ud, const uint64_t *args,
    uint64_t *results)
{
    results[0] = args[0] + args[1];
    return (0);
}

static backend_instance_t *make_host(adopt_t *t, backend_module_t **host,
    enum backend_capability demands)
{
    backend_sig_t sig = { .params = t->in.params,
        .param_count = t->in.param_count, .results = ADOPT_RESULTS,
        .result_count = 1 };
    backend_entry_t entry = { t->in.module, t->in.field, ping, nullptr,
        &sig };
    backend_instance_t *i = nullptr;

    *host = adopt_compile(t, MODULE_DIR "/host.wasm", demands, &t->err);
    if (*host)
        i = t->api.instance_create(*host, nullptr, 0, &t->err);
    if (i && t->api.define_func(i, &entry, &t->err))
        return (nullptr);
    return (i);
}

int adopt_check_host_function(adopt_t *t)
{
    backend_module_t *host;
    backend_instance_t *i = make_host(t, &host, 0);
    int32_t status = -1;

    if (!i || adopt_run(t, i, "init", &status) || status != 16)
        return (adopt_fail("a host function: %d: %s", status, t->err.text));
    printf("a host function: called with an i32 and an i64, answered %d\n",
        status);
    t->api.instance_destroy(i);
    t->api.module_destroy(host);
    return (0);
}

/*
** Makes 1 timed call. An interrupt that comes at or after the deadline of the
** call is no fault: the machine gave the call no time. The call is then made
** again. An interrupt before that deadline is a fault under any load. Gives 1
** when the call gave its result, 0 when it stopped late, or -1 on a fault.
*/
static int call_timed(adopt_t *t, backend_instance_t *i, backend_func_t *f,
    int k)
{
    uint64_t start = os_get_now();
    int32_t status = -1;
    int failed;
    uint64_t stop;

    t->api.instance_set_timeout(i, ADOPT_TIMEOUT);
    failed = t->api.call(f, &status, &t->err);
    stop = os_get_now();
    if (!failed && status == 16)
        return (1);
    if (failed > 0 && strstr(t->err.text, "interrupt")
        && stop - start >= ADOPT_TIMEOUT)
        return (0);
    adopt_fail("timed call %d: start %" PRIu64 ", deadline %" PRIu64
        ", stop %" PRIu64 ": %d: %s", k, start, start + ADOPT_TIMEOUT, stop,
        status, t->err.text);
    return (-1);
}

static int call_all(adopt_t *t, backend_instance_t *i, backend_func_t *f)
{
    int late = 0;
    int tries = 0;
    int k = 0;
    int got;

    while (k < ADOPT_CALLS && tries < ADOPT_TRIES) {
        got = call_timed(t, i, f, k);
        if (got < 0)
            return (1);
        k += got;
        late += !got;
        tries = got ? 0 : tries + 1;
    }
    printf("timed calls that stopped after their deadline: %d\n", late);
    if (k < ADOPT_CALLS)
        return (adopt_fail("timed call %d: no result in %d calls", k, tries));
    printf("%d timed calls back to back: none stopped before its deadline\n",
        k);
    return (0);
}

int adopt_check_timed_calls(adopt_t *t)
{
    backend_module_t *timed;
    backend_instance_t *i = make_host(t, &timed, BACKEND_TIMEOUT);
    backend_func_t *f = nullptr;

    if (i)
        f = t->api.instance_get_func(i, t->in.timed, &t->err);
    if (!f)
        return (adopt_fail("timed calls: %s", t->err.text));
    if (call_all(t, i, f))
        return (1);
    t->api.instance_destroy(i);
    t->api.module_destroy(timed);
    return (0);
}

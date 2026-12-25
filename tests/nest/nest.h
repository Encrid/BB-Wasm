/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_NEST_H
    #define TEST_NEST_H

    #include "bridge_backend.h"
    #include "os.h"

constexpr uint32_t NEST_SEEDS = 4'096;
constexpr uint32_t NEST_STEPS = 5;
constexpr uint32_t NEST_INNER = 3;
constexpr uint32_t NEST_FORCED = 9;
constexpr uint64_t NEST_TIGHT = 10;
constexpr uint64_t NEST_ROOM = 10'000'000;
constexpr uint64_t NEST_MS = 1'000'000;
constexpr uint32_t NEST_LATE = 1'000;
constexpr uint32_t NEST_LATE_CUT = 8;
constexpr uint32_t NEST_FAILS_CUT = 8;
constexpr uint32_t NEST_LATE_THREADS = 200;
constexpr size_t NEST_CLOCK_STACK = 64 << 10;
constexpr uint64_t NEST_THREAD_LONG = 60'000 * NEST_MS;
constexpr uint64_t NEST_THREAD_SHORT = 200 * NEST_MS;
constexpr int64_t NEST_WASM_STACK = 512 << 10;
constexpr int64_t NEST_MARGIN = 64 << 10;
constexpr size_t NEST_THREAD_STACK = (size_t)(NEST_WASM_STACK + NEST_MARGIN
    + (256 << 10));
constexpr int NEST_NO_THREAD = -2;

#include <stdatomic.h>

enum nest_limit { NEST_NONE, NEST_TIME, NEST_WORK, NEST_LIMITS };

enum nest_via { NEST_SAME, NEST_OTHER, NEST_THROUGH, NEST_VIAS };

enum nest_reach {
    NEST_TIME_INNER,
    NEST_TIME_SPIN,
    NEST_WORK_SET,
    NEST_WORK_SPIN,
    NEST_FITS_DRAINED,
    NEST_FREE_TIMED,
    NEST_INNER_SPENT,
    NEST_ALONE,
    NEST_OTHER_SEEN,
    NEST_THROUGH_SPIN,
    NEST_TIME_OTHER,
    NEST_TIME_THROUGH,
    NEST_KINDS
};

typedef struct {
    uint64_t work;
    uint64_t time;
    bool spin;
    bool ran;
    enum nest_via via;
    int failed;
    char text[64];
} nest_inner_t;

typedef struct {
    enum nest_limit limit;
    uint64_t amount;
    uint32_t count;
    bool fits;
    nest_inner_t inner[NEST_INNER];
} nest_step_t;

typedef struct {
    uint64_t deadline;
    uint32_t from;
    bool past;
} nest_end_t;

typedef struct {
    backend_api_t api;
    backend_err_t err;
    void *lib;
    backend_t *be;
    backend_module_t *m;
    backend_module_t *plain;
    backend_instance_t *i;
    backend_instance_t *other;
    backend_instance_t *pass;
    backend_func_t *f[6];
    backend_func_t *f_other[6];
    backend_func_t *f_pass;
    nest_inner_t *cur;
    backend_instance_t *cur_at;
    backend_func_t *cur_f;
    uint64_t start;
    uint64_t spent;
    os_event_t *wake;
    os_thread_t *clock;
    atomic_uint beats;
    atomic_bool quit;
    uint32_t late;
    nest_end_t end;
    nest_end_t t_end;
    uint64_t latest;
    uint32_t latest_beats;
    backend_instance_t *t_i;
    backend_func_t *t_f;
    backend_func_t *t_first;
    uint64_t t_timeout;
    uint64_t t_start;
    uint64_t t_spent;
    int t_failed;
    int32_t t_status;
    char t_text[64];
    atomic_bool t_inside;
    atomic_bool t_stop;
    atomic_bool t_over;
    nest_step_t step;
    uint32_t reach[NEST_KINDS];
} nest_t;

enum nest_func { NEST_OUTER_TIME, NEST_OUTER_WORK, NEST_SHORT, NEST_JUST,
    NEST_SPIN_TIME, NEST_SPIN_WORK };

int nest_open(nest_t *n, const char *build);
void nest_close(nest_t *n);
int nest_make_instance(nest_t *n);
void nest_plan(nest_step_t *step, uint64_t *rng, uint32_t forced);
void nest_reach(nest_t *n);
bool nest_set(const nest_step_t *s);
bool nest_timed(const nest_step_t *s);
int nest_check(nest_t *n, uint64_t seed, uint32_t k, int failed);
backend_instance_t *nest_instance(nest_t *n, backend_module_t *m,
    bool thread);
int nest_threads(nest_t *n);
int nest_clock_start(nest_t *n);
void nest_clock_stop(nest_t *n);
bool nest_is_late(nest_t *n, nest_end_t *end);
void nest_note_stop(nest_t *n, int failed);

#endif

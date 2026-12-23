/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_NEST_H
    #define TEST_NEST_H

    #include "bridge_backend.h"

constexpr uint32_t NEST_SEEDS = 4'096;
constexpr uint32_t NEST_STEPS = 5;
constexpr uint32_t NEST_INNER = 3;
constexpr uint32_t NEST_FORCED = 6;
constexpr uint64_t NEST_TIGHT = 10;
constexpr uint64_t NEST_ROOM = 10'000'000;
constexpr uint64_t NEST_MS = 1'000'000;
constexpr uint64_t NEST_LATE = 150 * NEST_MS;

enum nest_limit { NEST_NONE, NEST_TIME, NEST_WORK, NEST_LIMITS };

enum nest_reach {
    NEST_TIME_INNER,
    NEST_TIME_SPIN,
    NEST_WORK_SET,
    NEST_WORK_SPIN,
    NEST_FITS_DRAINED,
    NEST_FREE_TIMED,
    NEST_INNER_SPENT,
    NEST_ALONE,
    NEST_KINDS
};

typedef struct {
    uint64_t work;
    uint64_t time;
    bool spin;
    bool ran;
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
    backend_api_t api;
    backend_err_t err;
    void *lib;
    backend_t *be;
    backend_module_t *m;
    backend_instance_t *i;
    backend_func_t *f[6];
    uint64_t start;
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

#endif

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_TWIN_HOST_H
    #define TEST_TWIN_HOST_H

    #include <stddef.h>

    #include "bridge.h"
    #include "bridge_abi.h"

constexpr uint32_t TWIN_SETTINGS = 8;

/* The world of one twin row, and its config. */
typedef struct twin {
    const char *what;
    const char *arg;
    bridge_setting_t settings[TWIN_SETTINGS];
    bridge_backend_t backends[1];
    const char *phases[2];
    bridge_config_t cfg;
    bridge_sink_fn_t sink;
    void *ud;
    bridge_world_t *w;
    bool raw;
} twin_t;

typedef struct {
    const char *name;
    void (*run)(twin_t *h);
    const char *arg;
    void (*set)(twin_t *h);
} twin_case_t;

void twin_init(twin_t *h, int argc, char **argv);
int twin_run(twin_t *h, const twin_case_t *cases, size_t count);
[[nodiscard]] int twin_open(twin_t *h);
void twin_close(twin_t *h);
void twin_load(twin_t *h, const bridge_artifact_t *a);
void twin_frames(bridge_world_t *w, int count);

void twin_setup(twin_t *h);
void twin_state(bridge_artifact_t *a, const char *identity, const char *name);
void twin_backend(twin_t *h, bool cut);
const char *twin_fault(void);
void twin_free(void);

int twin_fault_at(const char *text, int len);
bool twin_failed(const char *text, int len);
void twin_hear(void *ud, const bridge_record_t *r);
void twin_set(twin_t *h);

int twin_capture(const char *path);
void twin_release(int saved);
int twin_expect(const char *expect, const char *path, const char *section);

void test_run_phases(twin_t *h, const char *const *phases, uint32_t count);
void test_run_twin(twin_t *h);
void test_run_reach(twin_t *h);
void test_run_check(twin_t *h);
void test_run_sort(twin_t *h);
void test_run_walk(twin_t *h);
void test_run_lookup(twin_t *h);
void test_run_sched(twin_t *h);
void test_run_query(twin_t *h);
void test_run_ref(twin_t *h);
void test_run_clone(twin_t *h);
void test_run_column(twin_t *h);
void test_run_edge(twin_t *h);
void test_run_kept(twin_t *h);
void test_run_leave(twin_t *h);
void test_run_list(twin_t *h);
void test_run_post(twin_t *h);
void test_run_slices(twin_t *h);
void test_run_statics(twin_t *h);
void test_run_gen(twin_t *h);
void test_run_slicegen(twin_t *h, uint64_t seed);

#endif

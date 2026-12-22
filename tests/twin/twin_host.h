/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_TWIN_HOST_H
    #define TEST_TWIN_HOST_H

    #include "host.h"

void twin_state(bridge_artifact_t *a, const char *identity, const char *name);
const char *twin_fault(void);
void twin_free(void);

int twin_fault_at(const char *text, int len);
void twin_hear(void *ud, const bridge_record_t *r);
void twin_set(host_t *h);

void test_run_phases(host_t *h, const char *const *phases, uint32_t count);
void test_run_twin(host_t *h);
void test_run_reach(host_t *h);
void test_run_check(host_t *h);
void test_run_sort(host_t *h);
void test_run_walk(host_t *h);
void test_run_lookup(host_t *h);
void test_run_sched(host_t *h);
void test_run_query(host_t *h);
void test_run_ref(host_t *h);
void test_run_clone(host_t *h);
void test_run_column(host_t *h);
void test_run_edge(host_t *h);
void test_run_kept(host_t *h);
void test_run_leave(host_t *h);
void test_run_list(host_t *h);
void test_run_post(host_t *h);
void test_run_slices(host_t *h);
void test_run_statics(host_t *h);
void test_run_gen(host_t *h);
void test_run_slicegen(host_t *h, uint64_t seed);

#endif

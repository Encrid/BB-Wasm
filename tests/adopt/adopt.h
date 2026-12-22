/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_ADOPT_H
    #define TEST_ADOPT_H

    #include "bridge_backend.h"
    #include "os.h"

constexpr uint32_t ADOPT_PAGE = 65'536;
constexpr size_t ADOPT_STACK = 1 << 20;
constexpr int64_t ADOPT_WASM_STACK = 512 << 10;
constexpr int64_t ADOPT_MARGIN = 64 << 10;
constexpr size_t ADOPT_ROOM = 16 << 10;
constexpr uint32_t ADOPT_SETTING_COUNT = 7;

typedef struct {
    uint64_t block_len;
    int64_t guard;
    enum backend_type params[2];
    uint32_t param_count;
    const char *module;
    const char *field;
    const char *store_field;
    uint32_t store_imports;
    const char *stray;
    const char *timed;
    uint32_t cleared;
    uint32_t header;
    uint32_t lend;
    uint32_t find;
    uint32_t queued;
    uint32_t old;
    uint32_t copy_ran;
    uint32_t given_good;
    uint64_t copy_limit;
    const char *copy_module;
    const char *plain_module;
    const char *stack_module;
} adopt_in_t;

typedef struct {
    backend_api_t api;
    backend_err_t err;
    adopt_in_t in;
    void *lib;
    backend_t *be;
    backend_module_t *module;
    backend_memory_t *memory;
    unsigned char *block;
    size_t reserved;
} adopt_t;

typedef struct {
    adopt_t *t;
    const char *name;
    int rounds;
    int failed;
} adopt_job_t;

typedef struct {
    backend_t *be;
    backend_module_t *module;
    backend_instance_t *instance;
    backend_func_t *f;
} adopt_side_t;

typedef struct {
    adopt_t *t;
    bool below;
    bool called;
    void *bytes;
    size_t len;
    unsigned long long left;
    adopt_side_t side[2];
    backend_err_t err;
} adopt_margin_t;

void *adopt_read_file(const char *path, size_t *len);

backend_module_t *adopt_compile(adopt_t *t, const char *path,
    enum backend_capability demands, backend_err_t *err);

backend_t *adopt_start_backend(const adopt_t *t, int64_t stack,
    backend_err_t *err);

backend_instance_t *adopt_make_instance(adopt_t *t);

int adopt_run(adopt_t *t, backend_instance_t *i, const char *name,
    int32_t *status);

[[gnu::format(printf, 1, 2)]] int adopt_fail(const char *format, ...);

int adopt_open(adopt_t *t);
void adopt_set_input(adopt_t *t, const char *word);
int adopt_check_write(adopt_t *t, backend_instance_t *one);
int adopt_check_two_stores(adopt_t *t, backend_instance_t *one);
int adopt_check_stray(adopt_t *t, backend_instance_t *one);
int adopt_check_host_function(adopt_t *t);
int adopt_check_timed_calls(adopt_t *t);
int adopt_check_functions(adopt_t *t, backend_instance_t *one);
int adopt_check_refusals(adopt_t *t, backend_instance_t *one);
int adopt_check_edges(adopt_t *t, backend_instance_t *one);
int adopt_check_margin(adopt_t *t, bool below);
int adopt_check_slice(adopt_t *t);
int adopt_check_copy(adopt_t *t);

int adopt_say_refused(const char *what, bool refused,
    const backend_err_t *err);

#endif

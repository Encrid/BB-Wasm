/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_TWIN_DIRECT_H
    #define TEST_TWIN_DIRECT_H

    #include "bridge_backend.h"

constexpr uint32_t TWIN_BLOCK = 2 * 65'536;
constexpr uint32_t TWIN_DIRECT_GEN = 16;

/*
** What twin_direct_open loads: the module twin-check for the headers, or the
** module twin-rows for the slices. A BLIND use drops one check: the header
** check of the backend, or the bound of the slice in the module.
*/
typedef enum {
    TWIN_HEADERS,
    TWIN_HEADERS_BLIND,
    TWIN_SLICES,
    TWIN_SLICES_BLIND,
} twin_use_t;

typedef struct {
    backend_api_t api;
    void *lib;
    backend_t *be;
    unsigned char *block;
    size_t reserved;
    backend_memory_t *memory;
    backend_module_t *module;
} twin_direct_t;

int twin_direct_open(twin_direct_t *t, twin_use_t use, backend_err_t *err);
void twin_direct_close(twin_direct_t *t);
backend_instance_t *twin_lend(twin_direct_t *t, const char *field,
    uint32_t size, backend_err_t *err);
void twin_bound(twin_direct_t *t, uint64_t seed);

#endif

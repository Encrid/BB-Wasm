/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "adopt.h"

constexpr size_t SLICE_SIZE_AT = 132;
constexpr size_t SLICE_AT = 148;

typedef struct {
    const char *what;
    uint32_t size;
    uint32_t packed;
} slice_put_t;

static const slice_put_t SLICE_PUTS[] = {
    { "a header of 152 bytes with slice 2 of 2", 152, 2u | 2u << 16 },
    { "a header of 152 bytes with slice 0 of 0", 152, 0 },
    { "a header of 148 bytes", 148, 0 }
};

static int slice_walk(adopt_t *t, backend_module_t *module,
    const slice_put_t *put, int32_t *rows)
{
    backend_memory_import_t own[1] = {{ "bridge", "private", t->memory }};
    uint32_t kept[2];
    backend_instance_t *i;
    int failed;

    memcpy(&kept[0], t->block + SLICE_SIZE_AT, sizeof(kept[0]));
    memcpy(&kept[1], t->block + SLICE_AT, sizeof(kept[1]));
    memcpy(t->block + SLICE_SIZE_AT, &put->size, sizeof(put->size));
    memcpy(t->block + SLICE_AT, &put->packed, sizeof(put->packed));
    i = t->api.instance_create(module, own, 1, &t->err);
    failed = !i || adopt_run(t, i, "rows", rows);
    if (i)
        t->api.instance_destroy(i);
    memcpy(t->block + SLICE_SIZE_AT, &kept[0], sizeof(kept[0]));
    memcpy(t->block + SLICE_AT, &kept[1], sizeof(kept[1]));
    return (failed);
}

int adopt_check_slice(adopt_t *t)
{
    backend_err_t err = {};
    backend_module_t *module = adopt_compile(t, t->in.old
        ? MODULE_DIR "/slice-rows-old.wasm" : MODULE_DIR "/slice-rows.wasm",
        0, &err);
    int32_t rows = 0;
    int failed = 0;

    if (!module)
        return (adopt_fail("slice_rows did not compile: %s", err.text));
    for (size_t k = 0; !failed && k < sizeof(SLICE_PUTS) / sizeof(*SLICE_PUTS);
        k++) {
        failed = slice_walk(t, module, &SLICE_PUTS[k], &rows);
        if (!failed)
            printf("%s: walks %d of 10 rows\n", SLICE_PUTS[k].what, rows);
    }
    t->api.module_destroy(module);
    return (failed ? adopt_fail("slice_rows did not run: %s", t->err.text) : 0);
}

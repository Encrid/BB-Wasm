/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"
#include "sweep.h"

static bool sweep_one(host_t *h, const bridge_artifact_t *a, unsigned at,
    unsigned *kept)
{
    int failed;
    bool told;

    test_sweep("calloc", at);
    failed = bridge_load(h->w, a);
    told = sweep_is_refused();
    test_sweep("calloc", 0);
    if (told && !failed) {
        (*kept)++;
        (void)bridge_unload(h->w, a->cfg.identity);
    }
    if (!told)
        printf("%s: %s\n", a->cfg.identity, failed ? "not loaded" : "loaded");
    return (told);
}

void test_load_swept(host_t *h)
{
    char identity[64];
    bridge_artifact_t a;
    unsigned kept = 0;
    unsigned at = 1;

    if (host_open(h))
        return;
    test_state_small(&a, identity, h->arg);
    while (sweep_one(h, &a, at, &kept))
        at++;
    printf("loads in spite of a refused calloc: %u\n", kept);
    host_close(h);
}

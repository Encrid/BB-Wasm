/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>

#include "cases.h"

void test_run_phases(host_t *h, const char *const *phases, uint32_t count)
{
    uint32_t i = 0;

    while (i < count) {
        printf("%s\n", phases[i]);
        if (bridge_run_phase(h->w, phases[i]))
            printf("  refused\n");
        i++;
    }
}

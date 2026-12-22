/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stdio.h>
#include <string.h>

#include "twin_host.h"

int twin_fault_at(const char *text, int len)
{
    const char *fault = twin_fault();
    size_t n = strlen(fault);
    int at = 0;

    while (at + (int)n <= len && memcmp(text + at, fault, n))
        at++;
    return (at + (int)n <= len ? at : -1);
}

void twin_hear([[maybe_unused]] void *ud, const bridge_record_t *r)
{
    const char *identity = r->identity ? r->identity : "-";
    const char *system = r->system ? r->system : "-";
    int at = twin_fault_at(r->text, (int)r->len);

    printf("record[%d] %s/%s: %.*s%s %u %u\n", r->level, identity, system,
        at < 0 ? (int)r->len : at, r->text, at < 0 ? "" : "fault", r->arg[0],
        r->arg[1]);
}

void twin_set(host_t *h)
{
    h->sink = twin_hear;
}

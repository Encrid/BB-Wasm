/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "twin_host.h"

void twin_state(bridge_artifact_t *a, const char *identity, const char *name)
{
    host_state_wasm(a, identity, name);
}

const char *twin_fault(void)
{
    return ("trapped: ");
}

void twin_free(void)
{
    host_free_modules();
}

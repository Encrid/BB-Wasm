/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"

uint32_t add_named(const char *name)
{
    return (BRIDGE_ADD_SYSTEM(name, "first", nullptr, 0, nullptr, 0,
        nullptr, 0));
}

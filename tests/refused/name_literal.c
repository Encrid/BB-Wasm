/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"

static const char NAME[] = "found_window";

uint32_t add_named(void)
{
    return (BRIDGE_ADD_SYSTEM("found_request", "first", nullptr, 0, nullptr,
        0, nullptr, 0) + BRIDGE_ADD_SYSTEM(NAME, "first", nullptr, 0,
        nullptr, 0, nullptr, 0));
}

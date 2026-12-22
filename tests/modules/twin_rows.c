/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"
#include "twin_gen.h"

BRIDGE_MODULE;

BRIDGE_FUNC(init)
{
    return (0);
}

/* Gives the count of rows of TWIN_BOUND_ROWS that the slice of a call walks. */
BRIDGE_FUNC(rows)
{
    return ((int)(BRIDGE_SLICE_END(TWIN_BOUND_ROWS)
        - BRIDGE_SLICE_FIRST(TWIN_BOUND_ROWS)));
}

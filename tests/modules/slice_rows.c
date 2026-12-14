/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_module.h"

BRIDGE_MODULE;

constexpr uint32_t SLICE_ROWS = 10;

/*
** Gives the count of rows that the slice of the call walks, of a table of
** SLICE_ROWS rows. OLD reads a slice of a count of 0 as slice 0 of 1, as the
** earlier fallback did: then the call walks all the rows.
*/
BRIDGE_FUNC(rows)
{
    uint32_t first = BRIDGE_SLICE_FIRST(SLICE_ROWS);
    uint32_t end = BRIDGE_SLICE_END(SLICE_ROWS);

    if (OLD && !bridge_get_slice().slices)
        end = SLICE_ROWS;
    return ((int)(end - first));
}

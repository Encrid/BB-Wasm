# include/bridge_wasm_kept.h

Some components live outside the table rows: a singleton, a sparse set, or a direct-indexed column.
This header asks the accessors about them, and tells from the private header whether a table holds a type.
`bridge_has` answers for each storage kind: for a table or a toggle, it reads the location of the id, then `bridge_has_column`. For a toggle, it does not read the bit.

## The cut

The define `BRIDGE_KEPT_CUT_TABLE` makes the constant `BRIDGE_KEPT_NO_TABLE` true: then `bridge_has_column` reads the cell of table 0 for each table. The header refuses the define in a build that does not set `BB_WASM_TEST_BUILD`.
The module `wtrig-cut-table` sets both. It is the false of the row of `bridge_has_column` in the case of `tests/rules/triggers.c`: see `docs/extern/bridge_wasm_observer.h.md`, *The cuts*.

## Functions

| Function | Result |
| --- | --- |
| `bridge_has` | Gives whether a live entity has a component, in each storage kind. A tag counts. A singleton gives 1 while it has a value, for each id. |
| `bridge_has_column` | Gives 1 when a table holds a type, from `column_base`, and 0 when it does not. A tag counts. |

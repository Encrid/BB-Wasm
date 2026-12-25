# include/bridge_wasm_acc.h

This header declares the host calls a module imports and the accessors that reach its two other memories.
`docs/intern/bridge_wasm.wat.md` gives the accessors; this header names them for C.

## The imports and the macros

`BRIDGE_IMPORT`, `BRIDGE_ACC` and `BRIDGE_EXPORT` mark a function as a host call, an accessor, or a module export.
The host calls are the load-time and phase entries: declare, add_system, observe, spawn, destroy, attach, detach, alloc, describe, find, queued, holders, clone, resize and send.
The host call of a failed check is `bridge.fail`, below.
`BRIDGE_HEADER` reads a field of the private header by its offset.

## The import bridge.fail

A module that uses an accessor imports `bridge.fail` from the backend: `docs/intern/wasm_check.c.md`.
An accessor calls it with the code of the check that failed, then traps: `docs/extern/bridge_check.h.md`.
The headers of this backend call it through `bridge_check_failed` at each check that they make for a module.
`bridge_check_failed` traps after the call, so the module stops even if the call returns.
This import is a change of the ABI of a module. The ABI version stays 1, as each version does before the first release.

## Types

`bridge_wasm_column_t` states a column span for `acc_column_get` and `acc_column_set`.
Its fields are `slot`, `table`, `first`, `count`, `field` and `width`, each of 32 bits, in this order.

## Functions

| Function | Result |
| --- | --- |
| `acc_get_*` and `acc_set_*` | Get and set a cell of the shared memory, by width and sign. |
| `acc_column_get` and `acc_column_set` | Copy a column span out or in, with one check: `docs/extern/bridge_wasm.h.md`, *A copy of a column*. |
| `acc_get_location` | Gives the location of an id, packed in 64 bits, or all ones for a dead id. |
| `acc_get_entity` | Gives the id that owns a table and a row. |
| `acc_get_rows` | Gives the row count of a table, from the table directory. |
| `acc_has` | Gives 1 when a slot kept outside a table is present for an id. |
| `acc_is_on` and `acc_set_toggle` | Read and set a row's bit in a toggle. |
| `acc_next_on` | Gives the next row on of a toggle from a row, by the count of the rows on. |
| `acc_get_own_32`, `acc_get_own_64` and `acc_set_own_32` | Get and set a value of the private memory. |
| `acc_copy_to_private`, `acc_copy_from_private`, `acc_copy_to_shared` and `acc_copy_from_shared` | Copy bytes between the module's own memory and the other two. |
| `acc_list_count` and `acc_list_room` | Give the count of a list field, at most its room, and its room. |
| `acc_list_get`, `acc_list_set` and `acc_list_copy` | Copy an item of a list out or in, or copy each item of a list out. |

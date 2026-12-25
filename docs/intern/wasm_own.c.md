# src/wasm_own.c

This file gives a module its own linear memory: a reservation of `reservation` bytes, with `guard` bytes after it.
wasmtime calls three callbacks to read the memory, grow it, and free it.

## The callbacks

`get_own` reports the committed size, the reserved capacity, and the base.
`grow_own` commits more pages up to the reservation; past it, or on a failed commit, it refuses.
`free_own` releases the whole reservation and guard, then frees the record.

`wasm_make_own` allocates the record, reserves the address space, commits the minimum, and fills the callbacks.
A failed allocation gives `out of memory`.
A memory that starts past the reservation gets no address space.
With no address space, it frees the record and gives an error.

## The cuts

`src/wasm_inside.h` gives 4 more defines for this file, with the guards that `docs/intern/wasm_stack.c.md`, *The cuts*, describes.
Each case of `tests/rules/own_rules.c` runs the cut build `wasm-own-rules-cut` with its cut as the false.
Each size of the rule past the reservation stays inside the guard. So a cut start or growth gets room, and the rule fails by its claim:

| Define | Cut |
| --- | --- |
| `WASM_CUT_OWN_START` | No check of the first size against the reservation. |
| `WASM_CUT_OWN_START_EDGE` | A first size equal to the reservation gets no room. |
| `WASM_CUT_OWN_GROW` | No check of a growth against the reservation. |
| `WASM_CUT_OWN_GROW_EDGE` | A growth to the reservation is refused. |

The rule `refuse` of `tests/backend_rule` runs 3 other cuts of this file: `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_SAY_OWN` | `WASM_SILENT_OWN` | refuse | A refused malloc of an own memory gives no reason. |
| `WASM_CUT_SAY_RESERVE` | `WASM_SILENT_RESERVE` | refuse | A refused reservation of an own memory gives no reason. |
| `WASM_CUT_COMMIT` | `WASM_NO_COMMIT_CHECK` | refuse | A refused commit of a grown own memory is not checked. |

## Functions

| Function | Result |
| --- | --- |
| `wasm_make_own` | Reserves a module's own memory and gives wasmtime the callbacks that manage it. |

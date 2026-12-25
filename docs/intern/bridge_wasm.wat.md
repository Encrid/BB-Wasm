# src/bridge_wasm.wat

This file holds the accessors a compiled module reaches Bridge's two other memories through.
A wasm instruction names the memory it loads, and no C compiler emits a load from a memory that is not the module's own.
So the accessors are written by hand in wasm text, where each load and store names its memory.

## The three memories

The module imports three memories: the shared world data, its own private data, and its own linear memory.
A module holds no shared address: it states a coordinate, and an accessor turns the coordinate into a bounded offset.
The document of the header `bridge_abi.h` of Bridge gives the capability table that the accessors read.

## resolve

`$resolve` maps a coordinate to an offset in the shared memory, or it traps.
It takes a slot, a packed location, a field, a width, and a flag that tells a store from a load.
`docs/extern/bridge_wasm.h.md`, *The macros* packs the location from a table and a row, or from an id.
`$resolve` reads the capability table from the private header, and branches on the `kind` of the slot:

1. It traps if the slot is past the declared types, or a store names a read-only type.
2. `$check_access` traps if the row of access of the system that runs denies the slot.
3. It traps if the field and the width run past the stride of the type. The sum is of 64 bits, so a field near 2^32 does not wrap it.
4. For a table or a toggle, it traps unless the row is below the row count. Then it returns the column base plus the row by the stride.
5. For a singleton, it returns the kept cell of the slot. The location can hold any id.
6. For a sparse set or a direct-indexed type, the location is the whole id. It traps for the id 0 and an index past the entity index.
   It traps for a generation that is not the generation of the entry.
7. For a sparse set, it reads the cell for the id, and traps when the cell is 0.
8. For a direct-indexed type, it tests the presence bit of the id, then takes the cell.
9. A message type stores no value, and Bridge gives 0 as its kept cell. It traps for each id, as an entity without the type.

Each branch adds the field, and each one traps when a bound does not hold.

Before each trap, the accessors call the import `bridge.fail` with the code of the check, and the comment beside the code names it: `docs/extern/bridge_check.h.md`.
So a trap of an accessor gives the same reason as the check of BB-Native: `docs/intern/wasm_check.c.md`.
A trap of step 9 comes after the checks of the id, as in `bridge_native_resolve_kept` of BB-Native.

`$check_access` reads `access` of the header, at offset 128. It is 0 while no system runs, and then only the grant counts.
Else it is the private offset of the row of the system or the observer that runs, with a byte for each slot.
A load needs `BRIDGE_READ` or more in the byte of the slot, and a store needs `BRIDGE_WRITE`.
The header points at the row counts and the blocks of the tables, which Bridge keeps in `$shared`.

## The accessors

Each accessor below builds on `$resolve` or reads the header the same way:

- `acc_get_*` and `acc_set_*` resolve by width, then read or write the shared memory. A store sets the flag, so a read-only type traps.
- `acc_column_get` and `acc_column_set` read a `bridge_wasm_column_t` from the own memory. `$column` checks that span once.
  Its checks are those of `$resolve` for a table or a toggle, for each row of the span, and the bound of the own memory.
  Each bound adds in 64 bits. If the width is the stride, the accessor makes one `memory.copy`. Else it copies 4 bytes at a time, then the bytes left.
- `acc_get_location` gives the table and the row of an id, or all ones when the id is dead. `acc_get_entity` gives the id of a row, from the block of its table.
- `acc_get_rows` gives the row count of a table. It traps when the id is past the tables of the header.
- `acc_has` tells whether a sparse, direct-indexed, or singleton slot holds a value for an id. Each other kind gives 0, a message type too.
- `acc_is_on` and `acc_set_toggle` read and write the presence bit of a row of a toggle. `$toggle_bits` checks the row, after `$toggle_column` checks the slot, the access, the write of a set, the kind and the table.
  This is the order of `bridge_native_check_cell` of BB-Native, so a call that fails 2 checks names the same check on both backends.
  `acc_set_toggle` checks the row itself, and keeps the column. When it flips the bit, it adds or takes 1 from the count 12 bytes before the column.
- `acc_next_on` reads the count of the rows on, 12 bytes before the column, after `$toggle_column`. A count of 0 gives the row count, and a count of each row gives the row with no test of a bit.
  Else it finds the next bit on with `i64.ctz`, a word of 64 rows at a time: `docs/extern/bridge_wasm_toggle.h.md`, *A walk of a toggle*.
- `acc_get_own_32`, `acc_get_own_64` and `acc_set_own_32` reach the private memory. `acc_set_own_32` writes 4 bytes, and traps unless all 4 stay below the published table.
  It also traps below the scratch arena, except at the 2 fields that a module writes: `scratch_used` at offset 12 and `ring_head` at offset 24.
- `acc_copy_to_private` copies into the scratch region: from the scratch arena, and below the published table. `acc_copy_from_private` copies out of the same region.
- Each of these accessors reads the start of the scratch arena from the field `scratch` of the header, at offset 4.
  It reads the start of the published table from offset 32. So it holds no copy of the place that Bridge gives the arena.
- `acc_copy_to_shared` copies into the shared memory, and stays inside one owned range. `acc_copy_from_shared` copies out, inside the arena bounds.
- `acc_set_own_32` and each of the 4 copies add the place and the length in 64 bits. So an end past 32 bits fails the check of its accessor, with its code. A sum in 32 bits wraps to a small end, and the copy then traps with no code.

## The cells of a list

Where the items of a list are and their room lie in a cell that only a barrier writes: https://github.com/Encrid/Bridge/blob/v0.19.0/docs/extern/bridge_abi.h.md#the-cells-of-a-list.
`$place` takes the steps that Bridge gives, and traps at each step that fails:

1. It resolves the head of the list, 8 bytes, through `$resolve`, with the flag of a store or a load.
2. It reads the record of the slot from `lists` of the header, at offset 144. It finds the list of the field.
   A slot with no record, or no list at the field, traps.
3. It finds the index of the entity. A table or a toggle reads the id from `blocks`, at offset 88. A singleton takes 0, and a kept type the low 32 bits of the id.
4. It reads `at` and `room` from the cell, and `count` from the row, bounded by `room`.
5. With `at` at 0, the items follow the head in the row. Else `at` plus `room` items must lie between `heap_lo` and `heap_hi`, at offsets 136 and 140.

`$place` gives one of 4 values by its last argument: where the items are, the count, the room, or the size of an item.
`$item_at` traps for an index of the room or more, and gives where the item is.

- `acc_list_count` and `acc_list_room` give the count and the room.
- `acc_list_get` and `acc_list_set` copy 1 item out or in. A store resolves the head with the flag of a store, so a read-only type traps.
- `acc_list_copy` copies the count of items out, for a string.

A module never writes `at` or `room`, so a head that it writes in its row reaches no block but its own.

## The cuts

A block from a line `;; cut <names>` to the line `;; cut end` holds 1 check, 1 result of an accessor, or 1 step of a copy. A line `;;=<name> ` in the block holds the check of the cut `<name>` that changes the check and does not remove it.
For each name, `tests/rules/grants.c` loads this file with the block cut out and the lines of the name kept. Then its rule must fail.
`tests/rules/storage_acc.c` cuts the names of this table in the same way, and its rule must fail for each one:

| Cut | Where | What the cut takes out |
| --- | --- | --- |
| `sparse` | `$resolve` | The branch of a sparse set, so a call by id to one traps. |
| `direct` | `$resolve` | The branch of a direct-indexed type, so a call by id to one traps. |
| `entity` | `acc_get_entity` | The row in the address: each row gives the id of row 0. |
| `bit` | `acc_is_on` | The shift by the row: each row gives the first bit of its word. |
| `same` | `acc_set_toggle` | The return when the bit is already the one asked for, so such a set turns it. |
| `flip` | `acc_set_toggle` | The store of the turned bit: the count moves, and the bit does not. |

Thus the false of each cut runs the checks of this file.
A line that starts with `;;` is a comment of the text format, so the blocks change nothing in the build.

The block `t-order` in `acc_set_toggle` holds no check, only lines of its name. Its cut puts back the old write check before the slot check, and then the order rule of `tests/twin/order/twin_order.h` must fail.
That rule draws each kind of storage, and calls `acc_has` too. The cut `store` stops a call to a message type with the unknown check, and the cut `has-store` gives 1 for one.

The same rule also calls `acc_get_location`, `acc_get_rows` and `acc_copy_to_private`, after the calls of `resolve` and `column` of each seed. These cuts reach them, and the cells of `resolve`:

| Cut | Function | What the cut does |
| --- | --- | --- |
| `need` | `resolve` | A call needs 1 grant level more, so a grant equal to the need traps. |
| `kind-table` | `resolve` | Only a toggle takes the branch of a table, so a table type traps. |
| `cell-load` | `resolve` | A load of a table or a toggle drops the row, and reads the cell of row 0. |
| `cell-store` | `resolve` | A store of a table or a toggle drops the row, and writes the cell of row 0. |
| `rows-table` | `acc_get_rows` | No trap for a table past the tables. |
| `rows-count` | `acc_get_rows` | Each table gives 0 rows. |
| `loc-index` | `acc_get_location` | An index past the entity records is read as a record. |
| `loc-generation` | `acc_get_location` | No test of the generation, so a stale id gives a location. |
| `loc-found` | `acc_get_location` | A live id gives all ones. |
| `copy-scratch` | `acc_copy_to_private` | No trap below the scratch arena. |
| `copy-table` | `acc_copy_to_private` | No trap past the start of the published table. |
| `copy-bytes` | `acc_copy_to_private` | The checks pass, and no byte is copied. |

These cuts remove a step of a column copy or of `$check_access`, and not a check of a range:

| Cut | What it removes |
| --- | --- |
| `idle` | The pass of `$check_access` while no system runs, as in a shutdown. |
| `c-first-row` | The first row of a span: the copy starts at row 0. |
| `g-one`, `s-one` | Each cell after the first of a copy of whole cells. |
| `g-wide`, `s-wide` | The loop over the rows: a field narrower than the stride is copied as 1 block. |
| `g-stride`, `s-stride` | The stride between rows: the loop steps by the width of the field. |
| `g-tail`, `s-tail` | The bytes of a field past its last whole word of 4 bytes. |

The `g-` cuts are of `acc_column_get`, the `s-` cuts of `acc_column_set`.

These cuts put a sum of 32 bits back. An end past 32 bits then wraps, so the check lets it pass. The access itself traps, but with no code of a check, and the rule compares the code:

| Cut | Function |
| --- | --- |
| `o-wrap` | `acc_set_own_32` |
| `copy-wrap` | `acc_copy_to_private` |
| `p-wrap` | `acc_copy_from_private` |
| `s-to-wrap` | `acc_copy_to_shared` |
| `s-from-wrap` | `acc_copy_from_shared` |

## The build

The module build optimizes the compiled module, then merges this file into it as `acc`, and strips the exports.
After the merge, `wasm-opt` runs only `--remove-exports=acc_*`, `--duplicate-import-elimination` and `--remove-unused-module-elements`: `.toolchain/config/wasm_kinds.toml`.
The module and `acc` both import `bridge.fail`, and the merge keeps the 2 imports. `--duplicate-import-elimination` keeps 1, so each call of an accessor names the import that the scan knows: `docs/intern/wasm_scan_imports.c.md`.
The first and the last pass remove the exports of the accessors and the elements that nothing uses, and change no body. So each accessor that the module uses stays a function, with the body that this file gives it.

The check at load needs that body: `docs/intern/wasm_scan_check.c.md`.
Before the merge, `.toolchain/tools/wasm_guard.py` checks the imports of the compiled module: `.toolchain/docs/wasm_guard.py.md`.
The steps are the kind `wasm_module` of the preset `wasm_module` of mc23t, in `.toolchain/config/wasm_kinds.toml`: `.toolchain/docs/presets.md`, *wasm_module*.
The link exports `__stack_pointer`, so the backend puts it back after a trap: `docs/intern/wasm_call.c.md`.
The kind `wasm_module_open` makes the same module with no such export. Only a test of the refusal after a trap uses it.

The compile takes the variable `wasm_simd`, which is `-msimd128`, and then the `flags` of the module.
So `-mno-simd128` in the `flags` of one module turns SIMD off.
The merge and the optimizer take `--enable-simd` in `wasm_features`, so binaryen keeps the SIMD instructions that the compile made.

# include/bridge_wasm.h

A wasm module compiles this header, with `bridge_abi.h`, to reach Bridge and read its own data.
It pulls in the accessors, the scratch arena, and the readers for spans, entities, kept storage, toggles, observers and the log.
It pulls in the copy of the description of a type: `docs/extern/bridge_wasm_describe.h.md`.
It pulls in the holders, the clone and the list of a query: `docs/extern/bridge_wasm_refs.h.md`.

It pulls in the items of an attach and the resize: `docs/extern/bridge_wasm_items.h.md`.
It pulls in the readers of the items of a list: `docs/extern/bridge_wasm_list.h.md`.
It pulls in the send and the messages of an observer: `docs/extern/bridge_wasm_message.h.md`.
It pulls in the removed values of a trigger: `docs/extern/bridge_wasm_removed.h.md`.
It pulls in the copy of the settings of the module: `docs/extern/bridge_wasm_given.h.md`.
It adds the macros a module registers with, and reads and writes its cells through.

## The link of a module

Link each module with an export of its stack pointer:

- clang and `zig cc`: `-Wl,--export=__stack_pointer`. The kind `wasm_module` of this build adds it.
- Rust: `-C link-arg=--export=__stack_pointer`, for example in `RUSTFLAGS`.

After a trap, the backend then puts the stack pointer back, and the module runs on.
Without the export, a module with a mutable global keeps a lower stack after a trap.
Then the backend refuses each later call of that instance, until a reload makes a new one.

## The macros

`BRIDGE_COMPONENT` and `BRIDGE_DECLARE` register a component by its type and descriptor; `BRIDGE_DECLARE_TAG` registers a tag that carries no bytes.

| Macro | Parameters |
| --- | --- |
| `BRIDGE_DECLARE` | `kind`, `name`, `T`, `on_unload`, `storage`, `on_destroy` |
| `BRIDGE_COMPONENT` | `name`, `T`, `on_unload`, `storage`, `on_destroy`. The kind is `BRIDGE_STRUCT`. |
| `BRIDGE_DECLARE_TAG` | `name`, `on_unload`, `storage`, `on_destroy`. The kind is `BRIDGE_TAG`. |
| `BRIDGE_DECLARE_AS`, `BRIDGE_DECLARE_TAG_AS` | The parameters of `BRIDGE_DECLARE` or `BRIDGE_DECLARE_TAG`, then `on_clone`. |

`name` is a string literal or an array of `char`, and `T` is a type with the descriptor `T##_desc`.
`BRIDGE_TEXT_BYTES` of `docs/extern/bridge_wasm_scratch.h.md` gives the bytes of each text, and stops the build for a pointer.
The parameters `on_unload`, `storage`, `on_destroy` and `on_clone` fill the fields of `bridge_declaration_t` with the same names.

`on_clone` tells whether `clone` copies the component to each copy.
The three macros with no `on_clone` state `BRIDGE_ON_CLONE_COPY`.
`BRIDGE_DECLARE_NO_COPY`, `BRIDGE_COMPONENT_NO_COPY` and `BRIDGE_DECLARE_TAG_NO_COPY` take the same parameters, and state `BRIDGE_ON_CLONE_SKIP`.
A copy does not get such a component, and the source keeps it. A prefab is such a tag.

`BRIDGE_ADD_SYSTEM` and `BRIDGE_OBSERVER` register a system and an observer, each with its terms, its changed slots and its `before`.
`before` holds the systems or the observers that run before it.
Each macro of a statement writes its size in `struct_size`, so Bridge reads the layout that the module was built with.

`BRIDGE_ADD_SYSTEM` states `BRIDGE_IDLE_RUN` and `BRIDGE_RUN_SHARED`. `BRIDGE_ADD_SYSTEM_AS` takes the same parameters, then `idle` and `run`: an item of `enum bridge_idle` and one of `enum bridge_run`.

`BRIDGE_ATTACH` lends a value, then attaches it to a slot, through `bridge_attach_sized`. A value whose size is not the size of the type traps.
`BRIDGE_AT` packs a table and a row into one location.
`BRIDGE_GET` and `BRIDGE_SET` read and write a field of a cell of a table or a toggle, and pick the width from its type.

`BRIDGE_GET_ID` and `BRIDGE_SET_ID` read and write a field of the cell of an id, in a sparse set, a direct-indexed type or a singleton.
They pass the whole id as the location, so a stale id traps: `docs/intern/bridge_wasm.wat.md`, *resolve*. A singleton takes any id.

While a system or an observer runs, its terms bound what these four macros and the toggle macros reach.
A read traps where the terms do not name the type, and a write traps where they do not state `BRIDGE_WRITE`.
`docs/intern/bridge_wasm.wat.md`, *resolve*, gives the check. BB-Native fails a check at the same place.

`BRIDGE_PUT_SLOTS` stages a list of slots in the arena; `BRIDGE_GET_` and `BRIDGE_SET_` begin the get and set accessors those two pick from.
`docs/extern/bridge_wasm_acc.h.md` describes the accessors these macros build on.

## A copy of a column

A column span is the rows from `first` to `first + count` of one table, in the column of one slot.
`BRIDGE_COLUMN_GET` copies a field of each cell of a span into the own memory of the module, and `BRIDGE_COLUMN_SET` copies it back.
`BRIDGE_CELLS_GET` and `BRIDGE_CELLS_SET` do the same for each whole cell.

| Macro | Parameters |
| --- | --- |
| `BRIDGE_COLUMN` | `T`, `field`, `slot`, `table`, `first`, `count`. It gives the address of a `bridge_wasm_column_t` of the span. |
| `BRIDGE_COLUMN_GET` | `T`, `field`, `slot`, `table`, `first`, `count`, `to` |
| `BRIDGE_COLUMN_SET` | `T`, `field`, `slot`, `table`, `first`, `count`, `from` |
| `BRIDGE_CELLS_GET` | `T`, `slot`, `table`, `first`, `count`, `to` |
| `BRIDGE_CELLS_SET` | `T`, `slot`, `table`, `first`, `count`, `from` |

`to` and `from` point to `count` packed values of the type of the field, or of `T`.
The accessors `acc_column_get` and `acc_column_set` check the span once, before they copy a byte.
A check that fails traps, and the copy writes nothing. The copy traps in these conditions:

- The slot is not below the count of the declared types.
- The type is not a table or a toggle, or the table has no column of it, or the table is past the last table.
- The terms of the system that runs do not grant the read of a copy out, or the write of a copy in.
- A copy in names a type outside the write grant of the module.
- `field + width` is more than the stride of the type.
- `first + count` is more than the row count. A count of 0 copies nothing.
- The packed values do not fit in the own memory of the module.

A span is valid only in the call that copies it.
A copy in writes each cell of its span, so copy in only the rows that the module writes.
A `BRIDGE_SET` of a cell between the copy out and the copy in of its span is lost.
A split system copies in only the rows of its slice.

BB-Native gives the same 5 macros in its `include/bridge_module.h`, with the same checks: a module that uses them builds for both backends.
There a check that fails stops the module at the same place, and the copy is a `memcpy` or a strided loop in the module.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| Accessors inlined into a module | The check at load cannot tell them from code that reaches a memory of Bridge. | A check at load that proves the bounds of inlined code. |
| A span handle with a call for each cell | A walk of a span pays a call for each cell. | A module reads few cells of a large span, where the copy costs more than the calls. |

## The size of the header

Bridge writes `size` of the header before the backend makes an instance.
The backend knows 2 sizes: 148 bytes, the size of `bridge_header_t`, and 152 bytes, `BRIDGE_HEADER_SPLIT` of a split system.
It refuses a header of another size with one line:

- `the header has <size> bytes, and this backend knows only a header of 148 or 152`

So a backend built for another Bridge fails the load, and never reads a field that it does not know: `docs/intern/wasm_header.c.md`.
Each accessor of a cell reads the header in the private memory, so a module that reaches a cell imports that memory.
The backend refuses an instance of such a module that gets no private memory:

- `the instance has no private memory, so it has no header`

A module that imports no private memory has no accessor of a cell, and reaches no cell.
Bridge publishes the types of a module after its `init`, so the header of the first `init` holds no type.
A read or a write of a cell in that `init` traps, and fails the load. A module gives first values through `BRIDGE_ATTACH`.
Each release of BB-Wasm names the version of Bridge and the size of the header that it needs.

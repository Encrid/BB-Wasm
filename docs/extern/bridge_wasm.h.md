# include/bridge_wasm.h

A wasm module compiles this header, with `bridge_abi.h`, to reach Bridge and read its own data.
It pulls in the accessors, the scratch arena, and the readers for spans, entities, kept storage, toggles, observers and the log.
It pulls in the copy of the description of a type: `docs/extern/bridge_wasm_describe.h.md`.
It pulls in the copy of the settings of the module: `docs/extern/bridge_wasm_given.h.md`.
It adds the macros a module registers with, and reads and writes its cells through.

## The macros

`BRIDGE_COMPONENT` and `BRIDGE_DECLARE` register a component by its type and descriptor; `BRIDGE_DECLARE_TAG` registers a tag that carries no bytes.

| Macro | Parameters |
| --- | --- |
| `BRIDGE_DECLARE` | `kind`, `name`, `T`, `on_unload`, `storage`, `on_destroy` |
| `BRIDGE_COMPONENT` | `name`, `T`, `on_unload`, `storage`, `on_destroy`. The kind is `BRIDGE_STRUCT`. |
| `BRIDGE_DECLARE_TAG` | `name`, `on_unload`, `storage`, `on_destroy`. The kind is `BRIDGE_TAG`. |

`name` is a string literal or an array of `char`, and `T` is a type with the descriptor `T##_desc`.
`BRIDGE_TEXT_BYTES` of `docs/extern/bridge_wasm_scratch.h.md` gives the bytes of each text, and stops the build for a pointer.
The last three parameters fill the fields of `bridge_declaration_t` with the same names.

`BRIDGE_ADD_SYSTEM` and `BRIDGE_OBSERVER` register a system and an observer, each with its terms, its changed slots and its `before`.
`before` holds the systems or the observers that run before it.

`BRIDGE_ATTACH` lends a value, then attaches it to a slot, through `bridge_attach_sized`. A value whose size is not the size of the type traps.
`BRIDGE_AT` packs a table and a row into one location.
`BRIDGE_GET` and `BRIDGE_SET` read and write a field of a cell of a table or a toggle, and pick the width from its type.

`BRIDGE_GET_ID` and `BRIDGE_SET_ID` read and write a field of the cell of an id, in a sparse set, a direct-indexed type or a singleton.
They pass the whole id as the location, so a stale id traps: `docs/intern/bridge_wasm.wat.md`, *resolve*. A singleton takes any id.

`BRIDGE_PUT_SLOTS` stages a list of slots in the arena; `BRIDGE_GET_` and `BRIDGE_SET_` begin the get and set accessors those two pick from.
`docs/extern/bridge_wasm_acc.h.md` describes the accessors these macros build on.

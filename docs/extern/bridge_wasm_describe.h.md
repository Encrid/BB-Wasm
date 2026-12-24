# include/bridge_wasm_describe.h

This header copies the description of a type of the world into the module's own memory, through the entry `describe`.
It finds the slot of a type through the entry `find`, and copies the queue of the module through the entry `queued`.
`include/bridge_wasm.h` includes it.
The entry and the layout of a description are in the header `bridge_abi.h` of Bridge: https://github.com/Encrid/Bridge/blob/v0.18.1/docs/extern/bridge_abi.h.md#describe.

## A copy

Bridge writes a description into the scratch arena of the private memory. A wasm module cannot point into that memory, so it reads a copy in its own memory.

`bridge_copy_description(a)` asks for the description of 1 type, and gives the size that `describe` gave.
With a `name_len` of 0, it finds the type by `index`, and reads no name. Else it finds the type by `name`.

It takes `room` bytes of the scratch arena for the description. When the size is not 0 and fits in `room`, it copies the description to `to`.
Else it copies nothing: a size of 0 tells that no type has the name or the index. A size above `room` tells the room to ask for.

It puts `scratch_used` back as it found it, so a walk of each type does not fill the arena.
With no room in the arena for the name or for `room`, it fails the check `BRIDGE_CHECK_SCRATCH`. With no room for the lookup, it fails the check of `bridge_put`: `docs/extern/bridge_wasm_scratch.h.md`. The lookup states its size in `struct_size`.

It writes into `out` the offset in the private memory where Bridge wrote the description.
Each offset of a description is an offset into the private memory. So are the offsets of the rows of the fields and of the constants, and of each text.
`bridge_get_described(a, at)` gives the address of such an offset in the copy at `to`.

To walk each type, call it with the index 0, 1 and on, until it gives 0.

## The cuts

Each define below has the guard that `docs/extern/bridge_wasm_given.h.md`, *The cuts*, describes.
In a build of `wsdk-cut-<cut>`, the define is set, and the room rule of `tests/rules/sdk_rule.c` loads that build for the false of a row:

| Define | Constant | Module | Cut |
| --- | --- | --- | --- |
| `BRIDGE_DESCRIBE_CUT_ROOM` | `BRIDGE_DESCRIBE_NO_ROOM` | `wsdk-cut-room` | A size above `room` is copied all the same. |
| `BRIDGE_DESCRIBE_CUT_EDGE` | `BRIDGE_DESCRIBE_NO_EDGE` | `wsdk-cut-room-edge` | A room of the exact size gets no copy. |

## A slot by its name

`bridge_find_type(name, name_len, index)` asks the entry `find` for the slot of a type, by its name, or by its index when `name_len` is 0.
It gives the slot, or `UINT32_MAX` (`BRIDGE_NO_SLOT` of Bridge) when the module holds no such type yet.
`BRIDGE_FIND(name)` takes the name as `BRIDGE_COMPONENT` does, and `BRIDGE_FIND_INDEX(index)` takes the index of the order of the names.
A module that calls it imports `find`, and a Bridge without that entry fails its load. BB-Native fails the call with a check instead, since 0 is a slot.

It puts the name and the lookup in the scratch arena, then puts `scratch_used` back. It traps when the arena has no room for the name or the lookup. The lookup states its size in `struct_size`.

## The queue of the module

`bridge_copy_queued(to, room)` copies the changes that the module queued since the last barrier into `to`, through the entry `queued`.
It takes `room` bytes of the scratch arena for the copy, then puts `scratch_used` back. It traps when the arena has no such room.

It gives how many bytes the changes take, and copies them only when they fit in `room`. Each change begins with a `bridge_change_t` of Bridge.
`BRIDGE_QUEUED(to, room)` calls it. A `room` of 0 asks only for the size.
A module that calls it imports `queued`, and a Bridge without that entry fails its load, as for `find`.

## Types

| Type | Fields |
| --- | --- |
| `bridge_ask_t` | `name`, `name_len`, `index`, `to`, `room`, `out` |

## Functions

| Function | Result |
| --- | --- |
| `bridge_copy_description` | Copies the description of a type into the module's own memory, and gives its size, or 0. |
| `bridge_get_described` | Gives the address in the copy of an offset of the description. |
| `bridge_find_type` | Asks `find` for a slot, and gives it. |
| `bridge_copy_queued` | Copies the queue of the module into its own memory, and gives its size. |

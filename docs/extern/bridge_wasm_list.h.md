# include/bridge_wasm_list.h

This header reads and writes the items of a list field, and copies a string, through the list accessors: `docs/intern/bridge_wasm.wat.md`, *The cells of a list*.
BB-Native gives the same macros, so the code that reads a list is the same for both.

## The items

A `bridge_wasm_item_t` names a list field: `slot`, `field`, the offset of its head, and `i`, the index of an item.
`bridge_list_take(to, at, ab)` copies item `i` into `to`, in the memory of the module, and gives `to`.
`bridge_list_give(from, at, ab)` copies `from` into item `i`. It needs the write grant of the type, as each store does.

Each packs `to` or `from` with `i` into one 64-bit argument, as `BRIDGE_AT` packs a table and a row.
The accessor traps for an `i` of the room or more. It copies the size of an item that Bridge keeps, so a `T` of another size is a fault of the module.

## A string

`bridge_text_copy(at, ab, to, room)` gives the length of a string. It copies the bytes into `to` only when they fit in `room`.
So a `room` of 0 gives the length alone.

## Types

| Type | Fields |
| --- | --- |
| `bridge_wasm_item_t` | `slot`, `field`, `i` |

## Functions

| Function | Result |
| --- | --- |
| `bridge_list_take` | Copies an item of a list into the memory of the module. |
| `bridge_list_give` | Copies a value into an item of a list. |
| `bridge_text_copy` | Copies a string when it fits, and gives its length. |

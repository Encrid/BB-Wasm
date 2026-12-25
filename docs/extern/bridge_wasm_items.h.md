# include/bridge_wasm_items.h

This header hands the items of a list to an attach, and asks Bridge for another room: https://github.com/Encrid/Bridge/blob/v0.19.0/docs/extern/bridge_abi.h.md#lists.
BB-Native gives the same macros. Thus a module writes a list with the same code on each backend.

## The items of an attach

`bridge_put_items(items, count, size)` puts `count` items of `size` bytes in the scratch arena, and gives the head that hands them over.
The head has `at` at their offset and `count` at the count. An attach copies them into its change, so the scratch arena serves them only until the attach.
With no room for them in the scratch arena, it fails the check `BRIDGE_CHECK_SCRATCH_LIST`.
`bridge_put_text(bytes, len)` does the same for the bytes of a `bridge_text_t`.

## Another room

`bridge_ask_resize(r)` puts the `bridge_resize_t` of `r` in the scratch arena and calls the import `resize`, then puts `scratch_used` back.
The barrier after the call moves the items. A module that calls it imports `resize`, so its load needs a Bridge with that entry.

## Functions

| Function | Result |
| --- | --- |
| `bridge_put_items` | Puts the items of a list in the scratch arena, and gives its head. |
| `bridge_put_text` | Puts the bytes of a string in the scratch arena, and gives its `bridge_text_t`. |
| `bridge_ask_resize` | Asks `resize` for another room of a list. |

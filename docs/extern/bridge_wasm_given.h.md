# include/bridge_wasm_given.h

This header copies the settings that Bridge gives a module before `init` and before `reload` into the module's own memory.
`include/bridge_wasm.h` includes it.
The list and its layout are in the header `bridge_abi.h` of Bridge: https://github.com/Encrid/Bridge/blob/v0.12.0/docs/extern/bridge_abi.h.md#the-settings.

## A copy

The list is in the scratch arena, which a wasm module reaches only through the accessors. So the module works on a copy.
The list lives until the first barrier. Thus a module copies it in `init` or in `reload`.

`bridge_copy_given(c)` copies the list, its items and its texts to `to`, and gives their size in bytes.
When the size is 0, or above `room`, it copies nothing. Then a size above `room` is the room that the copy needs.
It writes into `at` where the list is in the private memory. It writes into `count` how many settings it copied: 0 when it copied nothing.

The size comes from the order that Bridge states: the entries, then the items, then the texts in the order of the settings.
Thus the list ends with the last text of the last setting: its key, its text, or the text of its last item.
`bridge_end_given(last)` reads that end through `acc_get_own_32`, with no copy.

Each offset of the list counts from the start of the private memory. `bridge_get_given_at(c, at)` turns it into an address in the copy.
`bridge_find_given(c, key, key_len)` gives the setting of a key in the copy, or `nullptr`.
`bridge_is_given_key(c, g, key, key_len)` gives whether the setting `g` has that key. A key and a text end with no zero byte.

## The cuts

Each define of the table is a cut of a test build: with no `BB_WASM_TEST_BUILD`, the header stops the build. The name of the project keeps the guard apart from the defines of a module.
The module `wgiven-sum-cut-<cut>` sets the define and `BB_WASM_TEST_BUILD`, and a rule case of `tests/rules/given_rule.c` loads it as its false:

| Define | Constant | Cut |
| --- | --- | --- |
| `BRIDGE_GIVEN_CUT_NONE` | `BRIDGE_GIVEN_NO_NONE` | A list of 0 settings reads a last setting. |
| `BRIDGE_GIVEN_CUT_TEXT` | `BRIDGE_GIVEN_NO_TEXT` | A text that is last ends with its key. |
| `BRIDGE_GIVEN_CUT_LIST` | `BRIDGE_GIVEN_NO_LIST` | A list of texts that is last ends with its key. |
| `BRIDGE_GIVEN_CUT_EMPTY` | `BRIDGE_GIVEN_NO_EMPTY` | An empty list of texts that is last reads an item. |
| `BRIDGE_GIVEN_CUT_ITEM` | `BRIDGE_GIVEN_NO_ITEM` | A list of integers that is last reads its last item as a text. |
| `BRIDGE_GIVEN_CUT_VALUE` | `BRIDGE_GIVEN_NO_VALUE` | A bool, an integer or a float that is last reads its value as a text. |
| `BRIDGE_GIVEN_CUT_ROOM` | `BRIDGE_GIVEN_NO_ROOM` | A copy fills the room even when the settings do not fit in it. |
| `BRIDGE_GIVEN_CUT_ROOM_EDGE` | `BRIDGE_GIVEN_NO_ROOM_EDGE` | A room of exactly the size copies nothing. |
| `BRIDGE_GIVEN_CUT_KEY` | `BRIDGE_GIVEN_NO_KEY` | `bridge_find_given` matches a key by its length only. |

## Types

| Type | Fields |
| --- | --- |
| `bridge_given_copy_t` | `to`, `room`, `at`, `count` |

## Functions

| Function | Result |
| --- | --- |
| `bridge_end_given` | Gives where the bytes of the list end, in the private memory, from its last setting. |
| `bridge_copy_given` | Copies the settings to `to`, and gives the bytes that they take, or 0. |
| `bridge_get_given_at` | Turns an offset of the list into an address in the copy. |
| `bridge_is_given_key` | Gives whether a setting of the copy has a key. |
| `bridge_find_given` | Gives the setting of a key in the copy, or `nullptr`. |

# include/bridge_wasm_scratch.h

This header gives the scratch arena a module stages a statement or a value in before an entry reads it.
The arena is a region of the private memory, and a module copies a value into it from its own memory.

## The arena

`BRIDGE_STATE` places a struct of a given type in the arena.

`BRIDGE_TEXT_BYTES(text)` gives the bytes of a text with no final zero, from `sizeof`.
A pointer has the size of a pointer, and not of its text. So a pointer stops the build, with the error of an array of a negative size.
The check is a `_Generic` on `&(text)`. Only an array of `char` gives a pointer to an array of the size of the text. BB-Native does the same.

`bridge_put` stages bytes in the arena, counts them, and gives the offset; it traps when they do not fit.
`bridge_lend` writes bytes past the used arena but leaves the used length as it was, for a value an entry reads during the call.
`bridge_take_scratch` rounds the used length up to eight and reserves a run of bytes.

A take or a put past the room fails the check `BRIDGE_CHECK_SCRATCH_ROOM`, so the module stops there. BB-Native gives 0 in its place.
The raw layer of the arena is of each backend. A call of the API names its own check: `docs/extern/bridge_wasm_room.h.md`.

## A value attached

`bridge_attach_sized(id, slot, bytes, len)` reads the stride of the slot from the header, and traps when `len` is not that stride.
Then it lends the bytes and calls `attach`. A slot past the last type reaches `attach`, and Bridge refuses it.

## The cuts

A define of the table takes 1 step out of `bridge_lend`.
Only a module built with `BB_WASM_TEST_BUILD` may set it.
The module `wscratch-cut-<cut>` sets both, and a rule case of `tests/rules/scratch_rule.c` loads it as its false:

| Define | Constant | Cut |
| --- | --- | --- |
| `BRIDGE_SCRATCH_CUT_LEND` | `BRIDGE_SCRATCH_NO_LEND` | A lend moves the used length past its bytes. |

The cuts of a take are in `docs/extern/bridge_wasm_room.h.md`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_put` | Stages bytes in the arena and returns the offset, or traps when they do not fit. |
| `bridge_set_own_64` | Writes 8 bytes of the private memory as two words, through `acc_set_own_32`. |
| `bridge_lend` | Writes bytes past the used arena, for a value read during the call. |
| `bridge_take_scratch` | Reserves a run of bytes in the arena and gives its offset. |
| `bridge_attach_sized` | Attaches a value whose size is the size of the type, or traps. |

# include/bridge_wasm_room.h

This header takes the room of a call of the API in the scratch arena.
`include/bridge_wasm_scratch.h` includes it.

## The check of a call

A call of the API stages its statement and takes its output room in the scratch arena.
When the arena has no room, the call fails its own check, and not the check of the raw take.
For example, a find fails `BRIDGE_CHECK_SCRATCH_FIND`, and a sort fails `BRIDGE_CHECK_SORT`.
BB-Native makes the same checks after its put or its take gives 0. Thus a call of the API that finds no room gives the same reason on each backend, and the twin suite claims one text.

The raw take and put of `include/bridge_wasm_scratch.h` fail `BRIDGE_CHECK_SCRATCH_ROOM`: the raw layer is of each backend.
The case `bridge_take_scratch-more-than-given-stops-the-module` claims the reason of that check.
The scratch rule of `tests/rules/scratch_rule.c` compares each take to a model. Its falses load a build of the module `wscratch` with 1 cut of this header or of `bridge_wasm_scratch.h`.

## The cuts

A define of the table takes 1 check or 1 step out of `bridge_take_for`. It works as a cut of `docs/extern/bridge_wasm_scratch.h.md`, *The cuts*, does:

| Define | Constant | Cut |
| --- | --- | --- |
| `BRIDGE_SCRATCH_CUT_ROOM` | `BRIDGE_SCRATCH_NO_ROOM` | A take past the room does not trap. |
| `BRIDGE_SCRATCH_CUT_EDGE` | `BRIDGE_SCRATCH_NO_EDGE` | A take of exactly what is left traps. |
| `BRIDGE_SCRATCH_CUT_ALIGN` | `BRIDGE_SCRATCH_NO_ALIGN` | A take starts at the used length, not rounded up to eight. |
| `BRIDGE_SCRATCH_CUT_BASE` | `BRIDGE_SCRATCH_NO_BASE` | A take gives the offset from the start of the arena, not from the start of the private memory. |

## Functions

| Function | Result |
| --- | --- |
| `bridge_take_for` | Rounds the used length up to eight, reserves `len` bytes and gives their offset. Fails the check it gets when they do not fit. |
| `bridge_put_for` | Takes the room with `bridge_take_for`, copies the bytes into it, and gives the offset. |

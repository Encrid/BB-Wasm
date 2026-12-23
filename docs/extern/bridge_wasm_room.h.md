# include/bridge_wasm_room.h

This header takes the room of a call of the API in the scratch arena.
`include/bridge_wasm_scratch.h` includes it.

## The check of a call

A call of the API stages its statement and takes its output room in the scratch arena.
When the arena has no room, the call fails its own check, and not the check of the raw take.
For example, a find fails `BRIDGE_CHECK_SCRATCH_FIND`, and a sort fails `BRIDGE_CHECK_SORT`.
BB-Native makes the same checks after its put or its take gives 0. Thus a call of the API that finds no room gives the same reason on each backend, and the twin suite claims one text.

The raw take and put of `include/bridge_wasm_scratch.h` fail `BRIDGE_CHECK_SCRATCH_ROOM`: the raw layer is of each backend.
The case `bridge_take_scratch-more-than-given-stops-the-module` claims that check. Its false loads the module `mover-roomcut`, whose build cuts the check of `bridge_take_for` with `cut_scratch_room`.

## Functions

| Function | Result |
| --- | --- |
| `bridge_take_for` | Rounds the used length up to eight, reserves `len` bytes and gives their offset. Fails the check it gets when they do not fit. |
| `bridge_put_for` | Takes the room with `bridge_take_for`, copies the bytes into it, and gives the offset. |

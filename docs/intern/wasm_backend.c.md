# src/wasm_backend.c

This file opens and closes the backend, states its guarantees, and reports the memory shape.

## What the backend guarantees

`backend_get_capabilities` answers a sandbox with a work limit, a timeout, a memory limit, an element limit, reload, side-by-side loading, and the copy of an instance.
The copy is `instance_copy`, for the workers of a split system: `docs/intern/wasm_copy.c.md`.
It runs a module as wasm in wasmtime, so it can bound work, time, memories and tables, and hold two libraries at once.
The header `bridge_backend.h` of Bridge lists what Bridge asks each backend for.

## What the library exports

The library compiles its sources with `-fvisibility=hidden`, and links `os.a` of mosl v0.9.1, which hides each function of the layer.
So the library exports only the 20 functions that `BACKEND_EXPORT` marks. `tests/exports/exports.toml` lists them.
The cases of `tests/cases/exports.toml` read the exports of the built library on each target, and claim that they equal the list.
No other binary can bind to a function inside the library.

## Starting and stopping

`backend_create` allocates the backend, reads its settings with `wasm_read_settings`, and starts the watchdog with `wasm_start_watch`.
If a step fails, it frees the backend and gives null, with the reason in `err`. A failed allocation gives `out of memory`.
It builds no engine here; `docs/intern/wasm_adopted.c.md` makes each engine on first need.
`backend_destroy` sets the quit flag, wakes the watchdog, joins it, and deletes every engine.

## The cuts

Each cut of the table follows `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_SAY_CREATE` | `WASM_SILENT_CREATE` | refuse | A refused calloc of `backend_create` gives no text. |
| `WASM_CUT_SHAPE_GUARD` | `WASM_NO_SHAPE_GUARD` | effect | `memory_get_shape` gives a guard of 0. |

## Functions

| Function | Result |
| --- | --- |
| `backend_create` | Gives a new backend, or null with the reason in `err`. |
| `backend_destroy` | Stops the watchdog, deletes every engine, and frees the backend. |
| `backend_get_capabilities` | Gives the flags the backend keeps: work limit, timeout, memory limit, element limit, reload, side by side, copy. |
| `backend_get_abi` | Gives `BACKEND_ABI`. Bridge reads it before all else and rejects a mismatch. |
| `memory_get_shape` | Gives the reservation and the guard of the settings, and a 64 KiB granule. |

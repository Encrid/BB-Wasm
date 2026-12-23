# src/wasm_adopted.c

This file builds the wasmtime engines and routes every linear memory wasmtime asks for.
An engine either wraps a block Bridge adopted or hands the module a fresh own memory.

## Making an engine

`make_engine` configures one engine for a kind: fuel on when metered, epoch interruption on when timed.
It takes the reservation, the guard, `max_wasm_stack`, `opt_level` and `parallel_compilation` of the settings.
It sets the async stack of wasmtime to `max_wasm_stack` too: `validate` of wasmtime 48.0.5 refuses a `max_wasm_stack` above it.
The default of the async stack is 2 MiB: `wasmtime/async.h` of wasmtime 48.0.5, line 63, "By default this option is 2 MiB.".
The backend runs no async call, so the async stack has no other use.

It turns on multiple memories, since a module imports the two memories of Bridge beside its own one.
It forbids a memory to move, since an adopted block stays where Bridge put it, and an own memory grows only inside its reservation.
It turns off the copy on write of a memory image, since each memory comes from the memory creator and not from wasmtime.
Then it sets the memory creator.
`wasm_get_engine` makes the engine for a kind on first need and keeps it.

## The cut

The cut works as `docs/intern/wasm_stack.c.md`, *The cuts*, states, with the define `WASM_CUT_STACK_FIXED` of `src/wasm_inside.h`.
With it, each engine takes `WASM_BASE_STACK` for `max_wasm_stack` and for the async stack, and not the setting.
The case of `tests/rules/stack_rules.c` runs the cut build `wasm-stack-rules-cut` with this cut as its false.
The cut keeps the two values equal, so `validate` of wasmtime accepts them. Thus the rule fails by its claim, and the process does not stop.

## Routing a memory

`make_memory` is the memory creator wasmtime calls.
It refuses a request for more address space than `memory_get_shape` states.
With no block to adopt it calls `wasm_make_own`.
With a block it checks the size matches the import, then wraps the block through `get_adopted`, which never grows.

## The cuts

Each cut of the table follows `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_OWN_BLOCK` | `WASM_OWN_BLOCK` | stores | An adopted block gets an own memory in its place. |

## Functions

| Function | Result |
| --- | --- |
| `wasm_get_engine` | Gives the engine for a kind, and makes it on first need. |

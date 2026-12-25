# src/wasm_instance.c

This file creates and destroys a module instance, and gives it the memory it imports.
An instance carries its own store, context and linker, and a list of the functions found in it.

## Opening a store

`instance_create` allocates the instance, and gives null with `out of memory` when it cannot.
`open_store` makes the store, the context and the linker for the module's engine.
It defines `bridge.fail` on the linker: `docs/intern/wasm_check.c.md`.
A new linker has no other `bridge.fail`, so wasmtime does not refuse it. If it does, `instance_create` gives the fault of a given memory.

It gives the store its first bounds with `wasm_set_limits`: no bound on a memory or a table, and one own memory: `docs/intern/wasm_limits.c.md`.
A metered module starts with the fuel of `WASM_FUEL`; a timed module starts with a deadline that never fires until a call arms it.

A timed module also gets the callback `wasm_on_epoch` for each tick: `docs/intern/wasm_fuel.c.md`.

`give_memory` adopts an imported block into the instance and defines it on the linker by namespace and field.
The linker does not take the extern, so `give_memory` deletes it after the definition.

## The cuts

Each cut of the table follows `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_SAY_INSTANCE` | `WASM_SILENT_INSTANCE` | refuse | A refused calloc of `instance_create` gives no text. |
| `WASM_CUT_GIVE` | `WASM_NO_GIVE` | stores | `instance_create` gives no memory to the linker. |

## Functions

| Function | Result |
| --- | --- |
| `instance_create` | Makes an instance and gives it every imported memory. Gives null with `err` on a failure, and when `wasm_takes_memories` refuses the header or a memory. |
| `instance_destroy` | Frees the found functions, the linker and the store, then the instance. |

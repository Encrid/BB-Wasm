# src/wasm_instance.c

This file creates and destroys a module instance, and gives it the memory it imports.
An instance carries its own store, context and linker, and a list of the functions found in it.

## The size of the header

`knows_header` reads `size` from the imported private memory, and writes the line of `docs/extern/bridge_wasm.h.md`, *The size of the header*, for another size.
An instance with no private memory has no header, and `knows_header` lets it be.

## Opening a store

`instance_create` allocates the instance, and gives null with `out of memory` when it cannot.
`open_store` makes the store, the context and the linker for the module's engine.
It gives the store its first bounds with `wasm_set_limits`: no bound on a memory or a table, and one own memory: `docs/intern/wasm_limits.c.md`.
A metered module starts with the fuel of `WASM_FUEL`; a timed module starts with a deadline that never fires until a call arms it.
`give_memory` adopts an imported block into the instance and defines it on the linker by namespace and field.
The linker does not take the extern, so `give_memory` deletes it after the definition.

## Functions

| Function | Result |
| --- | --- |
| `knows_header` | Gives whether the header has the size that this backend knows, and writes the error if not. |
| `instance_create` | Makes an instance and gives it every imported memory. Gives null with `err` on a failure, and for a header of another size. |
| `instance_destroy` | Frees the found functions, the linker and the store, then the instance. |

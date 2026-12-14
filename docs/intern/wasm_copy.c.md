# src/wasm_copy.c

This file makes the own state of a new instance equal to that of an instance of the same module.
Bridge calls it for each worker of a split system, after `init` and after each `reload`: https://github.com/Encrid/Bridge/blob/v0.17.1/docs/extern/bridge_backend.h.md#instance_copy.

## What it copies

`instance_copy` first links the module into `to` with `wasm_instantiate`, since a worker has had no call yet.
A start function of the module thus runs at the copy, with the fuel of a call and no timeout.
Then it walks the exports of `from`, and copies each one into the export of `to` with the same name:

| Export | Copy |
| --- | --- |
| A memory | The bytes of `from`, after `to` grows to its size when it is smaller. |
| A mutable global | The value of `from`. |
| Each other export | Nothing. |

The memories of Bridge are never exports: `docs/intern/wasm_scan_exports.c.md`. Thus the copy reaches only the own memory of the module.

wasmtime reaches a memory or a global of an instance only through its exports. A memory or a mutable global that the module does not export is not copied.
A module of the SDK exports its memory as `memory`. Its one mutable global is `__stack_pointer`, which it does not export.
Each call returns with `__stack_pointer` at its start value, so after `init` it has the value that a new instance has.
Thus a worker of a module of the SDK starts with the state of the module.

If a copy fails, it gives 1 with its line of `readme.md`, *Messages*, and Bridge fails the load or the reload.

## Functions

| Function | Result |
| --- | --- |
| `copy_memory` | Grows the target memory to the size of the source when it is smaller, then copies the bytes. It gives 1 if the growth fails. |
| `copy_global` | Copies the value of a mutable global, and leaves an immutable one. It gives 1 if the set fails. |
| `copy_kind` | Copies a memory or a global into the export of `to` of the same name. It gives 1 if that export is of another kind. |
| `copy_export` | Takes the export of `from` at an index, finds the export of `to` with its name, and copies a memory or a global. It gives -1 past the last export, and 1 if `to` lacks it. |
| `instance_copy` | Links `to`, then copies each export up to the last. It gives 0, or 1 with `err`. |

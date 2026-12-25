# src/wasm_copy.c

This file makes the own state of a new instance equal to that of an instance of the same module.
Bridge calls it for each worker of a split system, after `init` and after each `reload`: https://github.com/Encrid/Bridge/blob/v0.19.0/docs/extern/bridge_backend.h.md#instance_copy.

## What it copies

`instance_copy` first links the module into `to` with `wasm_instantiate`, since a worker has had no call yet.
A start function of the module thus runs at the copy, with the fuel of a call and no timeout.
Then it walks the exports of `from`, and copies each one into the export of `to` at the same index.
Both instances are of one module, so that export has the same name and the same kind:

| Export | Copy |
| --- | --- |
| A memory | The bytes of `from`, after `to` grows to its size when it is smaller. |
| A mutable global | The value of `from`. |
| Each other export | Nothing. |

The memories of Bridge are never exports: `docs/intern/wasm_scan_exports.c.md`. Thus the copy reaches only the own memory of the module.

wasmtime reaches a memory or a global of an instance only through its exports. A memory or a mutable global that the module does not export is not copied.
A module of the SDK exports its memory as `memory`. Its one mutable global is `__stack_pointer`, which it exports only when it links with `-Wl,--export=__stack_pointer`.
Each call that returns leaves `__stack_pointer` at its start value, so after `init` it has the value that a new instance has.
Thus a worker of a module of the SDK starts with the state of the module.

After a trap, `call` puts an exported `__stack_pointer` back: `docs/intern/wasm_call.c.md`.

The copy does not refuse a module that keeps an unexported mutable global. The backend cannot tell such a global from the stack pointer.

| Not used | The condition that brings it back |
| --- | --- |
| Refuse a module with an unexported mutable global | A toolchain names the globals in each module, so the check can leave out `__stack_pointer`. |
| Change a module so that it exports its state | A supported toolchain keeps the state of a module in a global or a memory that it does not export. |

If the growth of a memory fails, the copy gives 1 with its line of `readme.md`, *Messages*. Bridge then fails the load or the reload.
An instance of `from` that has had no call has no state to copy, and the copy then does nothing.

## The cuts

Each cut of the table follows `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_COPY_GROW` | `WASM_NO_COPY_GROW` | copy | A failed growth of a copy is not checked: the copy takes what fits. |
| `WASM_CUT_COPY_START` | `WASM_NO_COPY_START` | copy | A copy into a worker that cannot start gives 0. |
| `WASM_CUT_COPY_GLOBAL` | `WASM_NO_COPY_GLOBAL` | copy | A copy copies no global. |

## Functions

| Function | Result |
| --- | --- |
| `copy_memory` | Grows the target memory to the size of the source when it is smaller, then copies the bytes. It gives 1 if the growth fails. |
| `copy_global` | Copies the value of a mutable global, and leaves an immutable one. The global of `to` is of the same type, so the set cannot fail. |
| `copy_export` | Takes the exports of `from` and `to` at an index, and copies a memory or a global. It gives -1 past the last export, and 1 if the growth of a memory fails. |
| `instance_copy` | Links `to`, then copies each export up to the last. It gives 0, or 1 with `err`. It does nothing when `from` has had no call. |

# src/wasm_module.c

On this backend a module is compiled wasm, so its image is a wasmtime module.
This file compiles the bytes, lists the imports the module declares, and frees them.

## Compiling

`module_compile` allocates the image, then reads the demands on the source.
A work limit asks for a metered engine, and a timeout asks for an interruptible one.
It compiles the bytes with that engine, and keeps the import list and the export list.
Empty bytes, or bytes wasmtime cannot compile, are refused with a reason in `err`.
An image that it cannot allocate gives `out of memory`.

Before it compiles, it checks the bytes with `scan_refused`, and refuses a module that the check refuses: `docs/intern/wasm_scan_check.c.md`.
The check also gives `mutables`, the count of the mutable globals of the module. `call` reads it after a trap: `docs/intern/wasm_call.c.md`.

`module_list_imports` writes each import's namespace, field and kind, and gives the total count.

## The cuts

The cuts work as `docs/intern/wasm_stack.c.md`, *The cuts*, states, with 8 defines of `src/wasm_inside.h`.
A case of `tests/rules/imports.c` runs an import cut as its false, and for `WASM_CUT_IMPORT_OTHER` the row of `tests/rules/load_rules.c` for the kind of an import. The program lists the imports of seeded modules, and compares each entry with the module it built.
With `WASM_CUT_GIVEN_LEN`, bytes of length 0 go to the check of the module, and the text rule of `tests/rules/limits_rule.c` gets another text.

No define cuts the test of a null pointer.
Without it, the check would read through the pointer: a crash, and not a claim.

| Define | Cut |
| --- | --- |
| `WASM_CUT_IMPORT_MEMORY` | A memory is listed as `BACKEND_IMPORT_OTHER`. |
| `WASM_CUT_IMPORT_FUNC` | A function is listed as `BACKEND_IMPORT_MEMORY`. |
| `WASM_CUT_IMPORT_FIELD` | Each entry gets the namespace as its field. |
| `WASM_CUT_IMPORT_LIST` | No entry is written. |
| `WASM_CUT_IMPORT_MAX` | Each import is written, also past `max`. |
| `WASM_CUT_IMPORT_COUNT` | The count is that of the entries written, not of the imports. |
| `WASM_CUT_IMPORT_OTHER` | Each import that is not a memory is of the kind `BACKEND_IMPORT_FUNC`. |
| `WASM_CUT_GIVEN_LEN` | Bytes of length 0 count as given. |

1 more define is a cut of the rule `refuse`: `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_SAY_MODULE` | `WASM_SILENT_MODULE` | refuse | A refused calloc of `module_compile` gives no text. |

## Functions

| Function | Result |
| --- | --- |
| `module_compile` | Compiles the bytes for the engine the demands pick. Gives the module, or null with `err`. |
| `module_list_imports` | Writes up to `max` imports and gives how many the module declares. |
| `module_destroy` | Deletes the import list, the export list and the module, then frees the image. |

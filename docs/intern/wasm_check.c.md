# src/wasm_check.c

This file gives the reason of a check that a module failed.
A module names the check before its trap, and the backend gives the text of that check, as BB-Native does.

## The import bridge.fail

Each instance defines the import `bridge.fail`, a function of 1 `i32` with no result: `wasm_define_fail`.
The accessors and the headers of a module call it before their trap. The codes are in `docs/extern/bridge_check.h.md`.
`fail_import` keeps the code in `check` of the instance, and returns a trap, so the module stops there.
`fail_import` keeps the unknown check in place of 0, or of a code of `BRIDGE_CHECKS` or more.

## The reason

After a trap, `call` asks `wasm_tell_check`. If the instance holds a code, the reason is `the module failed a check: <text>`.
Else the trap keeps the text of wasmtime, after `trapped`.
The texts are `BRIDGE_CHECK_TEXTS`, one for each code. A `static_assert` refuses a build where the count of the texts is not `BRIDGE_CHECKS`.

## The cut

The test build `bridge_wasm_cut_reason` keeps no code: `docs/intern/wasm_stack.c.md`, *The cuts*.
Then each check gives the text of the trap, and the rows that claim the reason fail.

## Functions

| Function | Result |
| --- | --- |
| `fail_import` | Keeps the code of the failed check in the instance, and gives a trap. |
| `wasm_define_fail` | Defines `bridge.fail` in the linker of the instance. Gives the error of wasmtime if it refuses it. |
| `wasm_tell_check` | Writes the reason of the code that the instance holds into `err`, clears the code, and gives -1. Gives 0 if it holds none. |

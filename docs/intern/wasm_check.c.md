# src/wasm_check.c

This file gives the reason of a check that a module failed.
A module names the check before its trap, and the backend gives the text of that check, as BB-Native does.

## The import bridge.fail

Each instance defines the import `bridge.fail`, a function of 1 `i32` with no result: `wasm_define_fail`.
The accessors and the headers of a module call it before their trap. The codes are in `docs/extern/bridge_check.h.md`.
`fail_import` keeps the code in `check` of the instance, and returns a trap, so the module stops there.
`fail_import` keeps the unknown check in place of 0, or of a code of `BRIDGE_CHECKS` or more.

## The reason

A check that a start function fails gives its text too, and not `made no instance`.
After a trap, `call` asks `wasm_tell_check`. If the instance holds a code, the reason is `the module failed a check: <text>`.
Else the trap keeps the text of wasmtime, after `trapped`.
The texts are `BRIDGE_CHECK_TEXTS`, one for each code. A `static_assert` refuses a build where the count of the texts is not `BRIDGE_CHECKS`.

## The cuts

The cut `WASM_CUT_NO_REASON` keeps no code: `docs/intern/wasm_stack.c.md`, *The cuts*.
Then each reason is `trapped`, and the rows that claim the reason fail.
The load rule of `tests/rules/load_rules.c` calls `bridge.fail` with drawn codes, in `init` or in a start function. It runs `WASM_CUT_NO_REASON` and these cuts as its falses:

| Define | Cut |
| --- | --- |
| `WASM_CUT_CHECK_ZERO` | A code of 0 is kept as 0, so its reason is `trapped`. |
| `WASM_CUT_CHECK_PAST` | A code of `BRIDGE_CHECKS` or more is kept, so it gives the text of another check. |
| `WASM_CUT_CHECK_START` | The code of a start function is dropped, so the reason is `made no instance`. |

## Functions

| Function | Result |
| --- | --- |
| `fail_import` | Keeps the code of the failed check in the instance, and gives a trap. |
| `wasm_define_fail` | Defines `bridge.fail` in the linker of the instance. Gives the error of wasmtime if it refuses it. |
| `wasm_tell_check` | Writes the reason of the code that the instance holds into `err`, clears the code, frees the trap and the error, and gives 1. Gives 0 if it holds none, and frees nothing. |

# src/wasm_stack.c

This file keeps the stack pointer of a module of C at the first call, and mends it after a trap.
`wasm_instantiate` of `src/wasm_call.c` calls `wasm_keep_stack`, and `run` calls `wasm_mend_stack`.

## The stack pointer after a trap

A module of C keeps its stack in its own memory, and a mutable global holds the stack pointer. Each call puts it back before it returns.
A trap ends the call before that. Thus each trap would leave the stack pointer of the instance one or more frames lower.
`wasm_keep_stack` looks for an export `__stack_pointer` when it links the instance. If that export is a global, it keeps the global and its value.

After a trap, `wasm_mend_stack` sets that global back to the kept value. The value is the same at the start of each call, since a call does not run inside another call.
An export of that name that is no global stays as it is.

The backend cannot read a global that the module does not export, so it cannot put such a stack pointer back.
The check at load counts the mutable globals of the module: `docs/intern/wasm_scan_globals.c.md`.
After a trap, `wasm_mend_stack` sets `lowered` when the count is not 0 and no stack pointer is kept.
Then `run` of `src/wasm_call.c` refuses each later call of the instance with the message `WASM_LOWERED` of `src/wasm_inside.h`.
Thus each such instance loses at most the frames of one trap: `docs/decisions/instance_state.md`.

## Functions

| Function | Result |
| --- | --- |
| `wasm_keep_stack` | Keeps the export `__stack_pointer` and its value, if the export is a global. |
| `wasm_mend_stack` | After a trap, puts the kept stack pointer back, or sets `lowered` for a module with a mutable global. |

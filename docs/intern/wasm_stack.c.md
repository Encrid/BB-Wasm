# src/wasm_stack.c

This file keeps the stack pointer of a module of C, and mends it after a trap.
`wasm_instantiate` of `src/wasm_call.c` calls `wasm_keep_stack`. `run` calls `wasm_save_stack` before each call, and `wasm_mend_stack` after a trap.

## The stack pointer after a trap

A module of C keeps its stack in its own memory, and a mutable global holds the stack pointer. Each call puts it back before it returns.
A trap ends the call before that. Thus each trap would leave the stack pointer of the instance one or more frames lower.
`wasm_keep_stack` looks for an export `__stack_pointer` when it links the instance.
It keeps the export only if `is_stack` finds a mutable global of `i32` or `i64`.

`wasm_save_stack` reads the value of the global before each call. Thus a module that moves its stack for good keeps the moved value.
After a trap, `wasm_mend_stack` sets the global back to that value.
If wasmtime refuses the set, it sets `lowered`, as for a module with no stack pointer.

The backend cannot read a global that the module does not export, so it cannot put such a stack pointer back.
The check at load counts the mutable globals of the module: `docs/intern/wasm_scan_globals.c.md`.
After a trap, `wasm_mend_stack` sets `lowered` when the count is not 0 and no stack pointer is kept.
Then `run` of `src/wasm_call.c` refuses each later call of the instance with the message `WASM_LOWERED` of `src/wasm_inside.h`.
Thus each such instance loses at most the frames of one trap.

A module can keep a stack in its memory with no mutable global, for example at a fixed address. The backend cannot find that stack, so a trap can leave it lower.
clang, `zig cc` and Rust keep the stack pointer in a mutable global, so their modules do not have this limit.

| Not used after a trap | Why |
| --- | --- |
| Make a new instance | It loses the own state of the module, and a reload already does it. |
| Find the global by the name section | The C API of wasmtime reaches a global only through an export. |

## The cuts

`src/wasm_inside.h` makes a constant of each of the 6 defines in the table below, false unless the build sets the define. A define with no `TEST_BUILD` stops the build at its guard.
Each stack cut build of `.toolchain/config/artifacts.toml` compiles `tests/cuts/wasm_stack_cut_<cut>.c`, which sets one define and `TEST_BUILD` and includes this file. The build takes each other object from the clean build. A rule case of `wasm-adopt-rules` runs each stack cut build as its false, by the path of the backend in its arguments.

The build `bridge_wasm_blind` compiles `tests/cuts/wasm_header_cut_size.c` in the same way, which includes `src/wasm_header.c`. It is the false of the rows `twin-rule-the-headers-of-seed-<S>` of the case `twin-direct`, whose input `gen-<S>b` runs `twin-direct` with it.
The build `bridge_wasm_cut_reason` compiles `tests/cuts/wasm_check_cut_reason.c`, which includes `src/wasm_check.c`. A program of `tests/support/host.c` runs it for an input that ends in `@noreason`.
The builds and their cuts:

| Define | Build | Cut |
| --- | --- | --- |
| `WASM_CUT_NO_RESTORE` | `bridge_wasm_cut_restore` | No set of the global after a trap. |
| `WASM_CUT_NO_LOWER` | `bridge_wasm_cut_lower` | No `lowered` after a trap. |
| `WASM_CUT_STACK_OLD` | `bridge_wasm_cut_stack` | The check by name only, and a refused set is dropped. |
| `WASM_CUT_SAVE_ONCE` | `bridge_wasm_cut_save` | One read at the first call, and not one before each call. |
| `WASM_CUT_HEADER_SIZE` | `bridge_wasm_blind` | No check of the size of the header in `src/wasm_header.c`: each size passes. |
| `WASM_CUT_NO_REASON` | `bridge_wasm_cut_reason` | `bridge.fail` keeps no code, so a failed check gives the text of the trap: `docs/intern/wasm_check.c.md`. |

Thus each false runs the code of the backend, and not a copy of it in a test.
No variable of the environment names the backend, so a true case never runs a cut build.

## Functions

| Function | Result |
| --- | --- |
| `is_stack` | Gives whether a global is mutable and of `i32` or `i64`. |
| `wasm_keep_stack` | Keeps the export `__stack_pointer`, if `is_stack` accepts it. |
| `wasm_save_stack` | Reads the value of the kept global before a call. |
| `wasm_mend_stack` | After a trap, puts the kept value back, or sets `lowered`. |

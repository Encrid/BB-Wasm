# src/wasm_offered.c

This file wraps a host function Bridge offers a module, so wasmtime can call it with raw arguments.
It reads the arguments by their kinds, calls the function, and writes the results back.

## Calling a host function

`wasm_make_offered` copies the function, its user data, and the kinds of its parameters and results.
It gives null when it cannot allocate the record.
`read_args` reads each raw argument as an `i32` or an `i64`; `write_results` writes each result back the same way.
`wasm_call_offered` is the trampoline wasmtime calls: a function that refuses traps the module with `refused by Bridge`.
`wasm_make_types` builds a wasmtime value-type list from the backend kinds.

## The cuts

Each cut of the table follows `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_TYPE_I32` | `WASM_TYPE_NO_I32` | host | An `i32` of a signature becomes an `i64`. |
| `WASM_CUT_TYPE_I64` | `WASM_TYPE_NO_I64` | host | An `i64` of a signature becomes an `i32`. |
| `WASM_CUT_SIG_PARAMS` | `WASM_NO_SIG_PARAMS` | host | A host function keeps no count of parameters, so it reads no argument. |

## Functions

| Function | Result |
| --- | --- |
| `wasm_make_offered` | Gives a record that holds a host function and its signature, or null. |
| `wasm_call_offered` | Reads the arguments, calls the function, and writes the results or traps. |
| `wasm_make_types` | Builds a wasmtime value-type list from `i32` and `i64` kinds. |

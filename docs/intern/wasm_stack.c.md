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
wasmtime refuses a set only for a global that is not mutable or has another type, and `is_stack` keeps no such global. So the set has no failure to handle.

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

A cut turns off 1 check of the source, so that a rule case can show that it fails without that check.
`src/wasm_inside.h` and `src/wasm_scan.h` give each cut a define, `WASM_CUT_<name>` or `SCAN_CUT_<name>`, and a constant that the source reads:

- In the shipped build, the constant has its clean value, mostly false, and the compiler drops the cut. The shipped build has no variable of a cut.
- A define with no `TEST_BUILD` stops the build at its guard. A case compiles `tests/refused/cut_unguarded.c` and `tests/refused/cut_guarded.c`, which set each define.
- In a build with `TEST_BUILD`, each constant is a variable that starts at its clean value: `tests/cuts/wasm_cut.c`.

Each program of cuts has 1 cut build, with `TEST_BUILD` and `tests/cuts/wasm_cut.c`.
It is `bridge_wasm_cut` for the backend, and `<program>-cut` for a rule program that links files of `src`.
A run chooses its cut by an input, and never by a variable of the environment:

- The backend takes the setting `cut`, a text, as the last of its settings: `tests/rules/cut_backend.h`. A create with no setting `cut` runs clean.
  The setting `cut_unsaid` chooses a cut and writes no line. Only `tests/support/twin_direct_backend.c` uses it, since the rows of the twin suite are the same bytes in BB-Native.
- A rule program takes the name of its cut as its first argument: `tests/rules/cut_main.h`.

The choice gives the variable of the cut its cut value, and each other variable its clean value.
Each choice of a cut writes the line `cut: <name>`, before each other line of the rule. The build refuses a name that is no cut with the text `it knows no cut '<name>'`.

The cases of the cuts keep 4 conditions:

1. The shipped build has no variable of a cut, as above.
2. The setting `cut` refuses a name that is no cut. A row of `tests/cases/wasm.toml` checks it, and its false chooses a known cut.
3. The false of each case of a cut names its line `cut: <name>` in `refused`. `[test] refusal` of `.toolchain/project.toml` makes each line `cut: ` a refusal, and each text `knows no cut` too. A line `no case ` is a refusal too, so an input that names no scenario fails. A line of a cut that no false names fails the case. Thus a false of a wrong cut, or of a name that is no cut, fails only by a refusal. A cut that changes nothing keeps the claim, and its false fails `--break`.
4. 1 case runs `bridge_wasm_cut` with no cut on a sample of the true rows of the backend rules. Thus the cut build with no cut acts as the clean build.

`test` does not need the line `cut: <name>` in the output of a false, so a rule over the case files keeps condition 3: `tests/build/cut_falses.py`.
A false of a cut runs a cut build, names a cut word, or names a line `cut: ` in `refused`.
Each such false must give exactly 1 cut word, a define that a guard of `src` knows, and `refused` must name only `cut: <that word>`.
The program writes each false that breaks the rule, with the name of its case or its row. Its case adds a fake false as its false input: a cut build with no cut word, or a line of another cut.

The reason is the time of the tests. A build for each cut compiled and linked the backend again, about 70 times, and each rule program again for each of its cuts. With 1 cut build for each program, `test --build` makes far fewer compiles and links.

A rule case of `wasm-adopt-rules` gives the path of `bridge_wasm_cut` and the name of the cut in its false:

| Define | Cut |
| --- | --- |
| `WASM_CUT_NO_RESTORE` | No set of the global after a trap. |
| `WASM_CUT_NO_LOWER` | No `lowered` after a trap. |
| `WASM_CUT_STACK_OLD` | The check by name only, so the engine refuses the set of a global that is not mutable. |
| `WASM_CUT_SAVE_ONCE` | One read at the first call, and not one before each call. |
| `WASM_CUT_LOWER_ALL` | A trap lowers a module with no mutable global too. The rule `lower` of `wasm-adopt-rules` runs it. |
| `WASM_CUT_NO_REASON` | `bridge.fail` keeps no code, so a failed check gives the text of the trap: `docs/intern/wasm_check.c.md`. |

Thus each false runs the code of the backend, and not a copy of it in a test.
No variable of the environment chooses a cut, so a true case never runs a cut.

## Functions

| Function | Result |
| --- | --- |
| `is_stack` | Gives whether a global is mutable and of `i32` or `i64`. |
| `wasm_keep_stack` | Keeps the export `__stack_pointer`, if `is_stack` accepts it. |
| `wasm_save_stack` | Reads the value of the kept global before a call. |
| `wasm_mend_stack` | After a trap, puts the kept value back, or sets `lowered`. |

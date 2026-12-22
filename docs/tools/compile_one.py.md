# tools/compile_one.py

This tool checks 1 source in C with the zig of the toolchain. It gives the errors and the status of the compiler.
A case claims with it that a source does not compile, as a refusal at compile time asks.

## Usage

`python tools/compile_one.py [--rows] <source> [<include folder> or -D<name>...]`

It runs `zig cc -target wasm32-freestanding -std=c23 -c` on the source, with `-I` for each include folder. An argument that starts with `-D` goes to the compiler as it is, as a define.

The object goes to a folder of its own in the temporary folder of the build tree, which the tool deletes after.
So the tool leaves no file. zig keeps its caches in the build tree, as `inside()` of `.toolchain/tools/shared.py` sets them.
With no `--rows`, it compiles the source 1 time. It prints what the compiler writes, and exits with the status of the compiler.

It finds zig as the toolchain does, with `zig_found` of `.toolchain/tools/fetch.py` and the table `[zig]` of `.toolchain/toolchain.toml`.

## Rows

With `--rows` as its first argument, it is the program of a table: `docs/contributing/tests.md`, *Tables*.
It reads one row on each line of its standard input: the defines of that row, split by spaces. Each word of a row starts with `-D`.

It reads all the rows, then compiles the source with the arguments and the defines of each row.
It compiles as many rows at the same time as the machine has processors, `os.cpu_count()`. Thus a long table starts no more compilers than that.
When that count is not known, it compiles 1 row at a time. The bound is for 1 process: `test` starts several copies of a table at once, and each copy has a bound of its own. A compile that fails is not cached, so one compile after the other would make a table slow.

For each row, it prints the lines that the compiler writes and that are not empty, then `status <status of the compiler>`, then an empty line.

A row with a word that does not start with `-D` is not compiled. Its answer is a line that names the word, then an empty line. Thus a word with no `-D` never becomes an include folder, and a define is never lost.
It answers the rows in their order, and exits with 0.
`--rows` in any other place, or 2 times, stops the tool before it compiles.

## The cases

`tests/refused/name_pointer.c` gives a pointer as the name of a system. It must not compile: `docs/extern/bridge_wasm_scratch.h.md`, *The arena*.
`tests/refused/log_pointer.c` gives a pointer as the text of a log line. It must not compile either.
`tests/refused/name_literal.c` gives a string literal and an array of `char`, and compiles. It is the false variant.

`tests/refused/inside_cut.c` reads a cut of `src/wasm_cuts.h`. With one `WASM_CUT_*` define and no `-DWASM_TEST_BUILD`, it must not compile: `docs/intern/wasm_stack.c.md`, *The cuts*. Each of the 5 defines is a row of a table. With the define and the test build, it compiles: that is the false variant of the row.

The same table holds a row of a word with no `-D`: the tool refuses it and compiles nothing. Its false variant is the word with `-D`, which compiles.
The case `compile_one refuses --rows after the source` gives `--rows` after the source. Its false variant gives it first.
The case `compile_one refuses a second --rows` gives `--rows` 2 times. Its false variant gives it once.

## Messages

| Line | Cause |
| --- | --- |
| `usage: python tools/compile_one.py [--rows] <source> [<include folder> or -D<name>...]` | No source. |
| `compile_one: zig <version> is neither fetched nor on the path` | No zig of the version of the toolchain. |
| `compile_one: --rows is there 2 times, and it comes once` | `--rows` is the first argument and is there again. The tool exits with 1. |
| `compile_one: --rows comes first, before the source` | `--rows` is not the first argument. The tool exits with 1. |
| `compile_one: <word> is not a define, and a row holds only -D<name> words` | A word of a row does not start with `-D`. It is the answer to that row. |

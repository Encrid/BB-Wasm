# src/wasm_scan_globals.c

This file reads the globals that a module defines, and counts the mutable ones in `mutables`.
A module of C keeps its stack pointer in a mutable global. After a trap, `call` asks if the module has one: `docs/intern/wasm_call.c.md`.
The backend cannot tell a stack pointer from another mutable global, so it counts each one.

The value of a global is a constant expression, and the reader skips its instructions up to `end`.
It knows the constants of each type, `global.get`, `ref.null`, `ref.func`, `v128.const`, and the `add`, `sub` and `mul` of the extended constants.
Each other instruction makes the module one that the check cannot read.
A bad read of the opcode after `0xFD` keeps the module bad, also when the low 32 bits of the opcode give 12.

The heap type of `ref.null` and the type of a global are read as 1 byte. That holds while the engine has garbage collection and function references off, as then it refuses each type of more than 1 byte.
The opcode after `0xFD` is a number, and a number past 32 bits marks the reader bad, though its low bits can read as 12. So `skip_other` keeps that mark, and does not write over it.

## Functions

| Function | Result |
| --- | --- |
| `is_math` | Gives whether an instruction is one of the `add`, `sub` and `mul` of the extended constants. |
| `skip_other` | Reads `v128.const`, or a math instruction of an extended constant, or marks the reader bad. It keeps a bad mark of the read. |
| `skip_operand` | Skips the immediate of one instruction of a constant expression, or marks the reader bad. |
| `skip_init` | Skips a constant expression up to its `end`. |
| `scan_globals` | Reads the globals, and adds each mutable one to `mutables`. |

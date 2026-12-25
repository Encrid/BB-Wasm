# src/wasm_scan_flow.c

This file reads the immediates of the blocks, the calls and the prefixes.

A call to an imported function becomes that import. A call to `bridge.fail` becomes one mark, whatever its index, so the call of an accessor in a module matches the call in `acc.wasm`. A call to a defined function becomes the accessor that it matches, or a mark of no match.
If that match is not known yet, `scan_call` writes the callee in `wait` of the walk, and gives false: the walk then waits.

The type of a block is the empty type `0x40`, a value type of 1 byte, or a type index of 0 or more.
A negative type of more than 1 byte, or a negative byte that names no type, is no block type, and the check refuses it.
`SCAN_BLOCK_CODES` holds bit `-1 - type` of each negative type of 1 byte that names a type: `0x40`, i32, i64, f32, f64, v128, funcref and externref.

## Functions

| Function | Result |
| --- | --- |
| `scan_block` | Copies the type of a block, read as an s33. A negative type must be 1 byte that names a type, as `SCAN_BLOCK_CODES` lists, else the scan is bad. |
| `scan_call` | Writes the callee of a call as an import, an accessor, or no match, or waits for its match. |
| `scan_matched` | Gives the accessor that a defined function matches, -1, or `SCAN_UNKNOWN` before its match. |
| `scan_two` | Copies 2 indices. |
| `scan_prefix` | Reads the opcode after a prefix, and its immediates. |

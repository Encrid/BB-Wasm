# src/wasm_scan_signed.c

This file reads the signed numbers of the binary format, as LEB128 with the sign in the last bit read.
Each reader holds to the width that the format gives its number:

| Number | Most bytes | Range | Holds it |
| --- | --- | --- | --- |
| s32 | 5 | -2^31 to 2^31 - 1 | `i32.const` |
| s33 | 5 | -2^32 to 2^32 - 1 | a block type that is an index |
| s64 | 10, with a 10th byte of 0 or `0x7F`, the sign of bit 63 | -2^63 to 2^63 - 1 | `i64.const` |

A number past its width marks the scan as bad. An s64 reader in place of the s32 reader would accept a value that the format refuses.

## Functions

| Function | Result |
| --- | --- |
| `signed_leb` | Reads a LEB128 number with `scan_leb`, and extends its sign. |
| `scan_s64` | Reads an s64 with a valid 10th byte. |
| `scan_s32` | Reads an s32, and marks the scan bad past 5 bytes or past its range. |
| `scan_s33` | Reads an s33, and marks the scan bad past 5 bytes or past its range. |
| `scan_skip_const` | Reads the value of `i32.const` (`0x41`) as an s32, else the value of `i64.const` as an s64. |

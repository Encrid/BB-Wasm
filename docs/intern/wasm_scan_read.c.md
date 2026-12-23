# src/wasm_scan_read.c

This file reads the unsigned numbers of the binary format, as LEB128, and a skip of bytes.
`docs/intern/wasm_scan_signed.c.md` reads the signed numbers.

A number that runs past its bytes, or past 64 bits, marks the scan as bad.
The binary format also limits the bytes of each number, and the check holds to each limit:

- A u32 takes at most 5 bytes, and its value fits in 32 bits.
- In the 10th byte of a u64, only bit 0 is in the number. Each other bit marks the scan as bad, so it cannot drop with no fault.

## Functions

| Function | Result |
| --- | --- |
| `scan_leb` | Reads the bytes of a LEB128 number, and gives the shift and the last byte. The last byte is 0 if the read stops at a fault. |
| `scan_u64` | Reads an unsigned LEB128 number of at most 64 bits, with no bit past 64. |
| `scan_u32` | Reads an unsigned LEB128 number of at most 5 bytes, and marks the scan bad above 32 bits. |
| `scan_skip` | Skips a count of bytes, or marks the scan bad if fewer remain. |

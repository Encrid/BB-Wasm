# src/wasm_scan_names.c

This file reads a byte, a name and the limits of a memory or a table.

## The widths of the limits

The check reads each size of the limits as the engine reads it.
A memory or a table of 32 bits has u32 sizes, and flag `0x04` gives u64 sizes.
The core specification 3.0 reads each size as a u64, and bounds it later, at validation.
So there, a small size of 6 to 10 bytes on a memory of 32 bits is valid.
The parser of wasmtime reads that size as a u32, and refuses it.
The check follows the engine, so the two never read one module in two ways.

A flag bit past `0x07`, such as `0x08` for a page size, adds fields that the check does not read.
So the check refuses that flag, and the engine also refuses it now.

## Names

A name is a length and that many bytes. The file keeps a pointer into the module, and copies nothing.
A name whose bytes run past the end is empty, so no compare reads past the end of the module.

## Functions

| Function | Result |
| --- | --- |
| `scan_byte` | Reads 1 byte, or marks the scan bad at the end. |
| `scan_name` | Reads a name. |
| `scan_name_is` | Tells if a name is a text. |
| `scan_limit` | Skips 1 size of the limits, as a u64 if the memory or table has 64 bits, else as a u32. |
| `scan_limits` | Skips the limits: a flag, the least size, and the most size if the flag has it. Gives whether flag `0x04` gives 64 bits. A flag with a bit past `0x07` makes the scan bad. |

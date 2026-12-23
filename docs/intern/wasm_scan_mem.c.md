# src/wasm_scan_mem.c

This file reads the immediates that name a memory, and writes the role of the memory.

The offset of a load or a store is a u32 on a memory of 32 bits. On a memory of 64 bits, it is a u64.
Bit 6 of the alignment names the memory of the load, and that memory gives the width.
An imported memory keeps the width of its limits.
`docs/intern/wasm_scan_names.c.md`, *The widths of the limits*, tells why the check reads as the engine reads.
A memory of Bridge in a function marks that function as one that touches Bridge.

## Functions

| Function | Result |
| --- | --- |
| `scan_memarg` | Reads the alignment, the memory and the offset of a load or a store, and a lane if it has one. The offset is a u64 on a memory of 64 bits, else a u32. |
| `scan_memory` | Reads the memory of `memory.size`, `memory.grow` or `memory.fill`. |
| `scan_copy` | Reads the 2 memories of `memory.copy`. |
| `scan_init` | Reads the data segment and the memory of `memory.init`. |

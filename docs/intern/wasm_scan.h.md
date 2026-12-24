# src/wasm_scan.h

The types and the functions of the check at load: `docs/intern/wasm_scan_check.c.md`.
They hold the reader of the binary format of wasm, the walk over the instructions, and the match of the accessors.
`scan_module_t` also counts in `mutables` the mutable globals that the module defines. `SCAN_REFUSED_WHY` is the size of the reason of `scan_refused`.

A role tells what a memory of the module is:

| Role | Memory |
| --- | --- |
| `SCAN_SHARED` | The import `bridge.shared`. |
| `SCAN_PRIVATE` | The import `bridge.private`. |
| `SCAN_OWN` | A memory that the module defines, or the import `main.memory` of `acc.wasm`. |
| `SCAN_OTHER` | Each other memory. |

A kind tells which immediates an opcode has, so the walk knows how to read them.

## The cuts

The cuts work as `docs/intern/wasm_stack.c.md`, *The cuts*, states, with the defines of this header.
The rule of the widths of the numbers is in `tests/rules/scan_reads.c`, which `scan_closed.c` calls.
A rule case of `tests/rules/scan_closed.c` runs the cut build `wasm-scan-rules-cut` as its false, with a cut of the table:

| Define | Constant | File | Cut |
| --- | --- | --- | --- |
| `SCAN_CUT_VERSION` | `SCAN_HEADER_CHECKED` is 4 | `src/wasm_scan_module.c` | The check reads the magic of the header, and not its version. |
| `SCAN_CUT_SHORT` | `SCAN_NO_SHORT` | `src/wasm_scan_module.c` | No check that the module holds the 8 bytes of the header. |
| `SCAN_CUT_SKIP` | `SCAN_NO_SKIP_END` | `src/wasm_scan_read.c` | A skip past the end is not a fault. |
| `SCAN_CUT_NUMBER` | `SCAN_NO_NUMBER_END` | `src/wasm_scan_read.c` | A number reads past the end of the module. |
| `SCAN_CUT_INIT_SUB` | `SCAN_NO_SUB_KEEP` | `src/wasm_scan_globals.c` | The read of the opcode after `0xFD` in the value of a global writes over the bad mark of that read. |
| `SCAN_CUT_U32_LONG` | `SCAN_NO_U32_LONG` | `src/wasm_scan_read.c` | A u32 of more than 5 bytes is not a fault. |
| `SCAN_CUT_U64_WIDE` | `SCAN_NO_U64_WIDE` | `src/wasm_scan_read.c` | Bits past 64 in the 10th byte of a u64 drop with no fault. |
| `SCAN_CUT_S64_WIDE` | `SCAN_NO_S64_WIDE` | `src/wasm_scan_signed.c` | A 10th byte of an s64 that is not the sign of bit 63 is not a fault. |
| `SCAN_CUT_S32_WIDE` | `SCAN_NO_S32_WIDE` | `src/wasm_scan_signed.c` | An s32 past 5 bytes or past its range is not a fault. |
| `SCAN_CUT_S33_WIDE` | `SCAN_NO_S33_WIDE` | `src/wasm_scan_signed.c` | An s33 past 5 bytes or past its range is not a fault. |
| `SCAN_CUT_MEM32_WIDE` | `SCAN_NO_MEM32_WIDE` | `src/wasm_scan_names.c` | The limits of a memory or table of 32 bits read as u64. |
| `SCAN_CUT_MEMARG32_WIDE` | `SCAN_NO_MEMARG32_WIDE` | `src/wasm_scan_mem.c` | The offset of a load or store on a memory of 32 bits reads as a u64. |
| `SCAN_CUT_BLOCK_NEG` | `SCAN_NO_BLOCK_NEG` | `src/wasm_scan_flow.c` | A negative block type that names no type is not a fault. |
| `SCAN_CUT_LIMIT_FLAGS` | `SCAN_NO_LIMIT_FLAGS` | `src/wasm_scan_names.c` | A limit flag with a bit past `0x07` is not a fault. |

A number that ends past the cut changes no answer, as a later check refuses the module. So the rule puts each copy just before a page that no read may reach, and a read past the cut faults there. The rule catches the fault and fails.

The rule of `tests/rules/scan_refusals.c` holds the table of the texts of `scan_refused`. Its seeds put 1 fault in a valid module, and each fault must give its text. A rule case runs the cut build `wasm-scan-refusals-cut` with a cut as its false. It also runs the cuts `SCAN_CUT_NUMBER` and `SCAN_CUT_SKIP` of the table above. These are the defines of its cuts:

| Define | Constant | File | Cut |
| --- | --- | --- | --- |
| `SCAN_CUT_BYTE` | `SCAN_NO_BYTE_END` | `src/wasm_scan_names.c` | A byte reads past the end of the module. |
| `SCAN_CUT_ELEVEN` | `SCAN_NO_SHIFT_MOST` | `src/wasm_scan_read.c` | A number of 11 bytes or more is not a fault. |
| `SCAN_CUT_TENTH` | `SCAN_SHIFT_MOST` is 56 | `src/wasm_scan_read.c` | A number of 10 bytes is a fault. |
| `SCAN_CUT_U32` | `SCAN_NO_U32_MOST` | `src/wasm_scan_read.c` | `scan_u32` keeps the low 32 bits of a greater value. |
| `SCAN_CUT_FUNCTIONS` | `SCAN_NO_FUNCTIONS_MOST` | `src/wasm_scan_codes.c` | No limit of 65536 functions. |
| `SCAN_CUT_SECOND` | `SCAN_NO_SECOND` | `src/wasm_scan_codes.c` | A second function section replaces the first. |
| `SCAN_CUT_COUNT` | `SCAN_NO_CODE_COUNT` | `src/wasm_scan_codes.c` | A code count that is not the count of the functions is not a fault. |
| `SCAN_CUT_MODE` | `SCAN_NO_MODE_MOST` | `src/wasm_scan_exports.c` | A data mode past 2 is not a fault. |
| `SCAN_CUT_GLOBAL` | `SCAN_NO_GLOBAL_OFFSET` | `src/wasm_scan_exports.c` | A data offset of `global.get` is a fault. |
| `SCAN_CUT_I64` | `SCAN_NO_I64_OFFSET` | `src/wasm_scan_exports.c` | A data offset of `i64.const` is a fault. |
| `SCAN_CUT_OFFSET` | `SCAN_NO_OFFSET_OP` | `src/wasm_scan_exports.c` | A data offset of another instruction is not a fault. |
| `SCAN_CUT_OFFSET_END` | `SCAN_NO_OFFSET_END` | `src/wasm_scan_exports.c` | A data offset with another byte in place of its end is not a fault. |
| `SCAN_CUT_IMPORT` | `SCAN_NO_IMPORT_KIND` | `src/wasm_scan_imports.c` | An import of a kind past 3 is not a fault. |
| `SCAN_CUT_FC` | `SCAN_NO_FC_MOST` | `src/wasm_scan_kinds.c` | An opcode past 17 after `0xFC` has no immediate. |
| `SCAN_CUT_FD` | `SCAN_NO_FD_MOST` | `src/wasm_scan_kinds.c` | An opcode past 255 after `0xFD` has no immediate. |
| `SCAN_CUT_ROLE` | `SCAN_NO_ROLE_BOUND` | `src/wasm_scan_mem.c` | An instruction reads the role of a memory past the memories. |
| `SCAN_CUT_UNKNOWN` | `SCAN_NO_UNKNOWN` | `src/wasm_scan_walk.c` | An opcode that the walk does not know has no immediate. |
| `SCAN_CUT_TAIL` | `SCAN_NO_TAIL` | `src/wasm_scan_walk.c` | Bytes after the last end of a body are not a fault. |
| `SCAN_CUT_MERGE` | `SCAN_NO_MERGE` | `src/wasm_scan_walk.c` | Each group of locals is a run of its own, also after a group of the same type. |
| `SCAN_CUT_NAME` | `SCAN_NO_NAME_END` | `src/wasm_scan_names.c` | A cut name keeps its length, so its compare reads past the module. |
| `SCAN_CUT_GLOBAL_OP` | `SCAN_NO_GLOBAL_OP` | `src/wasm_scan_globals.c` | An instruction that is no constant is taken in a value of a global. |
| `SCAN_CUT_INIT_SUB` | `SCAN_NO_SUB_KEEP` | `src/wasm_scan_globals.c` | The opcode after `0xFD` in a value of a global clears the bad mark of its own read. |

A number reads its bytes from bit 0, 7 bits each. The shift of a byte keeps its low 6 bits. Thus in the build of `SCAN_CUT_ELEVEN`, a number of 11 bytes shifts by less than 64. The clean build never shifts past 63, so the mask changes no value.

12 more defines cut the reasons of the check. A case of `tests/rules/scan_reasons.c` runs the cut build `wasm-scan-reasons-rules-cut` with a cut as its false. That rule makes modules from each seed, and compares the reason of each module with the reason that its own model gives:

| Define | Constant | File | Cut |
| --- | --- | --- | --- |
| `SCAN_CUT_EXPORT` | `SCAN_NO_EXPORT_CHECK` | `src/wasm_scan_exports.c` | An export of a memory of Bridge is not a fault. |
| `SCAN_CUT_EXPORT_ANY` | `SCAN_EXPORT_ANY` | `src/wasm_scan_exports.c` | An export of each memory is a fault. |
| `SCAN_CUT_DATA` | `SCAN_NO_DATA_CHECK` | `src/wasm_scan_exports.c` | Active data on a memory of Bridge is not a fault. |
| `SCAN_CUT_DATA_ANY` | `SCAN_DATA_ANY` | `src/wasm_scan_exports.c` | Active data on each memory is a fault. |
| `SCAN_CUT_REACH` | `SCAN_NO_REACH` | `src/wasm_scan_check.c` | A function that reaches Bridge and matches no accessor is not refused. |
| `SCAN_CUT_TOUCH_OWN` | `SCAN_TOUCH_OWN` | `src/wasm_scan_mem.c` | An access to an own memory marks the function. |
| `SCAN_CUT_NO_MATCH` | `SCAN_NO_MATCH` | `src/wasm_scan_stack.c` | No body matches an accessor. |
| `SCAN_CUT_MATCH_LEN` | `SCAN_MATCH_LEN` | `src/wasm_scan_stack.c` | A body of the same length matches, with no compare of its bytes. |
| `SCAN_CUT_FILL` | `SCAN_NO_FILL` | `src/wasm_scan_kinds.c` | `memory.fill` reads as an index of no memory. |
| `SCAN_CUT_LANE` | `SCAN_NO_LANE` | `src/wasm_scan_kinds.c` | The SIMD lane opcodes read with no lane byte. |
| `SCAN_CUT_LAST_REASON` | `SCAN_LAST_REASON` | `src/wasm_scan_out.c` | A later reason writes over the first. |
| `SCAN_CUT_MEMORIES` | `SCAN_NO_MEMORY_LIMIT` | `src/wasm_scan_imports.c` | A module past 16 memories is not unread. |

The cut `SCAN_CUT_LANE` changes the reason only when the walk loses its place. So each seed ends a body with a lane opcode of the lane 3. The lost walk then reads the byte 3 as `loop`, and the body ends inside that block.

6 more defines of this header are cuts of the rule `refuse` of `tests/backend_rule`. The doc of each file that reads one has its row.

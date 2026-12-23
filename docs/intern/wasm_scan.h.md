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

The 8 defines of this header are cuts, and each works as `docs/intern/wasm_stack.c.md`, *The cuts*, states.
The program `wasm-scan-rules-cut-<cut>` compiles `tests/cuts/wasm_scan_cut_<cut>.c` in place of the file of the cut, and a rule case of `tests/rules/scan_closed.c` runs it as its false:

| Define | Constant | File | Cut |
| --- | --- | --- | --- |
| `SCAN_CUT_VERSION` | `SCAN_HEADER_CHECKED` is 4 | `src/wasm_scan_module.c` | The check reads the magic of the header, and not its version. |
| `SCAN_CUT_SHORT` | `SCAN_NO_SHORT` | `src/wasm_scan_module.c` | No check that the module holds the 8 bytes of the header. |
| `SCAN_CUT_SKIP` | `SCAN_NO_SKIP_END` | `src/wasm_scan_read.c` | A skip past the end is not a fault. |
| `SCAN_CUT_NUMBER` | `SCAN_NO_NUMBER_END` | `src/wasm_scan_read.c` | A number reads past the end of the module. |
| `SCAN_CUT_INIT_SUB` | `SCAN_NO_SUB_KEEP` | `src/wasm_scan_globals.c` | The read of the opcode after `0xFD` in the value of a global writes over the bad mark of that read. |
| `SCAN_CUT_U32_LONG` | `SCAN_NO_U32_LONG` | `src/wasm_scan_read.c` | A u32 of more than 5 bytes is not a fault. |
| `SCAN_CUT_U64_WIDE` | `SCAN_NO_U64_WIDE` | `src/wasm_scan_read.c` | Bits past 64 in the 10th byte of a u64 drop with no fault. |
| `SCAN_CUT_S64_WIDE` | `SCAN_NO_S64_WIDE` | `src/wasm_scan_read.c` | A 10th byte of an s64 that is not the sign of bit 63 is not a fault. |

A number that ends past the cut changes no answer, as a later check refuses the module. So the rule puts each copy just before a page that no read may reach, and a read past the cut faults there. The rule catches the fault and fails.

# src/wasm_scan_job.c

This file makes and frees the job of 1 check: the trusted accessors, their canonical forms, and the module.

The accessors come from the copy of `acc.wasm` that the backend holds: `docs/intern/wasm_scan_acc.c.md`.

## The cuts

Each cut of the table follows `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `SCAN_CUT_SAY_CANONS` | `SCAN_SILENT_CANONS` | refuse | A refused calloc of the forms is not out of memory. |
| `SCAN_CUT_SAY_MATCH` | `SCAN_SILENT_MATCH` | refuse | A refused malloc of the memos is not out of memory. |
| `SCAN_CUT_SAY_TOUCHED` | `SCAN_SILENT_TOUCHED` | refuse | A refused calloc of the touches is not out of memory. |
| `SCAN_CUT_SAY_FRAMES` | `SCAN_SILENT_FRAMES` | refuse | A refused calloc of the frames is not out of memory. |

## Functions

| Function | Result |
| --- | --- |
| `scan_load` | Reads the accessors and makes their forms, then reads the module and makes its memos and the room of its frames. |
| `scan_free_job` | Frees each form, each memo, the frames and each list of bodies. |

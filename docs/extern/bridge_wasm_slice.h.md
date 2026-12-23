# include/bridge_wasm_slice.h

This header gives the slice of the call that runs, for a system of `BRIDGE_RUN_SPLIT`.
A header of 152 bytes, `BRIDGE_HEADER_SPLIT`, holds a `bridge_slice_t` at `BRIDGE_SLICE_AT`. A header of 148 bytes has none, and the call is slice 0 of 1.

Slice `i` of `n` slices of a table of `rows` rows is the rows from `rows * i / n` to `rows * (i + 1) / n`.
Each product is of 64 bits, and the division rounds down, as Bridge does. Thus the slices of a table cover each row one time.
Bridge writes no slice that is not below its count. If a header has one, the call is slice 0 of 0, and it walks no row. Thus a fault in the header does not apply the changes of a row two times.

## The cuts

A test build sets `BB_WASM_TEST_BUILD` and one define of the table. A define with no `BB_WASM_TEST_BUILD` stops the build.
The programs `slice-rules-cut-past` and `slice-rules-cut-zero` of `tests/rules/slice_rule.c` set one each, and a rule case runs each one as its false:

| Define | Constant | Cut |
| --- | --- | --- |
| `BRIDGE_SLICE_CUT_PAST` | `BRIDGE_SLICE_NO_PAST` | A slice that is not below its count is kept. |
| `BRIDGE_SLICE_CUT_ZERO` | `BRIDGE_SLICE_ZERO_ALL` | A count of 0 gives slice 0 of 1, which walks each row. |

## Functions

| Function | Result |
| --- | --- |
| `bridge_get_slice` | Gives the slice of the call. A header of 148 bytes gives slice 0 of 1. A header of 152 bytes with a slice that is not below its count, or with a count of 0, gives slice 0 of 0. |
| `bridge_slice_first` | Gives the first row of the slice, for a table of `rows` rows. Slice 0 of 0 gives 0. |
| `bridge_slice_end` | Gives the end of the slice: the first row after it, for a table of `rows` rows. Slice 0 of 0 gives 0. |

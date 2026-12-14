# include/bridge_wasm_slice.h

This header gives the slice of the call that runs, for a system of `BRIDGE_RUN_SPLIT`: https://github.com/Encrid/Bridge/blob/v0.17.0/docs/decisions/split_systems.md.
A header of 152 bytes, `BRIDGE_HEADER_SPLIT`, holds a `bridge_slice_t` at `BRIDGE_SLICE_AT`. A header of 148 bytes has none, and the call is slice 0 of 1.

Slice `i` of `n` slices of a table of `rows` rows is the rows from `rows * i / n` to `rows * (i + 1) / n`.
Each product is of 64 bits, and the division rounds down, as Bridge does. Thus the slices of a table cover each row one time.

## Functions

| Function | Result |
| --- | --- |
| `bridge_get_slice` | Gives the slice of the call. A header of 148 bytes, or a slice that is not below its count, gives slice 0 of 1. |
| `bridge_slice_first` | Gives the first row of the slice, for a table of `rows` rows. |
| `bridge_slice_end` | Gives the end of the slice: the first row after it, for a table of `rows` rows. |

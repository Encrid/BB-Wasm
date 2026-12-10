# include/bridge_wasm_span.h

This header reads a query's spans from the query list in the private header.
A span is one matched table: its id, 4 bytes.
The row count of each table is in the table directory of the shared memory, which Bridge writes once at each barrier.

## The checks

`bridge_get_query` traps for a query past the last query. The query slots end where the observer slots begin: Bridge writes them so, in `block_write_header`.
`bridge_get_span` traps for a span past the spans of the query. Thus a module never reads other private memory as a span.

## Functions

| Function | Result |
| --- | --- |
| `bridge_get_query` | Gives the address of the slot of a query, or traps. |
| `bridge_get_span_count` | Gives how many spans a query matched. |
| `bridge_get_span` | Gives the address of span `i` of a query. |
| `bridge_get_span_table` | Gives the id of the table that a span names. |
| `bridge_get_rows` | Gives how many rows the table of a span has, through `acc_get_rows`. |

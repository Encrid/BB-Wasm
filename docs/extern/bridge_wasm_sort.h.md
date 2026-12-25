# include/bridge_wasm_sort.h

This header sorts the rows of a query, in the scratch arena, and reads the sorted ids.
BB-Native sorts the same way, and gives the same order.

## A sort

`BRIDGE_SORT(query, T, field, slot)` sorts by a field of a scalar type: `docs/extern/bridge_wasm_sort_key.h.md`.
`BRIDGE_SORT_BY(query, compare)` sorts by a function of the module, which reads what it needs, as `BRIDGE_GET` does.
Both give a `bridge_sorted_t`. `BRIDGE_SORTED_ID(sorted, i)` gives the id at `i`, and `sorted.count` counts them.

The order puts the smaller key first. A tie goes to the smaller id.
For `BRIDGE_SORT_BY`, the function decides first, and a tie goes to the smaller id.
No two rows tie on the id, so the order is total.
It does not hang on the order of the tables or of the rows, or on the backend.
So the sort is stable for the order of the ids.

`bridge_sort(query, k, compare)` takes the records, then sorts them in place, with a heap sort.
It takes no memory past the records: `docs/extern/bridge_wasm_sort_key.h.md`, *The scratch arena*.
`bridge_is_before` compares two records, `bridge_swap_records` swaps two, and `bridge_sift` moves a record down the heap.

A function given to `BRIDGE_SORT_BY` that does not order the rows the same way at each call gives an order that hangs on the heap.
The ids are then all there, each once.

## Reading an id

`bridge_get_sorted(s, i)` reads the id of the record `i`.
An index that is not below `count` traps, and so does a list that the scratch arena does not hold.
A list from an earlier call reads what the scratch arena now holds: the module keeps a list only for the call that sorted it.

This is how `Query::sort` of a reference ECS works: it collects the rows, sorts them, and gives the entities in order.
Here the module reads each id, and reaches each field through it.

## No order in storage

Bridge keeps no order in storage, and has no groups by value. Only the call that sorts pays for the sort.

| Not used | The condition that brings it back |
| --- | --- |
| An order that Bridge keeps in storage | A profile shows many systems that sort the same rows in each round. |
| Groups by value | Bridge splits tables by value, which it does not do now. |
| No sort, so that each module writes its own, with its own order and its own ties | Never. This helper gives each module one sort, with one rule for ties, the smaller id, and the same result on each backend. |

## Functions

| Function | Result |
| --- | --- |
| `bridge_is_before` | Gives whether a record comes before another. |
| `bridge_swap_records` | Swaps two records. |
| `bridge_sift` | Moves a record down the heap. |
| `bridge_sort` | Gives the sorted list of the rows of a query. |
| `bridge_get_sorted` | Gives the id at an index of a sorted list. |

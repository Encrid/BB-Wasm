# include/bridge_wasm_sort_key.h

This header holds the types of a sort, and puts the records of a sort in the scratch arena: `docs/extern/bridge_wasm_sort.h.md`.
BB-Native has the same types and the same keys.

## The types

`bridge_sorted_t` is the list that a sort gives.

| Field | Meaning |
| --- | --- |
| `at` | The offset of the first record in the private memory. |
| `count` | The count of the records: the rows of the query. |

`bridge_sort_key_t` names the field that a sort reads in each row.

| Field | Meaning |
| --- | --- |
| `slot` | The slot of the type. |
| `field` | The offset of the field in the type. |
| `width` | The size of the field: 1, 2, 4 or 8 bytes. |
| `kind` | `BRIDGE_SORT_UNSIGNED`, `BRIDGE_SORT_SIGNED` or `BRIDGE_SORT_FLOAT`. |

`BRIDGE_SORT_KIND(v)` gives the kind of a scalar type at the build, and refuses another type.
A `char` sorts as a signed number, as on each target of BB-Native, so that the order is the same on both.
`bridge_compare_t` is a function of the module: negative if `a` comes first, positive if `b` comes first, 0 for a tie.

## The records

A record is 16 bytes: the key as an unsigned 64-bit number, then the id. `BRIDGE_SORT_RECORD` is its size.
`bridge_order_key(v, width, kind)` turns the bytes of a field into a key whose unsigned order is the order of the values:

| Kind | Key |
| --- | --- |
| Unsigned | The value. |
| Signed | The value, widened with its sign, with the top bit flipped. |
| Float | The bits, all flipped for a negative number, or the sign bit set for another. |

So floats follow the total order of IEEE 754: -0.0 comes before 0.0, and a NaN comes at the end of its sign.

`bridge_read_key(k, table, row)` reads the field of a row through `bridge_read_width`, which picks the accessor of its width.
A table or a toggle takes the table and the row, and another kind takes the id of the row.
So the traps of `BRIDGE_GET` and of `BRIDGE_GET_ID` hold: a row without the type traps.
A slot past the last type traps before the read.

`bridge_collect(query, k)` counts the rows of the spans of the query, and takes 16 bytes for each from the scratch arena.
`bridge_put_rows` writes the records of a table, through `bridge_set_own_64` of `include/bridge_wasm_scratch.h`. With no key, each key is 0.

## The scratch arena

A sort takes 16 bytes for each row of the query, from the free scratch arena, aligned on 8.
The records stay until the call returns, so each sort of a call takes its own records.
If the free scratch arena is smaller, `bridge_take_for` fails the check `BRIDGE_CHECK_SORT`, and Bridge fails the call.
The size of the scratch arena is the setting `scratch` of the module.

A query has fewer than 2^28 rows, since the shared memory is under 4 GiB.
Each row takes an id of 8 bytes in a block, and a record of 12 bytes in the entity index.
So the count of bytes fits in 32 bits.

## Functions

| Function | Result |
| --- | --- |
| `bridge_order_key` | Gives the key of a value. |
| `bridge_read_width` | Reads a field through the accessor of its width, without its sign. |
| `bridge_read_key` | Gives the key of the field of a row. |
| `bridge_put_rows` | Writes the records of a table, and gives where the next record goes. |
| `bridge_collect` | Takes the records of a query in the scratch arena. |

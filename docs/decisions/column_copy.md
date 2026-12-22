# Column copy

The question: how does a wasm module read and write the cells of a column with one check, and not a check for each cell?
State: decided on 2026-12-21, by `docs/contributing/needs.md`: *8. Conclusion*.

## 0. Where it sits

A wasm module reaches the memories of Bridge only through the accessors of `acc.wasm`: `docs/intern/bridge_wasm.wat.md`.
Each `BRIDGE_GET` and each `BRIDGE_SET` is a call of an accessor, and each call runs the full checks of one cell.
A system that walks a column thus pays a call and the checks for each cell that it reads or writes.

The perf round of Bridge-Unreal measured the gap on 2026-12-20, with BB-Wasm v0.20.1. Its report is the section The gap of WebAssembly, in docs/usage/performance.md of Bridge-Unreal.
The same module moved 1,000 actors in 38.5 us in WebAssembly, and in 14.75 us in native code.
A read of a cell cost about 5.8 ns more in WebAssembly. The call was about 40% of that gap, and the checks were the rest.
BB-Native inlines the same checks, so clang checks a cell once for its read and its write.

The owner decided on 2026-12-21 to add a checked column span and a copy. A solution checks a span once, then reads or writes its cells with no check for each cell.

## 1. The problem

- Each access of a cell is a call. A module cannot inline an accessor, since the check at load refuses a module whose own code reaches a memory of Bridge.
- Each call checks the slot, the access, the grant, the field and the row, with about 10 loads of the private memory.
- A walk of a column checks the same slot, the same table and the same grant for each row.
- `acc_copy_from_shared` copies only from the arena of the module. So a module cannot copy a column of Bridge in one call.
- A loop over the own memory of a module can use SIMD, about 3 times faster. A loop of `BRIDGE_GET` gets no gain, since each access is a call.

## 2. What is written

```text
readme.md, *Background*
  "A loop through BRIDGE_GET and BRIDGE_SET gets no gain, because each access is a call."
docs/intern/bridge_wasm.wat.md, *resolve*
  "For a table or a toggle, it traps unless the row is below the row count. Then it returns the column base plus the row by the stride."
docs/extern/bridge_wasm_span.h.md
  "The row count of each table is in the table directory of the shared memory, which Bridge writes once at each barrier."
Bridge, docs/decisions/access_checks.md, *The cost*
  "Span walks are the fast path. A hot loop walks a column through its spans, and a walk skips the check of each access."
```

## 3. References

| Reference | How it reads a column |
| --- | --- |
| Unity Entities, `IJobChunk`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/iterating-data-ijobchunk.html | A job gets a `NativeArray` of a component for each chunk. The safety system checks the access once for the chunk, then the job indexes the array. |
| flecs, the iterator of a query: https://www.flecs.dev/flecs/md_docs_2Queries.html | `ecs_field` gives a pointer to the column of the table that the iterator is at. A system walks the rows of that column with no call. |
| Bevy, `Query`: https://docs.rs/bevy/latest/bevy/ecs/system/struct.Query.html | The schedule checks the access of a system once. The iteration then reads each column of a table as a slice. |
| The canonical ABI of the WebAssembly component model: https://github.com/WebAssembly/component-model/blob/main/design/mvp/CanonicalABI.md | A list crosses the boundary of a component as a copy into the memory of the callee, checked once for its bounds. The callee never holds an address of the caller. |

What the references teach:

- Each engine checks a column once, for a table or a chunk, and then gives plain access to its cells.
- The engines of native code give a pointer. A sandbox cannot give a pointer to its guest, so it copies a checked range into the memory of the guest.

## 4. The options

| Option | Pros | Cons |
| --- | --- | --- |
| A. The current state: `BRIDGE_GET` and `BRIDGE_SET` for each cell | No new API. | A call and the full checks for each cell. |
| B. Inline the accessors into the module after the merge | No call. | The check at load cannot tell an inlined accessor from a module that reaches a memory of Bridge. The sandbox falls. |
| C. A span handle: an accessor checks a span once, and writes a record into the private memory. An accessor of a cell then reads through the record, with one compare. | Fewer checks for each cell. | Still a call for each cell, about 40% of the gap. A record that the backend must keep valid across a barrier. |
| D. A copy of a column span: an accessor checks the span once. Then it copies the cells between the shared memory and the own memory. | One call and one check for each span. The module then reads and writes its own memory with plain loads, also with SIMD. | A copy of each cell that the module reads, and a second copy of each cell that it writes. The module holds a buffer for the span. |

## 5. Overlap

- `$resolve` already has the checks of a cell of a table. They are the slot, the access, the grant, the field, the table, the column and the row.
  The copy keeps each of them, and checks the row range in place of the row.
- `acc_list_copy` already copies the items of a list out with one check. The copy of a column does the same for the rows of a span.
- `acc_copy_from_shared` and `acc_copy_to_shared` copy the arena of the module. They do not reach a column, so the copy of a column answers another question.
- `bridge_get_span` of `docs/extern/bridge_wasm_span.h.md` gives the tables of a query. A span of the copy is a range of rows of one of these tables.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | No: a call and the checks for each cell | Yes | Partly: a call for each cell | Yes: one call and one check for each span |
| Scalable | Yes | Yes | Yes | Yes: the cost grows with the rows that the module copies |
| Future-proof | Yes | No: the sandbox falls | No: a record that each barrier can make stale | Yes: no state lives past the call |
| Modular | Yes | No | Yes | Yes |
| Composable | Yes | No: a module can reach the cells of another | Yes | Yes |
| Extensible | Yes | Yes | Yes | Yes |
| Minimal | Yes | Yes | No: a record and its accessors | Yes: 2 accessors |
| Explicit | Yes | No | Partly: a record with an implied life | Yes: each copy states its range |
| Portable | Yes | Yes | Yes | Yes: BB-Native can give the same macros |
| Deterministic | Yes | No | Yes | Yes |
| Control | Yes | No | Yes | Yes: the module picks the rows and the buffer |

## 7. Tailor

Option D is the base. Each choice names the need it serves.

| Choice | Need |
| --- | --- |
| 2 accessors: `acc_column_get` copies a span out, and `acc_column_set` copies it in. | Minimal |
| The span is a `bridge_wasm_column_t` in the own memory. It holds a slot, a table, a first row, a count of rows, a field and its width. | Explicit |
| The full stride goes in one bulk copy. A narrower field goes cell by cell, packed on the side of the module. | Fast |
| The backend keeps no state for a span. | Future-proof, Minimal |
| A copy in writes each cell of its span, so the module copies in only the rows that it means to write. | Explicit |
| The macros take the type and the field, as `BRIDGE_GET` does. They pick the offset, the width and the type of the buffer. | Explicit |

### What is checked once

Each copy checks the whole span before it moves a byte: `docs/extern/bridge_wasm.h.md`, *A copy of a column*, lists each check.
The checks are those of one `BRIDGE_GET` or `BRIDGE_SET`, for the whole row range at once. One more check bounds the buffer of the module.
So each cell of a span passes the checks that an access of that one cell passes.

### The bounds and the life of a span

- A span holds the rows from `first` to `first + count`, in one table. Its bytes are the field from `field` to `field + width` of each cell.
- Bridge moves, adds and removes rows only at a barrier. A call of a system runs between 2 barriers.
- Thus the rows of a span do not change in the call. A module can copy a span out, change the values, and copy them in.
- A span is not valid after the call, since the next barrier can move each row. The next call copies again.
- A `BRIDGE_SET` of a cell between the copy out and the copy in of its span is lost.
- A split system copies in only the rows of its slice, as it writes only those with `BRIDGE_SET`: `docs/extern/bridge_wasm_slice.h.md`.

### The fault of `$resolve`

`$resolve` added the field and the width in 32 bits. A field near 2^32 wrapped the sum, and passed the check of the stride.
The address then fell up to 8 bytes before the cell, and before the column for row 0. So a module could read or write bytes of the shared memory outside its cells.
BB-Native adds them in 64 bits. `$resolve` now does the same, as the copy does.

## 8. Conclusion

Option D, with the choices of *7. Tailor*.
BB-Native needs the same 5 macros to keep one source for each backend: `docs/extern/bridge_module.h.md`, *Forms that differ from BB-Native*.

An A/B in Bridge-Unreal on 2026-12-21 moved 1,000 actors for 300 steps, in 5 rounds that ran the two arms in turn.
The update fell from 63.10 us with `BRIDGE_GET` and `BRIDGE_SET` to 45.50 us with the copy, the medians of the rounds.

| Round | A: `BRIDGE_GET` and `BRIDGE_SET`, us | B: the copy, us | A: frame, us | B: frame, us |
| --- | --- | --- | --- | --- |
| 1 | 42.00 | 46.50 | 671.15 | 1180.25 |
| 2 | 57.50 | 38.25 | 1046.05 | 925.90 |
| 3 | 63.10 | 45.50 | 1108.70 | 1182.65 |
| 4 | 65.05 | 45.65 | 1129.45 | 1173.65 |
| 5 | 63.45 | 36.10 | 1076.45 | 911.15 |

The copy was faster in 4 of the 5 rounds, by 19.25 us at the median of the pairs.
In round 1, A was faster by 4.50 us. The likely cause is the state of the machine, and not the arm.
The frame of A in that round was about 40% shorter than in the other rounds. Most of the frame is the work of Unreal, the same in both arms.

| Option | The condition that brings it back |
| --- | --- |
| A | None: `BRIDGE_GET` and `BRIDGE_SET` stay for one cell, and a walk uses the copy. |
| B | A check at load that proves the bounds of inlined code. |
| C | A module that reads a few cells of a large span, where the copy of the span costs more than the calls. |

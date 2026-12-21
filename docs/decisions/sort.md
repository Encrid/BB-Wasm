# The sort helper

The question: how does a module walk the rows of a query in an order of its own?
State: decided on 2026-12-10, by `docs/contributing/needs.md`: *8. Conclusion*. Built in v0.14.0. Recorded on 2026-12-21.

## 0. Where it sits

A system walks the rows of its query table by table, in the order of its spans.
That order changes as tables come and go, since Bridge removes a matched table by a swap with the last one.
A module that draws, ranks or sends its rows in an order of its own has no help for it.

Any module that needs an order meets this: a list of scores, a draw order, the order of a send by id.
A solution sorts the rows of a query in the scratch arena of the module, when the module asks, and gives the ids in order.
BB-Native makes the same choice, and both give the same order: `docs/decisions/sort.md` of BB-Native.

## 1. The problem

- The order of the spans is the order of the matched tables, not of a value.
- An order kept in the storage of Bridge costs each barrier and each write, also for the modules that need no order.
- A sort needs memory for its records, and a module has only its own memory.
- The order must be the same on each run and on each backend. Else a game that sends its rows in order breaks between BB-Native and BB-Wasm.
- A key of a field reads through the same checks as a read of the field.

## 2. What is written

```text
docs/extern/bridge_wasm_sort.h.md, *A sort*
  "The order puts the smaller key first. A tie goes to the smaller id."
  "It does not hang on the order of the tables or of the rows, or on the backend."
docs/extern/bridge_wasm_sort_key.h.md, *The scratch arena*
  "A sort takes 16 bytes for each row of the query, from the free scratch arena, aligned on 8."
Bridge, docs/extern/bridge_abi.h.md, *bridge_term_t*
  "A system walks the rows of tables, or the entries of one sparse set."
```

## 3. References

The research reports of `D:/Work/m42/research` hold these references, row Q5, read on 2026-12-10.

| Reference | What it does |
| --- | --- |
| Unity Entities, `SetSharedComponentFilter`: https://docs.unity3d.com/Packages/com.unity.entities@1.3/manual/systems-entityquery-filters.html | Groups by the value of up to 2 shared components, and a chunk is the unit of a group. No API sorts the results of a query. |
| flecs, `order_by` and `group_by`: https://github.com/SanderMertens/flecs/blob/master/docs/Queries.md | `order_by` sorts the tables by a component and a compare function, then merges them into slices, and sorts again on a change. `group_by` gives each table a group id, with hooks when a group comes and goes. `cascade` groups by depth, and `ParentDepth` gives breadth first. |
| Bevy, `QueryIter::sort`: https://github.com/bevyengine/bevy/blob/main/crates/bevy_ecs/src/query/iter.rs | `sort`, `sort_unstable`, `sort_by`, `sort_by_key` and their unstable forms, over the iterator of a query. No group and no order kept in storage. |
| EnTT, `registry.sort`: https://github.com/skypjack/entt/blob/master/docs/md/entity.md | Sorts a pool in place by a compare function. `sort<To, From>` orders one pool as another. A group has its own sort. An owned pool cannot be sorted. Grouping means the groups. |
| Unreal Mass, archetype groups: https://dev.epicgames.com/documentation/en-us/unreal-engine/API/Runtime/MassEntity/FMassEntityQuery | `FArchetypeGroupType`, `BatchGroupEntities` and `GroupBy` order the archetypes. `SetChunkFilter` skips chunks, for example by LOD. No sort by entity. `FEntityBuilder` does not group. |
| Bridge, the spans | No sort. A matched table is removed by a swap, so the order of the spans changes as tables come and go. |

What the references teach:

- Bevy sorts on demand, over one walk, and keeps no order in storage. The cost falls only on the system that sorts.
- flecs and EnTT keep an order in storage. That costs each change, and EnTT then refuses to sort an owned pool.
- Unity and Mass group by value, which splits the storage by that value.
- No reference gives the same order on two backends. Bridge needs it, since a module can run on either.

## 4. The options

| Option | Pros | Cons | In the end |
| --- | --- | --- | --- |
| A. The current state: no sort | Nothing to build. | Each module that needs an order writes its own sort, with its own ties. | Each module sorts as it can, and two backends can give two orders. |
| B. An order kept by Bridge, as `order_by` of flecs or `registry.sort` of EnTT | The walk itself is in order. | A cost at each barrier or write, for each module. A change of Bridge and of its ABI. | Each world pays for an order, also with no module that needs one. |
| C. Groups by value, as Unity and Mass | A walk by group skips the others. | Tables split by value, which Bridge chose against. Many small tables. | Storage splits by each grouped value. |
| D. A helper of the backend that sorts the rows of a query in the scratch arena, as Bevy | No change of Bridge. The cost falls only on the call that sorts. The same order on both backends. | A sort at each call that needs it. The list is good only for that call. | A module sorts when it needs, and the order is the same everywhere. |

## 5. Overlap

- The scratch arena already gives each call memory that the call gives back. The sort takes its records there.
- The reads of `BRIDGE_GET` and `BRIDGE_GET_ID` already read a field of a row with their traps. The key reads the same way.
- The walk of `BRIDGE_GET` already finds each row of the spans of a query. The sort collects the same rows.
- BB-Native makes the same helper, with the same keys and the same order.

## 6. The needs

| Need | A | B | C | D |
| --- | --- | --- | --- | --- |
| Fast | Partly: each module sorts its own way | No: a cost at each barrier | No: many small tables | Yes: a heap sort, only when asked |
| Scalable | Yes | No: grows with each module and each write | No | Yes: grows with the rows sorted |
| Future-proof | No | Partly | No | Yes: no ABI change |
| Modular | Yes | No: a change of Bridge | No | Yes: in the backend alone |
| Composable | Yes | Yes | Yes | Yes |
| Extensible | Yes | Partly: one order for each table | No | Yes: a key or a function of the module |
| Minimal | Yes | No | No | Yes: 16 bytes for each row, for one call |
| Explicit | No: ties as each module does | Yes | Yes | Yes: a tie goes to the smaller id |
| Portable | No: two backends, two orders | Yes | Yes | Yes: the same order on each backend |
| Deterministic | No | Yes | Yes | Yes: a total order, by key then id |
| Control | Yes | No | No | Yes: the size of `scratch` of the module |

## 7. Tailor

Option D is the base, and each choice names its need.

| Choice | Need |
| --- | --- |
| `BRIDGE_SORT(query, T, field, slot)` sorts by a scalar field. `BRIDGE_SORT_BY(query, compare)` sorts by a function of the module. | Extensible |
| A record is 16 bytes: a key of 64 bits whose unsigned order is the order of the values, then the id. | Minimal, Portable |
| Floats follow the total order of IEEE 754, and a `char` sorts as signed on each target. | Deterministic, Portable |
| A tie goes to the smaller id, so the order is total and stable for the ids. | Deterministic, Explicit |
| A heap sort in place, with no memory past the records. | Minimal, Fast |
| The records come from the free scratch arena. A scratch too small traps in `bridge_take_scratch`, and Bridge fails the call. | Control, Explicit |
| `BRIDGE_SORTED_ID` traps on an index past the count, and on a list that the scratch arena does not hold. | Explicit |
| The key reads as `BRIDGE_GET` and `BRIDGE_GET_ID` do, so their traps hold. | Explicit |

The cases are `BRIDGE_SORT-each-key-sorted-and-ties-by-id` and the other cases of `BRIDGE_SORT` and `BRIDGE_SORTED_ID` in `tests/cases/wasm.toml`. They give the same bytes as the twin cases of BB-Native.

## 8. Conclusion

Option D, with the choices of *7. Tailor*. Built by PR #88 of v0.14.0.

| Option | The condition that brings it back |
| --- | --- |
| A | Never: D gives each module one sort with one order. |
| B | A profile where many systems sort the same rows in each round, so that a kept order costs less. |
| C | Tables split by value, which Bridge chose against. |

The verdicts on the other parts of the references:

- Groups by the value of a shared component, as Unity: Out, by Fast and Minimal. It needs tables split by value, which Bridge chose against.
- No API of Unity sorts the results of a query: Out. The helper sorts them.
- `order_by` of flecs, an order kept in storage and sorted again on a change: Out, by Scalable. It costs each change, also for a module that does not read in order.
- `group_by` of flecs, a group id for each table: Out, as groups by value.
- `cascade` and `ParentDepth` of flecs, an order by depth: Out, by Minimal. A module stores a depth in a field, and sorts by it.
- The sorts of Bevy over the iterator of a query: In. The helper is the same model: collect the rows, sort them, and give the ids.
- Bevy keeps no group and no order in storage: In. The helper keeps no order past its call.
- `registry.sort` of EnTT, a pool sorted in place: Out, by Modular. Bridge owns the rows, and a module cannot move them.
- `sort<To, From>` of EnTT, one pool in the order of another: Out, by Modular, as the sort in place.
- The sort of a group of EnTT, and an owned pool that cannot be sorted: Out. Bridge has no group.
- Grouping means the groups of EnTT: Out, as groups by value.
- The archetype groups of Mass that order the archetypes: Out, as groups by value.
- `SetChunkFilter` of Mass, which skips chunks: Out, by Minimal. A module skips a table or a row in its walk.
- Mass has no sort by entity: Out. The helper sorts by entity.
- `FEntityBuilder` of Mass does not group: Out. That is a limit of a builder, and Bridge has no group.
- Bridge had no sort, the old state: Out. The helper sorts.
- The order of the spans changes as tables come and go: In, as it stays. A module that needs an order sorts. The spans keep their order of tables, by Fast.

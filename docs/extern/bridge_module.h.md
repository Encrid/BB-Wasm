# include/bridge_module.h

A module includes this header to use the module API of Bridge.
BB-Native has a header with the same name and the same macros. Thus one module source builds for each backend.
The include path picks the backend. This header pulls in `include/bridge_wasm.h` and maps each macro onto its imports and accessors.
`BRIDGE_MODULE_WASM` is defined, so a module can test which backend it builds for.

## The module and its exports

| Macro | Meaning |
| --- | --- |
| `BRIDGE_MODULE` | Is written one time at file scope in one source of the module. Here it only checks that a pointer has 4 bytes. |
| `BRIDGE_FUNC(name)` | Starts the definition of the export `name`, a function `int name(void)` that Bridge calls. |

`BRIDGE_DECLARE`, `BRIDGE_COMPONENT`, `BRIDGE_DECLARE_TAG`, their forms `_NO_COPY` and `_AS`, `BRIDGE_ADD_SYSTEM`, `BRIDGE_ADD_SYSTEM_AS`, `BRIDGE_OBSERVER`, `BRIDGE_ATTACH`, `BRIDGE_GET`, `BRIDGE_SET`, `BRIDGE_GET_ID`, `BRIDGE_SET_ID` and `BRIDGE_LOG` are part of the API too.
`BRIDGE_COLUMN`, `BRIDGE_COLUMN_GET`, `BRIDGE_COLUMN_SET`, `BRIDGE_CELLS_GET` and `BRIDGE_CELLS_SET` are part of it too, and BB-Native gives them as well: `docs/extern/bridge_wasm.h.md`, *A copy of a column*.
`docs/extern/bridge_wasm.h.md` and `docs/extern/bridge_wasm_log.h.md` give them.
`BRIDGE_STATE`, `BRIDGE_PUT_SLOTS`, `BRIDGE_TEXT_BYTES` and `BRIDGE_AT` are part of the API too: `docs/extern/bridge_wasm_scratch.h.md` and `docs/extern/bridge_wasm.h.md`.

## Spans and triggers

| Macro | Result |
| --- | --- |
| `BRIDGE_SPANS(query)` | The number of spans of a query. |
| `BRIDGE_SPAN_TABLE(query, i)` | The table of the span `i` of a query. |
| `BRIDGE_LISTED(query, i)` | The id at `i` that the barrier listed for a system with a target term: `docs/extern/bridge_wasm_refs.h.md`. |
| `BRIDGE_ROWS(table)` | The number of rows of a table. |
| `BRIDGE_SLICE_FIRST(rows)` | The first row of the slice of the call, for a table of `rows` rows: `docs/extern/bridge_wasm_slice.h.md`. |
| `BRIDGE_SLICE_END(rows)` | The row past the last row of the slice of the call, for a table of `rows` rows. |
| `BRIDGE_TRIGGERS(observer)` | The number of triggers of an observer. |
| `BRIDGE_TRIGGER_ID(observer, i)` | The id of the trigger `i`. |
| `BRIDGE_TRIGGER_EVENTS(observer, i)` | The events of the trigger `i`. |
| `BRIDGE_SORT(query, T, field, slot)` | Sorts the rows of a query by a field of a scalar type, and gives a `bridge_sorted_t`. |
| `BRIDGE_SORT_BY(query, compare)` | Sorts the rows of a query by a function of the module. |
| `BRIDGE_SORTED_ID(sorted, i)` | The id at `i` of a sorted list. |

The sort and its order are in `docs/extern/bridge_wasm_sort.h.md`.

## The own state of a split system

A system of `BRIDGE_RUN_SPLIT` runs slice 0 on the instance of the module, and each other slice on a worker: `docs/extern/bridge_wasm_slice.h.md`.
Keep these rules for the own memory of the module:

- Each worker starts as a copy of the own state of the module after `init`, and again after each `reload`.
- A write to the own memory after `init` is not copied, so a worker does not read it. Keep such state in the world: https://github.com/Encrid/Bridge/blob/v0.18.1/docs/extern/bridge_abi.h.md#the-state-of-a-module.
- An image of the world holds no own memory of a module. Thus state in the own memory breaks a rollback.
- The copy takes only the memories and the mutable globals that the module exports. A module of this SDK exports its memory, and its one mutable global is the stack pointer.
- The build of this SDK exports the stack pointer of each module. Then the backend puts it back after a call that traps.
- Another module can hold mutable globals but not export its stack pointer. After a trap, its stack stays lower, and that instance runs no more calls.
- A module can keep state in a memory or a mutable global that it does not export. Its workers then lack that state, and no line tells it.

## Entities

| Macro | Result |
| --- | --- |
| `BRIDGE_SPAWN()` | Makes an entity, and gives its id. |
| `BRIDGE_DESTROY(id)` | Destroys an entity. |
| `BRIDGE_TRIGGER_REMOVED(observer, i)` | Tells whether trigger `i` carries the values that it removed. |
| `BRIDGE_REMOVED_HAS(observer, i, terms, count, k)`, `BRIDGE_REMOVED_GET(T, observer, i, terms, count, k)` | Read the bit of term `k`, and its value as a `T`: `docs/extern/bridge_wasm_removed.h.md`. |
| `BRIDGE_ATTACH_ZEROED(id, slot)` | Attaches the zero value of a slot. A tag can only take this attach. |
| `BRIDGE_DETACH(id, slot)` | Detaches a component from an entity. |
| `BRIDGE_IS_ALIVE(id)` | True if the id is not 0 and names a live entity. |
| `BRIDGE_ENTITY(table, row)` | The id of a row. |
| `BRIDGE_LOCATION(id)` | The table in the high 32 bits and the row in the low 32 bits. All the bits are 1 for a dead id. |
| `BRIDGE_LOCATION_TABLE(at)` | The table of a location. |
| `BRIDGE_LOCATION_ROW(at)` | The row of a location. |

## Cells

| Macro | Result |
| --- | --- |
| `BRIDGE_HAS(slot, id)` | True if a live entity has the component, in each storage kind. A singleton answers the same for any id. |
| `BRIDGE_IS_ON(slot, table, row)` | True if the bit of a toggle is set. |
| `BRIDGE_NEXT_ON(slot, table, row)` | The next row on from `row`, or the row count: `docs/extern/bridge_wasm_toggle.h.md`, *A walk of a toggle*. |
| `BRIDGE_SET_TOGGLE(slot, table, row, on)` | Sets or clears the bit of a toggle. |

## Settings, descriptions and arenas

| Macro | Result |
| --- | --- |
| `BRIDGE_COPY_GIVEN(copy)` | Copies the settings given before init into the room of a `bridge_given_copy_t`. |
| `BRIDGE_FIND_GIVEN(copy, key)` | Finds a setting by its key, and gives null if no setting has it. `key` is a string literal. |
| `BRIDGE_GIVEN_AT(copy, at)` | The bytes of the copy at an offset of the settings, for example the bytes of a text. |
| `BRIDGE_COPY_DESCRIPTION(ask)` | Asks for a type by its name or index. It fills the room of a `bridge_ask_t`, and gives the size. |
| `BRIDGE_DESCRIBED_AT(ask, at)` | The bytes of the copy at an offset of the description. |
| `BRIDGE_FIND(name)`, `BRIDGE_FIND_INDEX(index)` | Find a slot: `docs/extern/bridge_wasm_describe.h.md`, *A slot by its name*. |
| `BRIDGE_QUEUED(to, room)` | Copies the queue of the module: `docs/extern/bridge_wasm_describe.h.md`, *The queue of the module*. |
| `BRIDGE_HAS_ROOM(bytes)` | Tells if `changes_left` of the header is at least `bytes`: the room that the queue of the changes has left. |
| `BRIDGE_HOLDERS(ask)` | Copies the holders of a target: `docs/extern/bridge_wasm_refs.h.md`, *The holders of a target*. |
| `BRIDGE_CLONE(from, to, count)` | Clones entities: `docs/extern/bridge_wasm_refs.h.md`, *A clone*. |
| `BRIDGE_LIST_PUT(list, from, count)`, `BRIDGE_TEXT_PUT(text, bytes, len)` | Set the head of a list or a string in a value to items in the scratch arena: `docs/extern/bridge_wasm_items.h.md`. |
| `BRIDGE_RESIZE(T, list, slot, id, room)` | Asks for another room of a list: `docs/extern/bridge_wasm_items.h.md`, *Another room*. |
| `BRIDGE_LIST_COUNT(T, list, slot, a, b)`, `BRIDGE_LIST_ROOM(T, list, slot, a, b)` | Call `acc_list_count` and `acc_list_room`. |
| `BRIDGE_LIST_GET(T, list, slot, a, b, i)`, `BRIDGE_LIST_SET(T, list, slot, a, b, i, value)` | Read or write item `i` of a list field: `docs/extern/bridge_wasm_list.h.md`. An item is a value, a struct too. |
| `BRIDGE_LIST_ITEM(T, list, slot, i)` | Builds the `bridge_wasm_item_t` of the macros above. |
| `BRIDGE_TEXT_COPY(T, text, slot, a, b, to, room)` | Calls `bridge_text_copy`. |
| `BRIDGE_SEND(slot, value)`, `BRIDGE_SEND_ZEROED(slot)` | Call `bridge_send_sized`, or `send` with `BRIDGE_ZEROED`: `docs/extern/bridge_wasm_message.h.md`. |
| `BRIDGE_MESSAGES(observer)`, `BRIDGE_MESSAGE_GET(T, observer, i)` | Read the count of the messages of an observer, and value `i` as a `T`, through `bridge_get_message`. |
| `BRIDGE_ALLOC(len)` | Takes bytes of the persistent arena, and gives their offset. |
| `BRIDGE_COPY_TO_SHARED(at, from, len)` | Copies bytes of the module to the shared memory. |
| `BRIDGE_COPY_FROM_SHARED(to, at, len)` | Copies bytes of the shared memory to the module. |

`docs/extern/bridge_wasm_given.h.md` and `docs/extern/bridge_wasm_describe.h.md` give the two copies.

## The names and the twin modules

Each name of the module API is a macro in upper case, with the names of BB-Wasm. Thus one source builds for both backends.
A function of a module must not take a name of the accessors or of the SDK, such as `acc_has`.

The twin modules of `tests/modules` that BB-Native also holds, with `twin.h`, are the same bytes in both repositories, with the same claims on their logs.
A change of one of these files goes into both repositories.

| Not used | Why | The condition that brings it back |
| --- | --- | --- |
| One header in Bridge | Bridge would know how each backend calls a module. | A third backend comes, and the two headers drift in spite of the twin modules. |
| A context in each macro | Each function of a module would hand the context on. | A module of BB-Native calls Bridge from a thread of its own, where no export set the API table of BB-Native. |

## Forms that differ from BB-Native

The two headers have the same macros, with the same parameters. These forms differ, and each difference has a cause:

- A module of BB-Wasm imports the two memories, `shared` and `private`. A module of BB-Native reads them through two pointers of its table. A form for this is part of the backend.
- `BRIDGE_LIST_ITEM` builds a `bridge_wasm_item_t` for the macros of the lists, since a wasm module cannot hold the address of a cell. BB-Native builds an address with `BRIDGE_NATIVE_ITEM`. Each one is a part of the macros of its own header, and no module calls it.
- BB-Wasm defines the macros of the declarations, the systems and the cells in `include/bridge_wasm.h`, which this header includes. BB-Native defines them in its `include/bridge_module.h`.

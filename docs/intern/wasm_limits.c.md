# src/wasm_limits.c

This file sets the limits of an instance: its work, its time, its memories and its reference tables.

## The limits

`instance_set_work_limit` keeps the fuel of the next call. `wasm_take_fuel` gives it to the store when the call starts.
The contract says so: "The work that the next invocation can do", in the row `instance_set_work_limit` of the document of `bridge_backend.h` of Bridge.
Thus a limit that a host entry sets for a call inside a call leaves the fuel of the call around it.

`instance_set_timeout` keeps the nanoseconds of the next call.
`instance_set_memory_limit` and `instance_set_element_limit` keep their bound in the instance, then call `wasm_set_limits`.
`wasm_set_limits` gives all the bounds of the instance to its store at once, since wasmtime takes them only together.

| Bound of the store | Value |
| --- | --- |
| The bytes of each memory | `memory_limit`, or no bound. |
| The elements of each table | `element_limit`, or no bound. |
| The instances | The bound of wasmtime, 10000: `wasmtime/store.h` of wasmtime 48.0.5, line 96, "This value defaults to 10,000.". The backend makes each instance of the store itself. |
| The tables | `WASM_OWN`: 1. |
| The memories | The lent memories, and `WASM_OWN`. |

wasmtime takes the bound of the bytes and the bound of the elements for each memory and each table, and not for their sum.
Its header `wasmtime/store.h` of wasmtime 48.0.5 says so at line 91: "the maximum number of elements in a table".
Thus one own memory and one own table make `memory_limit` and `element_limit` bounds of the whole module.

`wasmtime_store_limiter` takes each bound as an `int64_t`, and a negative value is no bound.
A limit of 2^63 or more becomes negative there. No memory and no table is that large, so no bound gives the same result.
The load rule gives some modules such a memory limit.

The bound of the memories also counts the lent memories, since wasmtime counts each memory that an instance of the store defines.
The source is `bump_resource_counts` in the file `crates/wasmtime/src/runtime/store.rs` of wasmtime 48.0.5.
Each lent memory comes from a holder, which is an instance in the store of the module: `docs/intern/wasm_holder.c.md`.
Thus a module has one own memory beside the lent ones, and a second own memory or table fails its instantiation.

## The cuts

6 defines of `src/wasm_inside.h` cut the limits of a store or of a call. Each works as `docs/intern/wasm_stack.c.md`, *The cuts*, states.
A row of the load rule, `tests/rules/load_rules.c`, names a cut of the store as its false. `tests/rules/limits_rule.c` loads modules with the cut of the meter or of the timeout in the false of its row:

| Define | Cut |
| --- | --- |
| `WASM_CUT_MEMORY_LIMIT` | The store keeps the default size of a memory, and not `memory_limit`. |
| `WASM_CUT_OWN_MEMORIES` | The store keeps the default count of memories. |
| `WASM_CUT_OWN_TABLES` | The store keeps the default count of tables. |
| `WASM_CUT_METER` | A work limit below the whole fuel is dropped, so a spinning system runs to its end. |
| `WASM_CUT_TIMEOUT` | A timeout is dropped, so the next call has no deadline. |
| `WASM_CUT_WORK_NOW` | The fuel of the store is also set at once, as the backend did before. The nest rule of `tests/cases/rules_nest.toml` fails for it, by its claim: a call runs out of the work it had left. |
## Functions

| Function | Result |
| --- | --- |
| `instance_set_work_limit` | Keeps the fuel that the next metered call may spend. |
| `instance_set_timeout` | Keeps the nanoseconds that the next call may run. |
| `instance_set_memory_limit` | Keeps the bound of the bytes of a memory, and gives it to the store. |
| `instance_set_element_limit` | Keeps the bound of the elements of a table, and gives it to the store. |
| `wasm_set_limits` | Gives the bounds of the instance to its store. |

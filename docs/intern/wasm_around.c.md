# src/wasm_around.c

This file starts and ends a call, and keeps the chain of the running calls of the backend.
A host entry can call an export of the same instance, or of another instance, while the call around it waits.
The limits of the call around it bound all the work inside it.

## The rule of the limits

The call around a call is the latest running call of the same backend on the same thread.
A call ends at the nearer of its own timeout and the end of the call around it.
A call with no timeout keeps the end of the call around it, so its deadline is never `WASM_FAR` inside a timed call.
The work of a call is the smaller of its own limit, or `WASM_FUEL`, and the fuel that the call around it has left.
The call around it pays for the fuel that the call spends: `docs/intern/wasm_fuel.c.md`.
When a call returns, the call around it has its watch, its epoch deadline and its fuel again.

## The start of a call

`wasm_arm` takes the timeout that `instance_set_timeout` kept, and clears it.
`link_call` finds the call around it, sets the end of the call, and puts the call first on the chain, under the lock.
A call with an end, of an interruptible module, gets a number.
`watch` then gives the watch of the watchdog to the call with the nearest end on the chain, of any thread.
The watchdog adds 1 tick to the engine of the watched call at its end.

Then `wasm_arm` gives the call its fuel, and sets its epoch deadline by its end.
For an outer call, it does so with 1 call of `wasmtime_context_set_epoch_deadline`, and reads no time: `docs/intern/wasm_engine.c.md`.

## The end of a call

`unlink_call` takes the call off the chain, under the lock, and `watch` again gives the watch to the call with the nearest end.
With no timed call on the chain, the watchdog is idle.
Thus a call of another thread keeps its watch while calls of this thread start and end.

`wasm_disarm` then gives the fuel back.
It sets the epoch deadline of the instance by the end of the nearest call around it on the same instance.
Thus an inner call that the watchdog stopped does not stop the call around it before its own end.
A tick for a call of another instance or another thread does not stop the call either: `wasm_on_epoch` in `docs/intern/wasm_fuel.c.md`.

## The cuts

These cuts take the time parts of the rule, in a test build only, through `tests/cuts/wasm_around_cut_<cut>.c`.
The nest rule of `tests/cases/rules_nest.toml` fails by its claim with each of them.

| Cut | Build | What it takes |
| --- | --- | --- |
| `WASM_CUT_NO_TIME_BACK` | `bridge_wasm_cut_time` | The epoch deadline of the call around it, after a call. |
| `WASM_CUT_NO_WATCH_BACK` | `bridge_wasm_cut_watch` | The watch of the call around it: the watchdog is idle after each watched call. |
| `WASM_CUT_NO_TIME_MIN` | `bridge_wasm_cut_time_min` | The end of the call around it: a call has its own timeout only. |
| `WASM_CUT_OWN_THREAD` | `bridge_wasm_cut_thread` | The calls of other threads: `watch` reads only the calls of this thread. |

## Functions

| Function | Result |
| --- | --- |
| `watch` | Gives the watch to the timed call with the nearest end on the chain. |
| `link_call` | Sets the end of a call, and puts it on the chain. |
| `unlink_call` | Takes a call off the chain. |
| `wasm_arm` | Starts a call, under the limits of the call around it. |
| `wasm_disarm` | Ends a call, and gives the call around it its limits again. |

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
`link` finds the call around it, sets the end of the call, and puts the call first on the chain, under the lock.
A call with an end, of an interruptible module, gets a number and the watch of the watchdog.
The watchdog adds 1 tick to the engine of the watched call at its end.
Then `wasm_arm` gives the call its fuel, and sets its epoch deadline by its end.

## The end of a call

`unlink` takes the call off the chain, under the lock.
If the watchdog still watches the call, the watch moves to the nearest call around it with a number.
With no such call, the watchdog is idle.
A call of another thread that started later keeps the watch.
`wasm_disarm` then gives the fuel back, and sets the epoch deadline of the call around it by the end of that call.
Thus an inner call that the watchdog stopped does not stop the call around it before its own end.

## The cuts

These cuts take the time parts of the rule, in a test build only, through `tests/cuts/wasm_around_cut_<cut>.c`.
The nest rule of `tests/cases/rules_nest.toml` fails by its claim with each of them.

| Cut | Build | What it takes |
| --- | --- | --- |
| `WASM_CUT_NO_TIME_BACK` | `bridge_wasm_cut_time` | The epoch deadline of the call around it, after a call. |
| `WASM_CUT_NO_WATCH_BACK` | `bridge_wasm_cut_watch` | The watch of the call around it: the watchdog is idle after each watched call. |
| `WASM_CUT_NO_TIME_MIN` | `bridge_wasm_cut_time_min` | The end of the call around it: a call has its own timeout only. |

## Functions

| Function | Result |
| --- | --- |
| `around` | Finds the latest running call of a thread on the chain. |
| `link` | Sets the end of a call, gives it the watch if it is timed, and puts it on the chain. |
| `unlink` | Takes a call off the chain, and moves the watch back to the call around it. |
| `wasm_arm` | Starts a call, under the limits of the call around it. |
| `wasm_disarm` | Ends a call, and gives the call around it its limits again. |

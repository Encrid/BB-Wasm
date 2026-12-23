# src/wasm_around.c

This file starts and ends a call, and keeps the chain of the running calls of the backend.
A host entry can call an export of the same instance, or of another instance, while the call around it waits.
The limits of the calls around it bound all the work inside it.

## The rule of the limits

The call around a call is the latest running call of the same backend on the same thread.
A call ends at the nearer of its own timeout and the end of the call around it.
A call with no timeout keeps the end of the call around it, so its deadline is never `WASM_FAR` inside a timed call.
The work of a call is the smaller of its own limit, or `WASM_FUEL`, and the fuel that its payer has left.

The payer pays for the fuel that the call spends: `docs/intern/wasm_fuel.c.md`.
When a call returns, the payer has its fuel less what the call spent.
The latest call around it on its instance has its epoch deadline again.

## The start of a call

`wasm_arm` takes the timeout that `instance_set_timeout` kept, and clears it.
`link_call` finds the call around it, sets the end of the call, and puts the call first on the chain, under the lock.
A call with an end, of an interruptible module, is timed.

Under the same lock, `wasm_arm_deadline` sets the epoch deadline by the end: `docs/intern/wasm_fuel.c.md`.
The watchdog ticks under that lock too, so no tick comes between the start of the call and its deadline.
Then `wasm_pick_watch` gives the watch to the timed call with the nearest end, of any thread: `docs/intern/wasm_watch.c.md`.
`wasm_arm` wakes the watchdog for a timed call, and gives the call its fuel.

## The end of a call

`unlink_call` takes the call off the chain, under the lock, and `wasm_pick_watch` gives the watch again.
With no timed call on the chain, the watchdog is idle.
A call of another thread can lose the watch to a call with a nearer end, and gets it back when that call ends.

`wasm_disarm` then gives the fuel back.
It sets the epoch deadline of the instance by the end of the latest outer call on that instance.
Thus an inner call that the watchdog stopped does not stop the call around it before its own end.
A tick for a call of another instance or another thread does not stop the call either: `wasm_on_epoch` in `docs/intern/wasm_fuel.c.md`.

## The cuts

These cuts take the time parts of the rule, in a test build only, through `tests/cuts/wasm_around_cut_<cut>.c`.
The nest rule of `tests/cases/rules_nest.toml` fails by its claim with each of them.

| Cut | Build | What it takes |
| --- | --- | --- |
| `WASM_CUT_NO_TIME_BACK` | `bridge_wasm_cut_time` | The epoch deadline of the call around it, after a call. |
| `WASM_CUT_NO_WATCH_BACK` | `bridge_wasm_cut_watch` | The watch after a call: the watchdog is idle after each call ends. |
| `WASM_CUT_NO_TIME_MIN` | `bridge_wasm_cut_time_min` | The end of the call around it: a call has its own timeout only. |

## Functions

| Function | Result |
| --- | --- |
| `link_call` | Sets the end and the epoch deadline of a call, puts it on the chain, and gives the watch. |
| `unlink_call` | Takes a call off the chain, and gives the watch. |
| `wasm_arm` | Starts a call, under the limits of the calls around it. |
| `wasm_disarm` | Ends a call, and gives the calls around it their limits again. |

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
`bound_call` finds the call around it, and sets the end of the call.
The end is the time now plus the timeout. A sum past 64 bits is `UINT64_MAX`, the last time of the clock, so a very long timeout never ends a call at once.

Each thread keeps its latest call in `latest`, a variable of the thread, and each call keeps the call before it in `outer`. Thus this step needs no lock.
The calls of a thread end in reverse order. A host that moves a running call to another thread, or changes fibers inside a host entry, breaks this rule and is not supported.

A call with an end, of an interruptible module, is timed.
`link_call` puts a timed call first on the chain of the backend, under the lock.
A call that is not timed takes no lock: no tick can stop it, so the watchdog does not need it on the chain. Thus threads that run systems with no timeout do not wait for each other.

Under the same lock, `wasm_arm_deadline` sets the epoch deadline by the end: `docs/intern/wasm_fuel.c.md`.
The watchdog ticks under that lock too, so no tick comes between the start of the call and its deadline.
Then `wasm_pick_watch` gives the watch to the timed call with the nearest end, of any thread: `docs/intern/wasm_watch.c.md`.
`link_call` then wakes the watchdog, and `wasm_arm` gives the call its fuel.

## The end of a call

`unlink_call` takes a timed call off the chain, under the lock, and `wasm_pick_watch` gives the watch again.
With no timed call on the chain, the watchdog is idle.
A call of another thread can lose the watch to a call with a nearer end, and gets it back when that call ends.

`wasm_disarm` then gives the fuel back.
It sets the epoch deadline of the instance by the end of the latest outer call on that instance.
Thus an inner call that the watchdog stopped does not stop the call around it before its own end.
A tick for a call of another instance or another thread does not stop the call either: `wasm_on_epoch` in `docs/intern/wasm_fuel.c.md`.

## The cuts

These cuts take the time parts of the rule, in a test build only, as `docs/intern/wasm_stack.c.md`, *The cuts*, states.
The nest rule of `tests/cases/rules_nest.toml` fails by its claim with each of the first 3.
Each other one is the false of a case of `tests/rules/around_rules.c`, in the cut build `wasm-around-rules-cut`.
That rule links this file alone, and starts and ends calls of 2 backends on 3 threads in a seeded order:

| Cut | What it takes |
| --- | --- |
| `WASM_CUT_NO_TIME_BACK` | The epoch deadline of the call around it, after a call. |
| `WASM_CUT_NO_WATCH_BACK` | The watch after a call: the watchdog is idle after each call ends. |
| `WASM_CUT_NO_TIME_MIN` | The end of the call around it: a call has its own timeout only. |
| `WASM_CUT_FIRST_OFF` | The search on the chain: the end of a call takes off each call that started after it. |
| `WASM_CUT_ANY_BACKEND` | The check of the backend: a call of another backend can be the call around it. |
| `WASM_CUT_END_WRAP` | The bound of the end of a call: a sum past 64 bits wraps to an end that is past. |
| `WASM_CUT_LOCK_ALL` | The path with no lock: each call goes on the chain, under the lock. |

## Functions

| Function | Result |
| --- | --- |
| `bound_call` | Finds the call around a call, sets its end, and makes it the latest call of the thread. |
| `link_call` | Sets the epoch deadline of a call. Puts a timed call on the chain, gives the watch, and wakes the watchdog. |
| `unlink_call` | Makes the call before it the latest call of the thread. Takes a timed call off the chain, gives the watch, and wakes the watchdog. |
| `wasm_arm` | Starts a call, under the limits of the calls around it. |
| `wasm_disarm` | Ends a call, and gives the calls around it their limits again. |

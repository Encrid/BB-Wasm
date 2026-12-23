# src/wasm_fuel.c

This file gives a call its fuel, takes it back when the call returns, and sets the epoch deadline by the end of a call.
It also decides at each tick of the watchdog if a store stops.

## The fuel

`wasm_take_fuel` takes the limit that `instance_set_work_limit` kept, and sets that back to `WASM_FUEL`.
For a call of a metered module, it finds the payer: the nearest call around it of a metered module.
A call of a module with no work limit between the two is skipped, since it spends no fuel that the backend can read.

It reads the fuel that the payer has left.
The call gets the smaller of the two, so it never spends more than the payer has.

`wasm_give_fuel` reads what the call has left, and so what it spent.
The payer then has its fuel at the start of the call, less what the call spent.
A call on another instance than its payer leaves its own store with the fuel of `WASM_FUEL`.
A call with no payer leaves the fuel of `WASM_FUEL`.
Thus a call that is no system, for example `shutdown`, never starts with the fuel that a system left.

A call of a module that is not metered has no payer, so it gives no fuel back. Thus it cannot undo what an inner call paid.

## The epoch deadline

`wasm_set_deadline` sets the deadline 1 tick ahead for a call with an end, else `WASM_FAR`.
If that end is past, it sets the deadline 0 ticks ahead, so the call stops at its next check.
It sets the deadline of 1 tick first and reads the time after, so it never loses a tick between the two.

`wasm_arm_deadline` sets the deadline at the start of a call, under the lock of the chain. It calls `wasm_set_deadline` for a call inside another call.
For an outer call, it sets the deadline with 1 call of `wasmtime_context_set_epoch_deadline`, and reads no time: `docs/intern/wasm_engine.c.md`.
Each sets `until` of the instance: the end of its latest call. With no end, the deadline is `WASM_FAR`, so the callback never runs.

## A tick

A tick of the watchdog is for the whole engine, so every timed store of that engine sees it.
`open_store` gives each store of an interruptible module the callback `wasm_on_epoch`.
The callback stops the call only if `until` of its instance is past. Else the store goes on to the next tick.

It stops the call with an error, not a trap, whose text is `wasm trap: interrupt`. `wasm_fail` takes the text after the last `wasm trap: `, so the message is the same as for a trap of the epoch.
`run` mends the stack after an error as after a trap: `docs/intern/wasm_stack.c.md`.
Thus a tick for a call of another thread, or of another instance, does not stop a call before its own end.

## The cuts

A test build of `tests/cuts/wasm_fuel_cut_<cut>.c` takes 1 work part of the rule.
The nest rule shows each such fault.

| Cut | Build | What it takes |
| --- | --- | --- |
| `WASM_CUT_NO_FUEL_BACK` | `bridge_wasm_cut_fuel` | The fuel of the call around it: each call ends with `WASM_FUEL`. |
| `WASM_CUT_NO_FUEL_MIN` | `bridge_wasm_cut_fuel_min` | The smaller work: a call has its own limit only. |
| `WASM_CUT_NO_CHARGE` | `bridge_wasm_cut_charge` | The pay: the call around it gets its fuel back whole. |
| `WASM_CUT_NO_PAYER` | `bridge_wasm_cut_payer` | The walk to the payer: only the call just around it can pay, if it is metered. |
| `WASM_CUT_ANY_EPOCH` | `bridge_wasm_cut_epoch` | The end in the callback: each tick stops each store that it reaches. |

## Functions

| Function | Result |
| --- | --- |
| `wasm_take_fuel` | Gives a call the smaller of its own limit and the fuel of its payer. |
| `wasm_give_fuel` | Gives the payer its fuel, less what the call spent. |
| `wasm_set_deadline` | Sets the epoch deadline of an instance by the end of its call. |
| `wasm_arm_deadline` | Sets the epoch deadline of a call at its start. |
| `wasm_on_epoch` | Stops a store at a tick only if its call is past its end. |

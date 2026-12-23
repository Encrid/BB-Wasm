# src/wasm_fuel.c

This file gives a call its fuel, takes it back when the call returns, and sets the epoch deadline by the end of a call.

## The fuel

`wasm_take_fuel` takes the limit that `instance_set_work_limit` kept, and sets that back to `WASM_FUEL`.
If the call around it is of a metered module, it reads the fuel that that call has left.
The call gets the smaller of the two, so it never spends more than the call around it has.
Its store gets that fuel only if its own module is metered.

`wasm_give_fuel` reads what the call has left, and so what it spent.
The call around it then has its fuel at the start of the call, less what the call spent.
A call with no metered call around it leaves the fuel of `WASM_FUEL`.
Thus a call that is no system, for example `shutdown`, never starts with the fuel that a system left.
A call of a module that is not metered spends no fuel that the backend can read, so it pays nothing.

## The epoch deadline

`wasm_set_deadline` sets the deadline 1 tick ahead for a call with an end, else `WASM_FAR`.
If that end is past, it sets the deadline 0 ticks ahead, so the call stops at its next check.
The watchdog adds no second tick for a call that it stopped once.
It sets the deadline of 1 tick first and reads the time after, so it never loses a tick between the two.

## The cuts

A test build of `tests/cuts/wasm_fuel_cut_<cut>.c` takes 1 work part of the rule.
The nest rule shows each such fault.

| Cut | Build | What it takes |
| --- | --- | --- |
| `WASM_CUT_NO_FUEL_BACK` | `bridge_wasm_cut_fuel` | The fuel of the call around it: each call ends with `WASM_FUEL`. |
| `WASM_CUT_NO_FUEL_MIN` | `bridge_wasm_cut_fuel_min` | The smaller work: a call has its own limit only. |
| `WASM_CUT_NO_CHARGE` | `bridge_wasm_cut_charge` | The pay: the call around it gets its fuel back whole. |

## Functions

| Function | Result |
| --- | --- |
| `wasm_take_fuel` | Gives a call the smaller of its own limit and the fuel of the call around it. |
| `wasm_give_fuel` | Gives the call around it its fuel, less what the call spent. |
| `wasm_set_deadline` | Sets the epoch deadline of an instance by the end of its call. |

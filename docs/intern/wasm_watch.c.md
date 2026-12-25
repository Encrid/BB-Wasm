# src/wasm_watch.c

This file picks the call that the watchdog watches: `docs/intern/wasm_engine.c.md`.

## The watch

The backend has 1 watch. Its `until` holds the nearest time at which a timed call on the chain needs a tick, or 0.
For a call that the watchdog did not tick yet, that time is its end.
For a call that it ticked, the time is `retick`, which `tick` sets to 1 ms after each tick.
`wasm_pick_watch` walks the whole chain, under the lock, so the calls of each thread count.

## The cuts

`WASM_CUT_OWN_THREAD` works in a test build only, as `docs/intern/wasm_stack.c.md`, *The cuts*, states.
With it, `wasm_pick_watch` reads only the calls of the thread that starts or ends a call, as the backend did before. After a tick it reads no call.
The nest rule of `tests/cases/rules_nest.toml` fails with it: a call of another thread runs past its timeout.

`WASM_CUT_NO_RETICK` drops each call that the watchdog ticked, so the watchdog never wakes again for that call.
The rule of `tests/rules/watch_rules.c` fails with it: `docs/intern/wasm_engine.c.md`, *The rule of the ticks*.

## Functions

| Function | Result |
| --- | --- |
| `wasm_pick_watch(b, thread)` | Sets `until` of the backend from the chain of the running calls. |

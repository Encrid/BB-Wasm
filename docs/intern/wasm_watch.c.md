# src/wasm_watch.c

This file picks the call that the watchdog watches: `docs/intern/wasm_engine.c.md`.

## The watch

The backend has 1 watch. Its `until` holds the nearest end of a timed call on the chain that the watchdog did not tick yet, or 0.
`wasm_pick_watch` walks the whole chain, under the lock, so the calls of each thread count.
It also sets `rung` if a call that the watchdog ticked is still on the chain. The watchdog then ticks again soon.

## The cut

`WASM_CUT_OWN_THREAD`, through `tests/cuts/wasm_watch_cut_thread.c`, makes the build `bridge_wasm_cut_thread`.
`wasm_pick_watch` then reads only the calls of the thread that starts or ends a call, as the backend did before.
The nest rule of `tests/cases/rules_nest.toml` fails with it: a call of another thread runs past its timeout.

## Functions

| Function | Result |
| --- | --- |
| `wasm_pick_watch(b, thread)` | Sets `until` and `rung` of the backend from the chain of the running calls. |

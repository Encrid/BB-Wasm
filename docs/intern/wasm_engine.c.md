# src/wasm_engine.c

This file holds the watchdog thread that interrupts a call which runs past its timeout.
The thread sleeps until a timed call arms it, then wakes at the call's deadline.

## The watchdog

`read_armed` copies under the lock the watch of the backend, `until`, and the quit flag: `docs/intern/wasm_watch.c.md`.
With no watch the thread waits on the wake event with no deadline.
Else `wait_until` sleeps until `until`, or until the wake event fires first.
While a call that it ticked is still on the chain, `until` is at most `WASM_RETICK`, 1 ms, after the last tick.

At the deadline, `tick` takes the lock and reads the time. It ticks each call on the chain that is past its end: it marks the call, and increments the epoch of its engine.
Then it sets `retick`, and picks the watch again.

The increment reaches each store of the engine with a deadline. `wasm_on_epoch` then stops only a call past its own end: `docs/intern/wasm_fuel.c.md`.
A marked call gets a tick about each 1 ms, by the resolution of the system timer, until it ends. Thus a call in a host entry, or a call whose tick came while it read its own end, still stops.

The race that needs this second tick is inside wasmtime, after `wasm_on_epoch` reads the time. So a hold cannot force it. The rule of the ticks proves the tick itself.

`tick` reads only the calls that are on the chain under its lock. A call that ended is not on the chain, so a late wake never ticks it.
A call starts and sets its deadline under the same lock, so no tick comes between the two.

## The rule of the ticks

`tests/rules/watch_rules.c` links this file and `src/wasm_watch.c`, and runs `wasm_watch` with its own clock, lock, event and epoch.
Calls start and end in a seeded order, at each point where the watchdog does not hold the lock.
The rule computes each sleep from the calls that run, and compares it with the time that the watchdog gives to `os_event_wait`.
After each tick, each call past its end has 1 tick more, and no other call has one.
So a tick at a wrong time, a tick of the wrong call and a missing tick each fail the rule. No result depends on the speed of the machine.

## The case of a late raise

The case `instance_set_timeout-the-call-after-a-late-deadline-not-interrupted` of `tests/cases/wasm.toml` checks this rule.
It loads the module `spinfirst` with an init timeout of 1 ns, and its init loops for about 2 s.
Then it loads `spinlong`, with an init timeout of 90 s, and its init loops for about 200 ms.

Its `hold` keeps the 1st `os_get_now` of this file, in `wait_until`, until 4 calls of `wasmtime_context_set_epoch_deadline`.
The 4th call is the deadline of the init of `spinlong`. So the watchdog reads the time of `spinfirst` only after the next call is armed.

The watchdog then finds that `spinfirst` is no longer on the chain, and `spinlong` is not past its end, so it ticks no engine. This verdict does not depend on the time.
The old watchdog raised, and the init of `spinlong` trapped with `interrupt`, but only if that raise came before the end of `spinlong`.
Now `wasm_on_epoch` also lets `spinlong` go on after such a raise, since its own end is not past.

The old code fails only when 2 windows hold, and each of them is a bound of time.

- The watchdog must read the time of `spinfirst` while it is armed, or the hold keeps a later read. So it must wake within the 2 s of `spinfirst`.
- After the release, the old watchdog must raise before `spinlong` ends. So it must run within the 200 ms of `spinlong`.

No hold can close the 2nd window, since the loop of `spinlong` runs in wasm, where the layer sees no call.
The measures on the old code: with a loop of about 90 ms, 1 of 120 copies passed. With `spinlong` at 2 s and a short 1st init, 2 of 120 passed, by the 1st window.
With both inits at about 2 s, 0 of 120 passed, and the fix passed 20 of 20 rounds.

But on a loaded runner of CI, a `spinlong` of 2 s ran past its init timeout of 20 s, and the fix failed. So `spinlong` loops for 200 ms, and its init timeout is 90 s, under the 120 s of a case.
With that, 0 of 120 copies passed on the old code, and the fix passed 20 of 20 rounds.

## Starting the watchdog

`wasm_start_watch` makes the wake event and the lock, then starts the thread on a stack of `watchdog_stack` bytes.
If one of the three fails, it frees the event and the lock that it made.
Then it gives -1, with the reason of the watchdog in `err`: `readme.md`, *Messages*.

## The cuts

One define of `src/wasm_inside.h` cuts the raise of the epoch, by the way of `docs/intern/wasm_stack.c.md`, *The cuts*.
The time rule of `tests/rules/limits_rule.c` spins an init and a shutdown past their timeouts with the cut `WASM_CUT_WATCH`:

| Define | Cut |
| --- | --- |
| `WASM_CUT_WATCH` | The watchdog wakes at the deadline but does not raise the epoch. |

The loop that spins is bounded, so the cut build ends it and answers, and the case does not hang.

Each cut of the next table follows `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_TICK_ALL` | `WASM_TICK_ALL` | ticks | A tick reaches each call on the chain, also one before its end. |
| `WASM_CUT_SAY_EVENT` | `WASM_SILENT_EVENT` | refuse | A refused event of the watchdog gives no text. |
| `WASM_CUT_SAY_MUTEX` | `WASM_SILENT_MUTEX` | refuse | A refused mutex of the watchdog gives no text. |
| `WASM_CUT_SAY_THREAD` | `WASM_SILENT_THREAD` | refuse | A refused thread of the watchdog gives no text. |

## Functions

| Function | Result |
| --- | --- |
| `read_armed` | Copies the watch and the quit flag of the backend, under the lock. |
| `wait_until` | Sleeps until a time, or until the wake event. It gives true if the time came. |
| `tick` | Marks each call past its end, and increments the epoch of its engine. |
| `wasm_watch` | Runs the watchdog loop until the backend quits. |
| `wasm_start_watch` | Starts the watchdog thread and gives 0, or gives -1 with `err`. |

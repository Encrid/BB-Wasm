# src/wasm_call.c

This file runs an exported function, and makes the instance of the module at its first call.
Each call starts with `wasm_arm` and ends with `wasm_disarm`: `docs/intern/wasm_around.c.md`.

## A call

`wasm_arm` gives the call its end, its epoch deadline and its fuel, and wakes the watchdog for a call with an end: `docs/intern/wasm_around.c.md`.
`wasm_disarm` gives the watch again, and gives the calls around it their epoch deadline and their fuel.

`wasm_instantiate` links the module at the first call. Thus the start function of the module runs in the armed call, under its timeout.
`instance_copy` makes a worker the same way before its first call: `docs/intern/wasm_copy.c.md`.
It then finds each function that `instance_get_func` kept before: `docs/intern/wasm_func.c.md`.
An instance that it cannot make fails the call, with `made no instance` and the reason in `err`.
If the start function fails a check, the reason is the text of the check, as for a trap of `run`.

`run` runs the function with no argument, reads its one `i32` status, and reports a trap through `err`.
After a trap of `bridge.fail`, the reason is the text of the check: `docs/intern/wasm_check.c.md`.

## The stack pointer after a trap

Before each call, `run` calls `wasm_save_stack`, and after a trap `wasm_mend_stack`. It refuses each call of a lowered instance: `docs/intern/wasm_stack.c.md`.

`call` first reads how many bytes of stack the thread has left, with `os_thread_stack_left` of mosl.
With less than `max_wasm_stack` and `stack_margin` together, it refuses the call before any wasm runs.
The reason names the bytes that are left and the bytes that the two need.
mosl gives 0 if the system does not tell the stack. Since `max_wasm_stack` is 1 or more, `call` then refuses too.
Source: the row `os_thread_stack_left` of the document of `os.h` of mosl.

wasmtime bounds only the wasm frames, from the first one down: `max_wasm_stack` in `wasmtime/config.h` of wasmtime 48.0.5.
`stack_margin` holds the other frames: those of `call` and of wasmtime up to the first wasm frame, and an offered function at the deepest one.
Thus no offered function checks the stack again.
A deep call on a thread with a small stack fails as a call, and the stack of the thread never overflows.

With enough stack, `call` arms, instantiates, runs and disarms.
A refused call clears the timeout and the work limit that were set for it, as a call that ran does.

## The cuts

3 defines of `src/wasm_inside.h` cut steps of a call. Each works as `docs/intern/wasm_stack.c.md`, *The cuts*, states.
A row of `tests/rules/load_rules.c` names the trap or the unknown cut as its false. The work rule of `tests/rules/limits_rule.c` runs a shutdown after a system that ran out of fuel with the refill cut:

| Define | Cut |
| --- | --- |
| `WASM_CUT_TRAP` | A trap of the function is dropped, and the call answers 0. |
| `WASM_CUT_ANSWER_UNKNOWN` | The linker answers each unknown import with a function that traps. |
| `WASM_CUT_REFILL` | No fuel is put back after a call, so a later call that Bridge gives no limit has none. |

The rules of `tests/backend_rule` run the 2 cuts below: `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_STACK_LEFT` | `WASM_NO_STACK_LEFT` | refuse | No check of the stack left on the thread of a call. |
| `WASM_CUT_MARGIN_EDGE` | `WASM_MARGIN_EDGE` | effect | A thread with just the stack that the settings need is refused. |

## Functions

| Function | Result |
| --- | --- |
| `wasm_instantiate` | Links the module into the instance, if it is not linked, and finds each kept function. It gives 1 with `err` if it cannot. |
| `answer_unknown` | Gives a trap for each unknown import, with the cut `WASM_CUT_ANSWER_UNKNOWN` only. |
| `stopped` | Mends the stack after a trap, and gives the text of the failed check, or else of the trap. |
| `run` | Refuses a call of a lowered instance. Runs the function, and gives a trap to `stopped`. It gives 0, or 1 with `err`. |
| `call` | Runs an exported function and reports its `i32` status, or gives 1 with `err`. |

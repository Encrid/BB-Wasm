# The state of an instance

This record gives 2 choices of BB-Wasm about the state of an instance, each with its need.
It follows the steps of `docs/contributing/decisions.md`.

## 0. Where it sits

Bridge gives each split system `split` minus 1 workers. Each worker is one more instance of the module.
At each load and each reload, `instance_copy` makes the state of each worker equal to the state of the module.

Bridge also lends each instance a private memory with the header, and the accessors read the header from it.
A worker with less state than the module gives other results with no line. An instance with no private memory has no header.
Thus BB-Wasm must state what the copy takes, and when an instance can have no private memory.

## 1. The problem

1. The API of Wasmtime gives the memories and the globals of an instance only as exports. Thus the copy takes only the exports of the module.
2. A module of the SDK keeps its one mutable global, `__stack_pointer`, unexported. Other toolchains can keep more state in unexported globals.
3. BB-Native refuses an instance with no private memory, since its accessors would read a null base. A Wasm module states its memories as imports.

## 2. What is written

- Bridge, the record of the split systems: "A Wasm backend copies the memory and the mutable globals." https://github.com/Encrid/Bridge/blob/v0.18.1/docs/decisions/split_systems.md#7-tailor.
- The same record: "What a module changes in its own memory after `init` is not copied."
- Bridge, the document of the backend API, on the copy: "The own state is the memory of the module and its mutable globals." https://github.com/Encrid/Bridge/blob/v0.18.1/docs/extern/bridge_backend.h.md#instance_copy.
- BB-Native, the document of its instance: "It refuses an instance with no private memory." https://github.com/Encrid/BB-Native/blob/v0.18.1/docs/intern/native_instance.c.md#the-size-of-the-header.
- `docs/intern/wasm_copy.c.md` and `docs/intern/wasm_header.c.md` give the code of BB-Wasm.

## 3. References

| Reference | What it gives |
| --- | --- |
| WebAssembly 2.0, exports: https://webassembly.github.io/spec/core/syntax/modules.html#exports | A host reaches a global or a memory of an instance only through an export. |
| Wasmtime C API, `wasmtime_instance_export_nth`: https://docs.wasmtime.dev/c-api/instance_8h.html | The API walks only the exports of an instance. |
| Wizer: https://github.com/bytecodealliance/wizer | To take a snapshot, it rewrites the module so that it exports each global and each memory. |

## 4. The options

| Option | Pros | Cons |
| --- | --- | --- |
| A. The copy takes the exported memories and the exported mutable globals. This is the current state. | No change of the module. The SDK exports its memory, and `__stack_pointer` is at its start value after each call that returns. | A module that keeps state in an unexported global or memory gets a worker without that state, with no line. |
| B. Refuse a split load of a module with an unexported mutable global. | No worker differs in silence. | Each module of the SDK has `__stack_pointer` unexported, and a module with no name section does not name it. So the check refuses each module. |
| C. Rewrite the module at load to export each global and each memory, as Wizer does. | The copy takes the whole state. | A rewrite of each module at each load, and a second form of the module to keep. |
| D. An instance with no private memory, when the module imports none. This is the current state. | A module that does not read the header runs, for example a module of plain Wasm. | Such a module cannot read its slice or its scratch arena. |
| E. Refuse an instance with no private memory, as BB-Native does. | One rule on each backend. | It refuses a module that needs no header. |

## 5. Overlap

Bridge records the copy and the header in its record of the split systems. This record adds only the limits of Wasm. No other part of BB-Wasm answers these questions.

## 6. The needs

| Need | A | B | C | D | E |
| --- | --- | --- | --- | --- | --- |
| Fast | Yes | Yes | No: a rewrite at each load | Yes | Yes |
| Minimal | Yes | Yes | No | Yes | Yes |
| Explicit | Yes: `docs/extern/bridge_module.h.md` states the limit | Yes | Yes | Yes: the imports of the module state its memories | Yes |
| Extensible | Yes | No: it refuses each module of the SDK | Yes | Yes | No |
| Portable | Yes | No | Yes | Yes: a Wasm module states its memories, and a native library cannot | Yes |
| Deterministic | Yes, for state in the world or in exports | Yes | Yes | Yes | Yes |

## 7. Tailor

A module of the SDK needs nothing more than option A. The copy takes its memory, and a normal call puts `__stack_pointer` back where it was.
A worker can always read its own state again from the world. Thus the limit of the copy is stated, and not checked.

A trap ends a call before it puts `__stack_pointer` back. The build of this SDK exports that global, so `call` sets it back after a trap.
`call` reads the global before each call, and not one time at the first call. So a stack that `init` or a switch of stacks moves stays moved.

Only a mutable global of `i32`, or of `i64` for a memory of 64 bits, counts as the stack pointer. If the global does not take the value, the instance runs no more calls.
A module of another toolchain can keep its stack pointer unexported. Then each trap that Bridge forgives keeps more of the stack, with no bound.

The backend cannot read a global that is not exported, and cannot tell it from other state.
So after one trap, that instance runs no more calls, if its module has a mutable global.
The instance loses the frames of one trap at most. Bridge counts each refused call against `max_system_failures`.
A module with no mutable global keeps no stack pointer in a global, so its calls go on after a trap.

The limit: a module can keep a stack in its linear memory with no mutable global, for example at a fixed address. The backend cannot find such a stack, so a trap can leave it lower.
clang, `zig cc` and Rust keep the stack pointer in a mutable global, so no module of these toolchains has this limit.

| Choice after a trap | Why not |
| --- | --- |
| Forgive the trap, and keep the lower stack | The stack gets lower at each trap, with no bound, and can reach the data of the module. |
| Make the instance again | It loses the own state of the module, and a reload already does it. |
| Find the global by the name section, and put it back | The C API of Wasmtime reaches a global only through an export: `wasmtime_instance_export_get` and `wasmtime_instance_export_nth`, https://docs.wasmtime.dev/c-api/instance_8h.html. |

The message of the refusal names the flag of each toolchain. clang and `zig cc` pass `-Wl,--export=__stack_pointer` to `wasm-ld`.
Rust calls `wasm-ld` with no C compiler, `LinkerFlavor::WasmLld(Cc::No)` in `compiler/rustc_target/src/spec/base/wasm.rs`. Thus it takes `-C link-arg=--export=__stack_pointer`.

An instance with no private memory gets no accessor that reads the header, since the accessors are imports from the same module. So option D reads no null base.

## 8. Conclusion

BB-Wasm keeps option A and option D.
`docs/extern/bridge_module.h.md`, *The own state of a split system*, states the limit of the copy for the module author.
The case `instance_copy-leaves-a-mutable-global-that-is-not-exported` shows it.
The case `instance_create-a-module-that-imports-no-private-memory-made-with-none` shows option D.

These cases show the stack pointer after a trap. The false of each runs a build of the backend with one cut of `src/wasm_stack.c`: `docs/intern/wasm_stack.c.md`, *The cuts*.

- `call-puts-the-stack-pointer-back-after-a-trap`
- `call-puts-back-the-stack-pointer-of-the-start-of-the-call-that-traps-not-of-the-instance`
- `call-refuses-each-call-after-a-trap-of-a-module-with-a-mutable-global-and-no-global-__stack_pointer`
- `call-refuses-each-call-after-a-trap-of-a-module-whose-__stack_pointer-is-an-immutable-global`

The case `call-refuses-each-call-after-a-trap-of-a-module-that-exports-no-__stack_pointer` shows the refusal for a module of the SDK that is linked with no export.

| Option | The condition that brings it back |
| --- | --- |
| B | A toolchain gives the names of the globals in each module, so the check can leave out `__stack_pointer`. |
| C | A supported toolchain keeps the state of a module in an unexported global or memory. |
| E | Bridge reads the header of each instance, or an accessor reads it without an import of the module. |

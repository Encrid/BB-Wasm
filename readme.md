# BB-Wasm

BB-Wasm is the wasm backend of Bridge: it runs each module as sandboxed core wasm, over wasmtime.

## Background

Bridge loads modules onto a world, and a backend runs them. BB-Wasm is the backend `wasm`.
It compiles the bytes of a module into a wasm instance, and reaches each export by its name.
The backend does not trust its modules. It confines a module to the cells and the arena that it declared, and traps it if it reaches further.
So a module cannot read or write the memory of the world or of another module.

Only the accessors of `acc.wasm` reach the memories of Bridge, and the backend checks that at each load.
It refuses a module whose own code loads from or stores to `bridge.shared` or `bridge.private`, writes them with a data segment, or exports them.
A function of the module that reaches them must be an accessor of `acc.wasm`, with its body unchanged.
So a module made by another tool than this build also stays inside its cells: `docs/intern/wasm_scan_check.c.md`.

A module compiles against the SDK of this repository for wasm32: `docs/extern/bridge_wasm.h.md` tells how to write one.
The SDK includes `bridge_abi.h` and `bridge_schema.h`, thus a module also compiles with the headers of a release of Bridge.
The build of a module merges `acc.wasm`, the accessors of the SDK, into the module: `docs/intern/bridge_wasm.wat.md`, *The build*.

Link a module with `-Wl,--export=__stack_pointer`, or in Rust `-C link-arg=--export=__stack_pointer`. Else, after a trap, the backend refuses each later call of an instance whose module has a mutable global: `docs/extern/bridge_wasm.h.md`, *The link of a module*.

A module compiles with SIMD by default. Then a loop over its own memory can work on 4 values in one instruction, about 3 times faster.
A loop through `BRIDGE_GET` and `BRIDGE_SET` gets no gain, because each access is a call.

`BRIDGE_COLUMN_GET` copies a field of a span of rows into the own memory with one check, and `BRIDGE_COLUMN_SET` copies it back.
A loop over that copy gets the gain: `docs/extern/bridge_wasm.h.md`, *A copy of a column*.

## Install

1. Install Python 3.11 or a later version.
2. Run `python project.py fetch`. It downloads zig, Bridge, mosl, wasmtime and binaryen.

## Usage

| Command | Result |
| --- | --- |
| `python project.py fetch` | Downloads what the build needs. |
| `python project.py build` | Builds the backend and `acc.wasm`. |
| `python project.py pack` | Packs the backend, the runtime of wasmtime, `acc.wasm` and the SDK for a release. |
| `python project.py test` | Builds the backend, and the programs and modules of the tests. Then runs the tests. |
| `python project.py test --break` | Runs the tests with their claims made false. Each test must fail. |
| `python project.py test --branches` | Runs the tests on a build with probes. Each branch of the code must run. |
| `python project.py test --leaks` | Runs the tests on a build with counts. Each test must give back what the code takes. |
| `python project.py check` | Checks the project. |
| `python project.py clean` | Removes what the build made. Keeps what `fetch` downloaded. |
| `python project.py distclean` | Removes the folder `build`, also what `fetch` downloaded. |

A host names the backend in its deployment, with the name `wasm` and the path of its library as `library`.
The library is `bridge_wasm.dll`, `bridge_wasm.so` or `bridge_wasm.dylib`. The runtime of wasmtime must be in the same folder.
The backend names the runtime by its file name only, so the loader finds it there on each machine.

### Settings

The deployment states each setting of the backend beside `library`, and no setting has a default.
The backend refuses a setting that is missing, and a key that it does not know.

| Key | Kind | Value |
| --- | --- | --- |
| `reservation` | integer | The bytes of address space of each memory. An own memory cannot start or grow past this size. |
| `guard` | integer | The bytes after each memory that have nothing mapped into them. |
| `max_wasm_stack` | integer | The most bytes of stack that the wasm frames of a call can use. A call that needs more traps. |
| `stack_margin` | integer | The bytes of stack, beyond `max_wasm_stack`, that each call keeps for the frames that are not wasm. |
| `watchdog_stack` | integer | The bytes of stack of the thread that stops a call at its timeout. |
| `opt_level` | text | How wasmtime optimizes the code of a module: `none`, `speed` or `speed_and_size`. |
| `parallel_compilation` | flag | Whether wasmtime compiles a module on threads of its own. |

An integer setting is a number of bytes, 0 or more, and `max_wasm_stack` is 1 or more.
With a guard of 0, wasmtime checks each access to a memory, since no page after the memory faults.
The stack that a module keeps in its own memory is a value of the build of the module, and no setting.

The frames that are not wasm come from the backend, and from a function that Bridge offers a module.
At each call of a module, the backend compares the stack that the thread has left with `max_wasm_stack` and `stack_margin` together.
If less is left, the backend refuses the call, so a deep call never overflows the stack of a thread: *Messages*.
Thus each thread that runs modules needs more stack than the two together.
That is each thread of the world, through `stack`, and the thread of the host.
The backend also refuses the call when the system does not tell the stack of the thread, and the reason then names 0 bytes.

### Limits

The backend makes the instance of a module at its first call, `init` or `reload`.
Thus the timeout of that call also bounds the start function, and an import that nobody answers fails that call.
The backend keeps each limit that Bridge sets:

- `work_limit` is the fuel of wasmtime, which Bridge sets before each call of a system.
- After each call, the fuel is full again. Thus `shutdown` never stops on the fuel that a system used up, and only `shutdown_timeout` bounds it.
- `memory_limit` bounds the bytes of the own memory of the module, and `element_limit` the elements of its own reference table.
- wasmtime bounds each memory and each table alone, and not their sum. Thus a module has one own memory and one own table.
- The memories that Bridge lends a module are not its own. A second own memory or a second own table fails the first call.

A work limit and a timeout each slow every call of a module, and not only the call that they bound.
A work limit makes wasmtime count fuel in each loop. A timeout of `init`, `reload` or `shutdown` makes it check an epoch in each loop.
For the full speed, a host gives a module no work limit and no timeout.

The table gives the price on a Ryzen 5 7640U, measured on 2026-10-30.
Each tick moves 100 000 positions of 3 floats: 300 000 multiplications and additions over the memory of the module.

| A tick, us | No limit | A timeout | A work limit | Both |
| --- | --- | --- | --- | --- |
| No SIMD | 77.2 | 84.6 | 88.4 | 114.1 |
| SIMD | 24.6 | 74.0 | 73.6 | 74.4 |

## Messages

The backend writes one of these reasons when it refuses a setting, a module, an export or a call. Angle brackets mark a part that changes:

- `it knows no setting '<key>'`
- `<key> is unset`
- `<key> must be <kind>`, where `<kind>` is `a flag`, `an integer` or `a text`
- `<key> is <number> bytes, and it must be <least> or more`
- `opt_level is '<text>', and it can be none, speed or speed_and_size`
- `did not run: the thread has <number> bytes of stack left, and max_wasm_stack and stack_margin need <number>`
- `out of memory in the check of the module`
- `the module is refused: the check cannot read it`
- `the module is refused: <reason>`, where `<reason>` is one of the reasons below
- `its function <index> reaches a memory of Bridge outside the accessors`
- `its function <index> holds code that the check cannot read`
- `its data segment <index> writes a memory of Bridge`
- `it exports the memory <index> of Bridge`
- `its export '<name>' is not () -> i32`
- `no exported function '<name>'`
- `out of memory`
- `this backend compiles a module from its bytes, and was handed none`
- `not a module this backend can compile`
- `made no instance`
- `trapped`
- `the module failed a check: <check>`, where `<check>` is a text of `include/bridge_check.h`
- `did not run: a trap left the stack of the module lower, and it exports no mutable i32 or i64 __stack_pointer: link it with -Wl,--export=__stack_pointer, or in Rust -C link-arg=--export=__stack_pointer`
- `define_func: after the first call of the module, or too wide`
- `cannot define a function`
- `cannot give a module the memory it imports`
- `cannot give a module the memory it imports: the memory '<field>' is null`
- `cannot give a module the memory it imports: the memory '<field>' is of '<namespace>', not of 'bridge'`
- `cannot give a module the memory it imports: the memory '<field>' comes 2 times`
- `cannot copy the own memory and the globals of the module into a new instance`
- `the holder module exports no memory`
- `an adopted block must be a whole number of 64 KiB pages`
- `the operating system gave no event, mutex or thread to the watchdog`

When wasmtime gives a reason too, the backend writes it after the reason of the backend, as `<reason>: <reason of wasmtime>`.

The backend gives these reasons to wasmtime, when wasmtime makes or grows a memory for a module. A record holds one only where wasmtime gives it back inside its own reason:

- `an adopted memory does not grow`
- `wasmtime asked for more address space than memory_get_shape states`
- `an adopted block is not the size its import declares`
- `out of address space for a module's own memory`
- `no room for a module's own memory: it starts past the reservation, or the address space is full`

At an entry of Bridge that refuses, the backend stops the module with the trap `refused by Bridge`.
Bridge then writes its own reason for the refusal, and not this one.

Bridge puts each reason into a record, after the name of the backend or of the module.

## Contributing

| Document | Content |
| --- | --- |
| `docs/contributing/needs.md` | The needs that each decision meets. |
| `docs/contributing/decisions.md` | The steps of a decision. |
| `docs/contributing/coding_style.md` | How to write the code. |
| `docs/contributing/documentation_style.md` | How to write the documents. |
| `docs/contributing/tests.md` | How to write the tests. |
| `docs/contributing/commits.md` | How to write a commit. |
| `docs/contributing/pull_request.md` | How to write a pull request. |
| `docs/contributing/agreement.md` | The agreement `cla.md`, which each contributor signs. |

## License

The GNU Affero General Public License, version 3 only. The file `license` holds the text.
The release holds the runtime of wasmtime, whose notice is `third_party/wasmtime/license`.

The backend is built with the headers of Bridge, and Bridge loads it. Thus it is under the same licence, and its source goes with it.
A module that merges `acc.wasm` is a work based on BB-Wasm, and is under the same licence too.
For a work that stays closed, other terms are for sale: ask the account `Encrid` on the service that hosts this repository.

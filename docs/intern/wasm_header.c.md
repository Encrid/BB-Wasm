# src/wasm_header.c

This file checks the header of Bridge before `instance_create` makes an instance.

## The check

`knows_header` finds the private memory among the memories that the instance gets.
It reads `size` from it, and writes the line of `docs/extern/bridge_wasm.h.md`, *The size of the header*, for another size.

With no private memory, it refuses the instance when the module imports one, and lets it be when the module does not.
`imports_private` looks for the import `bridge.private` of a memory among the imports of the module.
A memory of the field `private` of another namespace is not the memory of Bridge, and a function `bridge.private` is no memory. A module with only such an import needs no header.
`refuse_bare` writes the line for an instance with no private memory, or for a null private memory.
A null private memory is refused here, with the text of a null memory, before the header.

BB-Native refuses each instance with no private memory. BB-Wasm runs it when the module imports none, since such a module reaches no cell.
Refuse it here too only if Bridge reads the header of each instance, or an accessor reads the header with no import of the module.

The twin rows of the headers run with the cut `WASM_CUT_HEADER_ANY`, so each size passes.

## The memories

`wasm_takes_memories` calls `knows_header` first, and runs before the store gets a memory.
In the order of the memories, it refuses a null memory, a memory of another namespace, and a memory that comes 2 times.
Only the fields `shared` and `private` are checked.
BB-Native refuses with the same texts in the same order, so the same bad input gets the same text on both backends.

## The cuts

Each cut of the table follows `docs/intern/wasm_stack.c.md`, *The cuts*.

| Define | Constant | Rule | Cut |
| --- | --- | --- | --- |
| `WASM_CUT_HEADER_ANY` | `WASM_HEADER_ANY` | memories | A header of each size is taken. |
| `WASM_CUT_HEADER_148` | `WASM_NO_HEADER_148` | memories | A header of 148 bytes is refused. |
| `WASM_CUT_HEADER_152` | `WASM_NO_HEADER_152` | memories | A header of 152 bytes is refused. |
| `WASM_CUT_HEADER_LATE` | `WASM_HEADER_LATE` | memories | The memories are checked before the header. |
| `WASM_CUT_BARE` | `WASM_NO_BARE` | memories | A module that imports a private memory is taken with none. |
| `WASM_CUT_FIND_PRIVATE` | `WASM_NO_FIND_PRIVATE` | memories | The private memory of the list is not found. |
| `WASM_CUT_IMPORTS_PRIVATE` | `WASM_ALL_PRIVATE` | memories | Each module counts as one that imports a private memory. |
| `WASM_CUT_PRIVATE_SPACE` | `WASM_ANY_PRIVATE_SPACE` | memories | A memory of the field `private` of each namespace counts as the private memory. |
| `WASM_CUT_PRIVATE_KIND` | `WASM_ANY_PRIVATE_KIND` | memories | An import `bridge.private` of each kind counts as the private memory. |
| `WASM_CUT_NULL_TEXT` | `WASM_NO_NULL_TEXT` | memories | A null memory of the list gives the text of a second memory. |
| `WASM_CUT_NULL_PRIVATE` | `WASM_NO_NULL_PRIVATE` | memories | The check of the header lets a null private memory through. |
| `WASM_CUT_NAMESPACE` | `WASM_NO_NAMESPACE` | memories | No check of the namespace of a memory of Bridge. |
| `WASM_CUT_TWICE` | `WASM_NO_TWICE` | memories | No check of a second memory of the same field. |

## Functions

| Function | Result |
| --- | --- |
| `imports_private` | Gives whether the module imports the memory `bridge.private`. |
| `refuse_bare` | Writes the error for an instance with no private memory, or for a null private memory, and gives `taken`. Only a cut makes `taken` true. |
| `knows_header` | Gives whether the instance can make its header known, and writes the error if not. |
| `take_one` | Gives whether one memory is good, marks its field as seen, and writes the error if not. |
| `wasm_takes_memories` | Gives whether the header and each memory are good, and writes the error of the first fault. |

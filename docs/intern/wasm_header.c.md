# src/wasm_header.c

This file checks the header of Bridge before `instance_create` makes an instance.

## The check

`wasm_knows_header` finds the private memory among the memories that the instance gets.
It reads `size` from it, and writes the line of `docs/extern/bridge_wasm.h.md`, *The size of the header*, for another size.
With no private memory, it refuses the instance when the module imports one, and lets it be when the module does not.
`imports_private` looks for an import of the field `private` among the imports of the module.
`refuse_bare` writes the line for an instance with no private memory.

## Functions

| Function | Result |
| --- | --- |
| `imports_private` | Gives whether the module imports a memory of the field `private`. |
| `refuse_bare` | Writes the error for an instance with no private memory, and gives false. |
| `wasm_knows_header` | Gives whether the instance can make its header known, and writes the error if not. |

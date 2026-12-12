# include/bridge_wasm_removed.h

This header reads the values that a trigger of `BRIDGE_ON_LEAVE` removed: https://github.com/Encrid/Bridge/blob/feat/data/docs/extern/bridge_abi.h.md#removed-values.
BB-Native gives the same macros, so an observer reads what a detach or a destroy took with the same code on both.

## The record of a trigger

`removed` of a `bridge_trigger_t` is where the record lies in the private memory, or 0 for a trigger with none.
The record holds a mask, a bit for each term in 64-bit words, then the value of each term from a multiple of 8.
A term of `BRIDGE_NOT` or `BRIDGE_TARGET_NOT`, and a tag, take no bytes. A list or a string keeps its count, with no items.

A `bridge_wasm_removed_t` names a trigger: `observer`, `i`, and the `terms` and `count` that the module gave `observe`.
The module keeps its terms, since the place of a value comes from the sizes of the terms before it.
Each function reads the private memory through `acc_get_own_32` and `acc_get_own_64`, and traps where BB-Native fails a check.

## Functions

| Function | Result |
| --- | --- |
| `bridge_get_removed` | Gives where the record is. A trigger with none, or a term past `count`, traps. |
| `bridge_removed_has` | Gives the bit of term `k`: whether the entity held a value of it. |
| `bridge_term_bytes` | Gives the bytes of a term in the record, from the stride of its slot. A slot past the types traps. |
| `bridge_removed_value` | Copies the value of term `k` into `to`, through `bridge_own_copy`. A size that is not the size of the term traps. |

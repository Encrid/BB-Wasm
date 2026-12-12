# include/bridge_wasm_message.h

This header sends a message, and reads the messages that an observer hears: https://github.com/Encrid/Bridge/blob/feat/data/docs/extern/bridge_abi.h.md#send.
BB-Native gives the same macros. Thus a module sends and hears with the same code on each backend.

## A send

A message is a value of a type that the module declared with `BRIDGE_MESSAGE`. No entity carries it.
`bridge_send_sized(slot, bytes, len)` lends the value to the scratch arena, and calls the import `send`.
It traps when the size of the value differs from the stride of the slot, as `bridge_attach_sized` does.
The barrier after the call hands the value to each observer of the type. A tag takes only `BRIDGE_ZEROED`: `BRIDGE_SEND_ZEROED` in `docs/extern/bridge_module.h.md`.

## The messages of an observer

An observer of `BRIDGE_ON_MESSAGE` has values in place of triggers, in the order of the sends. Its list in the private memory gives their count.
`bridge_get_message(observer, i, to, size)` copies value `i`, `size` bytes after value `i - 1`, into `to`, and gives `to`.
It reads the private memory through `bridge_own_copy`. An `i` of the count or more traps.

## Functions

| Function | Result |
| --- | --- |
| `bridge_own_copy` | Copies bytes of the private memory into the memory of the module, through `acc_get_own_32`. |
| `bridge_send_sized` | Sends a value of a message type. |
| `bridge_get_message` | Copies a value that an observer hears into the memory of the module. |

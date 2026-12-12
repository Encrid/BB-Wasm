# include/bridge_wasm_refs.h

This header asks Bridge about the references between entities, and clones entities with their references.
BB-Native gives the same calls. Thus a module asks with the same code on each backend.

## The list of a query

A system with a target term reads a list of ids, not spans. The barrier writes it in the slot of the query: its count where the count of spans is.
`bridge_get_listed(query, i)` gives the id at `i`, 8 bytes. It traps for an `i` past the count, as `bridge_get_span` does.

## The holders of a target

`bridge_copy_holders(ask)` copies the holders of a target into `ask->to`, through the entry `holders`.
A holder names `ask->target` in a field of clear or cascade of the type `ask->slot`.
`bridge_holders_ask_t` holds `slot`, `target`, `to` and `room`, the bytes of `to`.
The ids and a `bridge_holders_t` borrow the scratch arena during the call, as for `queued`. It traps when the arena lacks the room.

It gives how many holders there are, and copies their ids, 8 bytes each, only when they fit in `room`. `BRIDGE_HOLDERS(ask)` calls it.
A module that calls it imports `holders`. Bridge refuses to load it when the entry is missing, as for `find`.

## A clone

`bridge_copy_clone(from, to, count)` asks Bridge for a copy of each of the `count` entities of `from`, through the entry `clone`. It writes the new ids into `to`, in the order of `from`.
The sources, the new ids and a `bridge_clone_t` borrow the scratch arena during the call. It traps when the arena lacks the room.

It gives how many new ids Bridge wrote: `count`, or 0 when Bridge refuses the call. The barrier after the call makes the copies.
`BRIDGE_CLONE(from, to, count)` calls it. A module that calls it imports `clone`, with the same load rule.

## Functions

| Function | Result |
| --- | --- |
| `bridge_get_listed` | Gives the id at `i` of the list of a query, or traps. |
| `bridge_copy_holders` | Copies the holders of a target into the module's own memory, and gives their count. |
| `bridge_copy_clone` | Clones a list of entities, and gives the count of new ids. |

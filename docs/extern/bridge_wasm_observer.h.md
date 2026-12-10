# include/bridge_wasm_observer.h

This header reads an observer's triggers from the observer list in the private header.
A trigger records the entity that fired it and the events that matched.

## The checks

`bridge_get_list` traps for an observer past the last observer. The observer slots end where `column_base` begins: Bridge writes them so, in `block_write_header`.
`bridge_get_trigger` traps for a trigger past the triggers of the observer.

## Functions

| Function | Result |
| --- | --- |
| `bridge_get_list` | Gives the address of the list of an observer, or traps. |
| `bridge_get_trigger_count` | Gives how many triggers an observer has. |
| `bridge_get_trigger` | Gives the address of trigger `i` of an observer. |
| `bridge_get_trigger_id` | Gives the entity id a trigger records. |
| `bridge_get_trigger_events` | Gives the events a trigger matched. |

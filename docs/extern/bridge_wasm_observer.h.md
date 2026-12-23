# include/bridge_wasm_observer.h

This header reads an observer's triggers from the observer list in the private header.
A trigger records the entity that fired it and the events that matched.

## The checks

`bridge_get_list` traps for an observer past the last observer. The observer slots end where `column_base` begins: Bridge writes them so, in `block_write_header`.
`bridge_get_trigger` traps for a trigger past the triggers of the observer.

## The cuts

A test build of a module can cut a part of this header out. Each define of the table makes its constant true, and the header refuses the define unless `BB_WASM_TEST_BUILD` is set too.
The module `wtrig-cut-<cut>` of `.toolchain/config/artifacts.toml` is such a build. The rule of `tests/rules/triggers.c` loads it as the false of its row:

| Define | Constant | Module | Cut |
| --- | --- | --- | --- |
| `BRIDGE_TRIGGER_CUT_LIST_BOUND` | `BRIDGE_TRIGGER_NO_LIST_BOUND` | `wtrig-cut-list-bound` | An observer past the last one does not trap. |
| `BRIDGE_TRIGGER_CUT_LIST` | `BRIDGE_TRIGGER_NO_LIST` | `wtrig-cut-list` | Each observer reads the list of observer 0. |
| `BRIDGE_TRIGGER_CUT_BOUND` | `BRIDGE_TRIGGER_NO_BOUND` | `wtrig-cut-bound` | A trigger at the count does not trap. |
| `BRIDGE_TRIGGER_CUT_EACH` | `BRIDGE_TRIGGER_NO_EACH` | `wtrig-cut-each` | Each index gives trigger 0. |
| `BRIDGE_TRIGGER_CUT_ID` | `BRIDGE_TRIGGER_NO_ID` | `wtrig-cut-id` | The id is read as 32 bits, without its generation. |
| `BRIDGE_TRIGGER_CUT_EVENTS` | `BRIDGE_TRIGGER_NO_EVENTS` | `wtrig-cut-events` | The events are read at the id. |

## Functions

| Function | Result |
| --- | --- |
| `bridge_get_list` | Gives the address of the list of an observer, or traps. |
| `bridge_get_trigger_count` | Gives how many triggers an observer has. |
| `bridge_get_trigger` | Gives the address of trigger `i` of an observer. |
| `bridge_get_trigger_id` | Gives the entity id a trigger records. |
| `bridge_get_trigger_events` | Gives the events a trigger matched. |

# include/bridge_wasm_log.h

`bridge_line_t` is one line of the log, and `BRIDGE_LOG` builds it for `bridge_log` to write.
A module adds a line into its private ring when the line's level is kept.
`bridge_line_t` holds the `text` and its `len`, and the arguments `a0` and `a1`. `BRIDGE_LOG` takes the `len` from `BRIDGE_TEXT_BYTES`, so a text that is a pointer stops the build. The record that `bridge_log` fills is a `bridge_log_record_t` of Bridge, of `size` bytes.

## Writing a line

`bridge_log` drops a line whose level is above the kept level.
It advances the ring head; a full ring loses the line, and the head still advances past it, counting the loss.
It stages the text in the scratch arena, then fills the record with the place, the system, the observer, the level, and two numbers.
`BRIDGE_RECORD` gives the offset of a field of `bridge_log_record_t`, so the layout of the record is only in `bridge_abi.h` of Bridge.
The word at `observer` holds the observer in its low byte, and the level in the next byte.

## The cuts

The guard of each define below works as `docs/extern/bridge_wasm_given.h.md`, *The cuts*, tells.
The module `wsdk-cut-<cut>` of `tests/modules/wsdk.c` sets one define. The log rule of `tests/rules/sdk_rule.c` runs it as the false of a row:

| Define | Constant | Module | Cut |
| --- | --- | --- | --- |
| `BRIDGE_LOG_CUT_LEVEL` | `BRIDGE_LOG_NO_LEVEL` | `wsdk-cut-level` | No line is dropped, whatever its level. |
| `BRIDGE_LOG_CUT_EDGE` | `BRIDGE_LOG_NO_EDGE` | `wsdk-cut-edge` | A line at the kept level is dropped too. |
| `BRIDGE_LOG_CUT_SEVERITY` | `BRIDGE_LOG_NO_SEVERITY` | `wsdk-cut-severity` | The record holds the level 0 for each line. |

## Functions

| Function | Result |
| --- | --- |
| `bridge_is_log_kept` | Tells if a line of the level is kept: its level is at or below `log_level` of the header. |
| `bridge_log_observer` | Gives the word at `observer` of a record of the level. |
| `bridge_log` | Appends a line to the module's ring when the level is kept. |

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

## Functions

| Function | Result |
| --- | --- |
| `bridge_log` | Appends a line to the module's ring when the level is kept. |

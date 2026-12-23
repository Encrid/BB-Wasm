# include/bridge_check.h

This header lists the checks that a module can fail, each with its code and its text.
BB-Native and BB-Wasm hold the same bytes of it, so a failed check gives the same reason on each backend.
The lock of the twin suite holds its hash, so the 2 copies cannot drift apart: `tests/twin/lock.py`.

## The list

The enum `bridge_check` names each check `BRIDGE_CHECK_<name>`. The code of a check is its place in the enum.
`BRIDGE_CHECK_UNKNOWN` is 0, the unknown check, and `BRIDGE_CHECKS` is the count.
`BRIDGE_CHECK_TEXTS` lists the texts in the order of the codes, for a table of strings.

A backend gives `the module failed a check: <text>` as the reason of the failed system.
A code of 0, or one past the list, gives the text of the unknown check.

The codes:

| Code | Name |
| --- | --- |
| 0 | `BRIDGE_CHECK_UNKNOWN` |
| 1 | `BRIDGE_CHECK_SLOT` |
| 2 | `BRIDGE_CHECK_WRITE` |
| 3 | `BRIDGE_CHECK_FIELD` |
| 4 | `BRIDGE_CHECK_TABLE` |
| 5 | `BRIDGE_CHECK_COLUMN` |
| 6 | `BRIDGE_CHECK_ROW` |
| 7 | `BRIDGE_CHECK_ID` |
| 8 | `BRIDGE_CHECK_KEPT` |
| 9 | `BRIDGE_CHECK_TOGGLE` |
| 10 | `BRIDGE_CHECK_OWNED` |
| 11 | `BRIDGE_CHECK_ARENA` |
| 12 | `BRIDGE_CHECK_SCRATCH` |
| 13 | `BRIDGE_CHECK_SIZE` |
| 14 | `BRIDGE_CHECK_QUERY` |
| 15 | `BRIDGE_CHECK_SPAN` |
| 16 | `BRIDGE_CHECK_OBSERVER` |
| 17 | `BRIDGE_CHECK_TRIGGER` |
| 18 | `BRIDGE_CHECK_START` |
| 19 | `BRIDGE_CHECK_SORT` |
| 20 | `BRIDGE_CHECK_SORTED` |
| 21 | `BRIDGE_CHECK_ACCESS` |
| 22 | `BRIDGE_CHECK_FIND` |
| 23 | `BRIDGE_CHECK_QUEUED` |
| 24 | `BRIDGE_CHECK_SCRATCH_FIND` |
| 25 | `BRIDGE_CHECK_SCRATCH_QUEUED` |
| 26 | `BRIDGE_CHECK_HOLDERS` |
| 27 | `BRIDGE_CHECK_CLONE` |
| 28 | `BRIDGE_CHECK_SCRATCH_HOLDERS` |
| 29 | `BRIDGE_CHECK_SCRATCH_CLONE` |
| 30 | `BRIDGE_CHECK_LISTED` |
| 31 | `BRIDGE_CHECK_RESIZE` |
| 32 | `BRIDGE_CHECK_LIST` |
| 33 | `BRIDGE_CHECK_SCRATCH_LIST` |
| 34 | `BRIDGE_CHECK_NO_LIST` |
| 35 | `BRIDGE_CHECK_HEAP` |
| 36 | `BRIDGE_CHECK_SEND` |
| 37 | `BRIDGE_CHECK_MESSAGE` |
| 38 | `BRIDGE_CHECK_REMOVED` |
| 39 | `BRIDGE_CHECK_KEY` |
| 40 | `BRIDGE_CHECK_BUFFER` |
| 41 | `BRIDGE_CHECK_PRIVATE` |
| 42 | `BRIDGE_CHECK_SCRATCH_ROOM` |

The last 3 checks are of BB-Wasm only. BB-Native has no own memory and no private memory apart, and its take of the scratch arena gives 0 when the arena is full:

| Name | When |
| --- | --- |
| `BUFFER` | The buffer of a column copy runs past the own memory of the module. |
| `PRIVATE` | A write to the private memory, or a copy into it or out of it, is outside the part of the module. |
| `SCRATCH_ROOM` | `bridge_take_scratch` or `bridge_lend` asks for more bytes than the scratch arena has left. |

# src/wasm_func.c

This file finds the exported functions of a module in the types of the module, with no instance.
The instance comes at the first call: `docs/intern/wasm_call.c.md`.

## Finding an export

`find_export` looks for the export of a name in the export list that `module_compile` kept.
`is_shaped` tells if a function type is `() -> i32`.
`check_export` refuses an export that is no function of that shape, and writes why when `err` gives room for it.
`instance_get_func` keeps a function of that name and shape, with the name of its export in the list.
If the instance is there, it finds the function in it at once.
`wasm_find_func` reads the export of the kept name from the instance, keeps its function, and deletes the extern.

## The cuts

4 defines of `src/wasm_inside.h` cut the checks of `instance_get_func`. Each works as `docs/intern/wasm_stack.c.md`, *The cuts*, states.
The rule `tests/rules/load_rules.c` has 1 row for each of the first 3, with that cut as its false. The text rule of `tests/rules/limits_rule.c` loads modules with and without an export with the cuts of the export text and of the find:

| Define | Cut |
| --- | --- |
| `WASM_CUT_SHAPE_PARAMS` | An export with parameters passes the shape check. |
| `WASM_CUT_SHAPE_RESULT` | A single result of each type passes the shape check. |
| `WASM_CUT_NO_EXPORT_TEXT` | A missing export gets the text of a wrong shape. |
| `WASM_CUT_EXPORT_FIND` | No export is found by its name. |
## Functions

| Function | Result |
| --- | --- |
| `instance_get_func` | Gives a kept exported `() -> i32` function, or null with `err`. |
| `wasm_find_func` | Finds a kept function in the instance. |

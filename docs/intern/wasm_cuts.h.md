# src/wasm_cuts.h

This private header makes a constant `bool` of each define `WASM_CUT_*`, and `src/wasm_inside.h` includes it.
It includes no other header, so a test can compile it alone for any target.
The defines, their test builds and the guard of `WASM_TEST_BUILD` are in `docs/intern/wasm_stack.c.md`, *The cuts*.

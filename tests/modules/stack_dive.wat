;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
;; The rule program gives the inputs through arg: 0 is the new stack pointer
;; of move, 1 is the depth of dive, 2 is the size of each frame of dive.
(module
  (import "bridge" "arg" (func $arg (param i32) (result i32)))
  (global $sp (export "__stack_pointer") (mut i32) (i32.const 1))
  (func (export "move") (result i32)
    (global.set $sp (call $arg (i32.const 0)))
    (i32.const 0))
  (func $down (param $n i32) (param $frame i32)
    (global.set $sp (i32.sub (global.get $sp) (local.get $frame)))
    (if (i32.eqz (local.get $n)) (then unreachable))
    (call $down (i32.sub (local.get $n) (i32.const 1)) (local.get $frame)))
  (func (export "dive") (result i32)
    (call $down (call $arg (i32.const 1)) (call $arg (i32.const 2)))
    (i32.const 0))
  (func (export "after") (result i32) (global.get $sp)))

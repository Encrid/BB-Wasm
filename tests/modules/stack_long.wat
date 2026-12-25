;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
(module
  (global $sp (export "__stack_pointer") (mut i64) (i64.const 1024))
  (func (export "init") (result i32) (i32.const 0))
  (func (export "fall") (result i32)
    (global.set $sp (i64.sub (global.get $sp) (i64.const 16)))
    unreachable)
  ;; 5 only when the stack pointer is back at its value before the trap.
  (func (export "after") (result i32)
    (select (i32.const 5) (i32.const 6)
      (i64.eq (global.get $sp) (i64.const 1024)))))

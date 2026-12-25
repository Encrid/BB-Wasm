;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
(module
  (global (mut i32) (i32.const 1024))
  (global i64 (i64.const 2))
  (global f32 (f32.const 3))
  (global f64 (f64.const 4))
  (global v128 (v128.const i32x4 1 2 3 4))
  (func (export "__stack_pointer") (result i32) (i32.const 5))
  (func (export "init") (result i32) (i32.const 0))
  (func (export "fall") (result i32) unreachable)
  (func (export "after") (result i32) (i32.const 5)))

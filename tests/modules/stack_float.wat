;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
(module
  (global (export "__stack_pointer") (mut f32) (f32.const 1024))
  (func (export "init") (result i32) (i32.const 0))
  (func (export "fall") (result i32) unreachable)
  (func (export "after") (result i32) (i32.const 5)))

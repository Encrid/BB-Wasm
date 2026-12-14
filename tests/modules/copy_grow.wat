;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
(module
  (memory (export "memory") 1)
  (global (export "mark") (mut i32) (i32.const 0))
  (func (export "init") (result i32)
    (drop (memory.grow (i32.const 3)))
    (global.set 0 (i32.const 9))
    (i32.const 0))
  (func (export "read") (result i32) (global.get 0)))

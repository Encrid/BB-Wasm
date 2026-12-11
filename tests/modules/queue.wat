;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
(module
  (import "bridge" "queued" (func $queued (param i32 i32) (result i32)))
  (func (export "init") (result i32) (call $queued (i32.const 0) (i32.const 0))))

;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
(module
  (import "bridge" "find" (func $find (param i32) (result i32)))
  (func (export "init") (result i32) (call $find (i32.const 0))))

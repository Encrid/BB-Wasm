;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
;;
;; The module of the nest rule. Each export whose name starts with "outer" or
;; "short" first calls the host entry "nest", which makes the inner calls.
;; A spin "until late" turns until the host entry "late" gives 1: the rule then
;; knows that the call ran past each limit that it had. A spin "for work"
;; turns 2^22 times, which needs more fuel than any work limit of the rule.
;; The export "pass" only calls the host entry "via": the rule calls it on an
;; instance of a module with no work limit, which then makes an inner call.
(module
  (import "bridge" "nest" (func $nest (param i32) (result i32)))
  (import "bridge" "late" (func $late (result i32)))
  (import "bridge" "via" (func $via (result i32)))

  (func $turns (param $turns i32)
    (local $n i32)
    (loop $again
      (local.set $n (i32.add (local.get $n) (i32.const 1)))
      (br_if $again (i32.lt_u (local.get $n) (local.get $turns)))))

  (func $until_late
    (local $n i32)
    (loop $again
      (local.set $n (i32.add (local.get $n) (i32.const 1)))
      (br_if $again (i32.and (local.get $n) (i32.const 0xFFFF)))
      (br_if $again (i32.eqz (call $late)))))

  (func (export "outer_time") (result i32)
    (drop (call $nest (i32.const 0)))
    (call $until_late)
    (i32.const 1))

  (func (export "outer_work") (result i32)
    (drop (call $nest (i32.const 0)))
    (call $turns (i32.const 0x400000))
    (i32.const 1))

  (func (export "short") (result i32)
    (drop (call $nest (i32.const 0)))
    (call $turns (i32.const 1000))
    (i32.const 1))

  (func (export "inner") (result i32)
    (call $turns (i32.const 1000))
    (i32.const 0))

  (func (export "spin_time") (result i32)
    (call $until_late)
    (i32.const 0))

  (func (export "pass") (result i32)
    (call $via))

  (func (export "spin_work") (result i32)
    (call $turns (i32.const 0x400000))
    (i32.const 0)))

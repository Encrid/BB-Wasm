;; Copyright (C) 2026 Enkrid
;;
;; Under the GNU Affero General Public License, version 3 only: see license.
(module
  (import "bridge" "shared" (memory $shared 1))
  (import "bridge" "private" (memory $private 1))
  (import "main" "memory" (memory $own 0))
  (import "bridge" "fail" (func $fail (param i32)))

  (func $check_access (param $slot i32) (param $need i32)
    (local $row i32)
    (local.set $row (i32.load $private (i32.const 128)))
    ;; cut idle
    (if (i32.eqz (local.get $row)) (then (return)))
    ;; cut end
    (if (i32.lt_u (i32.load8_u $private (i32.add (local.get $row) (local.get $slot)))
          (local.get $need))
      (then (call $fail (i32.const 21) (; ACCESS ;)) (unreachable))))
  (func $resolve (param $slot i32) (param $ab i64) (param $field i32)
        (param $width i32) (param $store i32) (result i32)
    (local $a i32) (local $b i32) (local $types i32) (local $tables i32)
    (local $kind i32) (local $stride i32) (local $base i32) (local $cell i32)
    (local.set $a (i32.wrap_i64 (i64.shr_u (local.get $ab) (i64.const 32))))
    (local.set $b (i32.wrap_i64 (local.get $ab)))
    (local.set $types (i32.load $private (i32.const 40)))
    ;; cut slot
    (if (i32.ge_u (local.get $slot) (local.get $types)) (then (call $fail (i32.const 1) (; SLOT ;)) (unreachable)))
    ;; cut end
    ;; cut grant need
    (call $check_access (local.get $slot) (i32.add (i32.const 1) (local.get $store)))
    ;;=need (call $check_access (local.get $slot) (i32.add (i32.const 2) (local.get $store)))
    ;; cut end
    (local.set $tables (i32.load $private (i32.const 44)))
    (local.set $stride (i32.load $private
      (i32.add (i32.load $private (i32.const 92)) (i32.mul (local.get $slot) (i32.const 4)))))
    ;; cut write
    (if (local.get $store)
      (then (if (i32.eqz (i32.load $private
              (i32.add (i32.load $private (i32.const 96)) (i32.mul (local.get $slot) (i32.const 4)))))
              (then (call $fail (i32.const 2) (; WRITE ;)) (unreachable)))))
    ;; cut end
    ;; cut field wrap field-edge first-field
    (if (i64.gt_u (i64.add (i64.extend_i32_u (local.get $field)) (i64.extend_i32_u (local.get $width)))
          (i64.extend_i32_u (local.get $stride)))
      (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;;=first-field (if (i64.gt_u (i64.add (i64.extend_i32_u (local.get $field)) (i64.extend_i32_u (local.get $width)))
    ;;=first-field       (i64.extend_i32_u (local.get $stride)))
    ;;=first-field   (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;;=first-field (if (i32.eqz (local.get $field)) (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;;=wrap (if (i32.gt_u (i32.add (local.get $field) (local.get $width)) (local.get $stride))
    ;;=wrap   (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;;=field-edge (if (i64.ge_u (i64.add (i64.extend_i32_u (local.get $field)) (i64.extend_i32_u (local.get $width)))
    ;;=field-edge       (i64.extend_i32_u (local.get $stride)))
    ;;=field-edge   (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;; cut end
    (local.set $kind (i32.load $private
      (i32.add (i32.load $private (i32.const 100)) (i32.mul (local.get $slot) (i32.const 4)))))
    ;; cut kind-table
    (if (i32.or (i32.eq (local.get $kind) (i32.const 1)) (i32.eq (local.get $kind) (i32.const 3)))
    ;;=kind-table (if (i32.eq (local.get $kind) (i32.const 3))
    ;; cut end
      (then
        ;; cut table
        (if (i32.ge_u (local.get $a) (local.get $tables)) (then (call $fail (i32.const 4) (; TABLE ;)) (unreachable)))
        ;; cut end
        (local.set $base (i32.load $private
          (i32.add (i32.load $private (i32.const 36))
            (i32.mul (i32.const 4)
              (i32.add (i32.mul (local.get $a) (local.get $types)) (local.get $slot))))))
        ;; cut base
        (if (i32.eqz (local.get $base)) (then (call $fail (i32.const 5) (; COLUMN ;)) (unreachable)))
        ;; cut end
        ;; cut row
        (if (i32.ge_u (local.get $b) (i32.load $shared
              (i32.add (i32.load $private (i32.const 84)) (i32.mul (local.get $a) (i32.const 4)))))
          (then (call $fail (i32.const 6) (; ROW ;)) (unreachable)))
        ;; cut end
        ;; cut cell-load cell-store
        (return (i32.add (local.get $base)
          (i32.add (i32.mul (local.get $b) (local.get $stride)) (local.get $field))))
        ;;=cell-load (return (i32.add (local.get $base)
        ;;=cell-load   (i32.add (i32.mul (i32.mul (local.get $b) (local.get $store)) (local.get $stride)) (local.get $field))))
        ;;=cell-store (return (i32.add (local.get $base)
        ;;=cell-store   (i32.add (i32.mul (i32.mul (local.get $b) (i32.eqz (local.get $store))) (local.get $stride)) (local.get $field))))
        ;; cut end
        ))
    (if (i32.eq (local.get $kind) (i32.const 5))
      (then
        (local.set $base (i32.load $private
          (i32.add (i32.load $private (i32.const 80)) (i32.mul (local.get $slot) (i32.const 4)))))
        ;; cut one
        (if (i32.eqz (local.get $base)) (then (call $fail (i32.const 8) (; KEPT ;)) (unreachable)))
        ;; cut end
        (return (i32.add (local.get $base) (local.get $field)))))
    (local.set $a (i32.wrap_i64 (local.get $ab)))
    (if (i64.eqz (local.get $ab)) (then (call $fail (i32.const 7) (; ID ;)) (unreachable)))
    ;; cut id-sparse id-direct
    (if (i32.ge_u (local.get $a) (i32.load $private (i32.const 52))) (then (call $fail (i32.const 7) (; ID ;)) (unreachable)))
    ;;=id-sparse (if (i32.and (i32.eq (local.get $kind) (i32.const 4))
    ;;=id-sparse       (i32.ge_u (local.get $a) (i32.load $private (i32.const 52))))
    ;;=id-sparse   (then (call $fail (i32.const 7) (; ID ;)) (unreachable)))
    ;;=id-direct (if (i32.and (i32.eq (local.get $kind) (i32.const 2))
    ;;=id-direct       (i32.ge_u (local.get $a) (i32.load $private (i32.const 52))))
    ;;=id-direct   (then (call $fail (i32.const 7) (; ID ;)) (unreachable)))
    ;; cut end
    (if (i32.ne (i32.load $shared (i32.add (i32.add (i32.load $private (i32.const 48))
            (i32.mul (local.get $a) (i32.const 12))) (i32.const 8)))
          (i32.wrap_i64 (i64.shr_u (local.get $ab) (i64.const 32))))
      (then (call $fail (i32.const 7) (; ID ;)) (unreachable)))
    (local.set $base (i32.load $private
      (i32.add (i32.load $private (i32.const 80)) (i32.mul (local.get $slot) (i32.const 4)))))
    ;; cut sparse
    (if (i32.eq (local.get $kind) (i32.const 2))
      (then
        (local.set $cell (i32.load $shared
          (i32.add (local.get $base) (i32.mul (local.get $a) (i32.const 4)))))
        (if (i32.eqz (local.get $cell)) (then (call $fail (i32.const 8) (; KEPT ;)) (unreachable)))
        (return (i32.add (local.get $cell) (local.get $field)))))
    ;; cut end
    ;; cut direct
    (if (i32.eq (local.get $kind) (i32.const 4))
      (then
        (if (i32.eqz (i32.and (i32.wrap_i64 (i64.shr_u
              (i64.load $shared (i32.add (i32.load $shared (i32.sub (local.get $base) (i32.const 16)))
                (i32.mul (i32.shr_u (local.get $a) (i32.const 6)) (i32.const 8))))
              (i64.extend_i32_u (i32.and (local.get $a) (i32.const 63))))) (i32.const 1)))
          (then (call $fail (i32.const 8) (; KEPT ;)) (unreachable)))
        (return (i32.add (local.get $base)
          (i32.add (i32.mul (local.get $a) (local.get $stride)) (local.get $field))))))
    ;; cut end
    ;; cut store
    (call $fail (i32.const 8) (; KEPT ;)) (unreachable))
    ;;=store (call $fail (i32.const 0) (; UNKNOWN ;)) (unreachable))
    ;; cut end

  (func (export "acc_get_i8")  (param $slot i32)(param $ab i64)(param $field i32)(result i32)
    (i32.load8_s  $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 1)(i32.const 0))))
  (func (export "acc_get_u8")  (param $slot i32)(param $ab i64)(param $field i32)(result i32)
    (i32.load8_u  $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 1)(i32.const 0))))
  (func (export "acc_get_i16") (param $slot i32)(param $ab i64)(param $field i32)(result i32)
    (i32.load16_s $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 2)(i32.const 0))))
  (func (export "acc_get_u16") (param $slot i32)(param $ab i64)(param $field i32)(result i32)
    (i32.load16_u $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 2)(i32.const 0))))
  (func (export "acc_get_32")  (param $slot i32)(param $ab i64)(param $field i32)(result i32)
    (i32.load     $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 4)(i32.const 0))))
  (func (export "acc_get_64")  (param $slot i32)(param $ab i64)(param $field i32)(result i64)
    (i64.load     $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 8)(i32.const 0))))
  (func (export "acc_get_f32") (param $slot i32)(param $ab i64)(param $field i32)(result f32)
    (f32.load     $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 4)(i32.const 0))))
  (func (export "acc_get_f64") (param $slot i32)(param $ab i64)(param $field i32)(result f64)
    (f64.load     $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 8)(i32.const 0))))
  (func (export "acc_set_8")   (param $slot i32)(param $ab i64)(param $field i32)(param $v i32)
    (i32.store8  $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 1)(i32.const 1)) (local.get $v)))
  (func (export "acc_set_16")  (param $slot i32)(param $ab i64)(param $field i32)(param $v i32)
    (i32.store16 $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 2)(i32.const 1)) (local.get $v)))
  (func (export "acc_set_32")  (param $slot i32)(param $ab i64)(param $field i32)(param $v i32)
    (i32.store   $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 4)(i32.const 1)) (local.get $v)))
  (func (export "acc_set_64")  (param $slot i32)(param $ab i64)(param $field i32)(param $v i64)
    (i64.store   $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 8)(i32.const 1)) (local.get $v)))
  (func (export "acc_set_f32") (param $slot i32)(param $ab i64)(param $field i32)(param $v f32)
    (f32.store   $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 4)(i32.const 1)) (local.get $v)))
  (func (export "acc_set_f64") (param $slot i32)(param $ab i64)(param $field i32)(param $v f64)
    (f64.store   $shared (call $resolve (local.get $slot)(local.get $ab)(local.get $field)(i32.const 8)(i32.const 1)) (local.get $v)))

  (func $column (param $span i32) (param $buffer i32) (param $store i32) (result i32)
    (local $slot i32) (local $table i32) (local $first i32) (local $count i32)
    (local $field i32) (local $width i32) (local $types i32) (local $stride i32)
    (local $kind i32) (local $base i32)
    (local.set $slot (i32.load $own (local.get $span)))
    (local.set $table (i32.load $own offset=4 (local.get $span)))
    (local.set $first (i32.load $own offset=8 (local.get $span)))
    (local.set $count (i32.load $own offset=12 (local.get $span)))
    (local.set $field (i32.load $own offset=16 (local.get $span)))
    (local.set $width (i32.load $own offset=20 (local.get $span)))
    (local.set $types (i32.load $private (i32.const 40)))
    ;; cut c-slot c-slot-edge
    (if (i32.ge_u (local.get $slot) (local.get $types)) (then (call $fail (i32.const 1) (; SLOT ;)) (unreachable)))
    ;;=c-slot-edge (if (i32.ge_u (i32.add (local.get $slot) (i32.const 1)) (local.get $types))
    ;;=c-slot-edge   (then (call $fail (i32.const 1) (; SLOT ;)) (unreachable)))
    ;; cut end
    ;; cut c-grant c-need
    (call $check_access (local.get $slot) (i32.add (i32.const 1) (local.get $store)))
    ;;=c-need (call $check_access (local.get $slot) (i32.add (i32.const 2) (local.get $store)))
    ;; cut end
    ;; cut c-write
    (if (local.get $store)
      (then (if (i32.eqz (i32.load $private
              (i32.add (i32.load $private (i32.const 96)) (i32.mul (local.get $slot) (i32.const 4)))))
              (then (call $fail (i32.const 2) (; WRITE ;)) (unreachable)))))
    ;; cut end
    (local.set $stride (call $stride_of (local.get $slot)))
    ;; cut c-field c-wrap c-field-edge c-first-field
    (if (i64.gt_u (i64.add (i64.extend_i32_u (local.get $field)) (i64.extend_i32_u (local.get $width)))
          (i64.extend_i32_u (local.get $stride)))
      (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;;=c-first-field (if (i64.gt_u (i64.add (i64.extend_i32_u (local.get $field)) (i64.extend_i32_u (local.get $width)))
    ;;=c-first-field       (i64.extend_i32_u (local.get $stride)))
    ;;=c-first-field   (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;;=c-first-field (if (i32.eqz (local.get $field)) (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;;=c-wrap (if (i32.gt_u (i32.add (local.get $field) (local.get $width)) (local.get $stride))
    ;;=c-wrap   (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;;=c-field-edge (if (i64.ge_u (i64.add (i64.extend_i32_u (local.get $field)) (i64.extend_i32_u (local.get $width)))
    ;;=c-field-edge       (i64.extend_i32_u (local.get $stride)))
    ;;=c-field-edge   (then (call $fail (i32.const 3) (; FIELD ;)) (unreachable)))
    ;; cut end
    (local.set $kind (i32.load $private
      (i32.add (i32.load $private (i32.const 100)) (i32.mul (local.get $slot) (i32.const 4)))))
    ;; cut c-kind c-kind-table c-kind-toggle
    (if (i32.and (i32.ne (local.get $kind) (i32.const 1)) (i32.ne (local.get $kind) (i32.const 3)))
      (then (call $fail (i32.const 5) (; COLUMN ;)) (unreachable)))
    ;;=c-kind-table (if (i32.ne (local.get $kind) (i32.const 3)) (then (call $fail (i32.const 5) (; COLUMN ;)) (unreachable)))
    ;;=c-kind-toggle (if (i32.ne (local.get $kind) (i32.const 1)) (then (call $fail (i32.const 5) (; COLUMN ;)) (unreachable)))
    ;; cut end
    ;; cut c-table c-table-edge
    (if (i32.ge_u (local.get $table) (i32.load $private (i32.const 44))) (then (call $fail (i32.const 4) (; TABLE ;)) (unreachable)))
    ;;=c-table-edge (if (i32.ge_u (i32.add (local.get $table) (i32.const 1)) (i32.load $private (i32.const 44)))
    ;;=c-table-edge   (then (call $fail (i32.const 4) (; TABLE ;)) (unreachable)))
    ;; cut end
    (local.set $base (i32.load $private
      (i32.add (i32.load $private (i32.const 36))
        (i32.mul (i32.const 4)
          (i32.add (i32.mul (local.get $table) (local.get $types)) (local.get $slot))))))
    ;; cut c-base c-base-inverted
    (if (i32.eqz (local.get $base)) (then (call $fail (i32.const 5) (; COLUMN ;)) (unreachable)))
    ;;=c-base-inverted (if (i32.eqz (local.get $base)) (then (call $fail (i32.const 5) (; COLUMN ;)) (unreachable)))
    ;;=c-base-inverted (if (local.get $base) (then (call $fail (i32.const 5) (; COLUMN ;)) (unreachable)))
    ;; cut end
    ;; cut c-row c-row-edge
    (if (i64.gt_u (i64.add (i64.extend_i32_u (local.get $first)) (i64.extend_i32_u (local.get $count)))
          (i64.extend_i32_u (call $table_rows (local.get $table))))
      (then (call $fail (i32.const 6) (; ROW ;)) (unreachable)))
    ;;=c-row-edge (if (i64.ge_u (i64.add (i64.extend_i32_u (local.get $first)) (i64.extend_i32_u (local.get $count)))
    ;;=c-row-edge       (i64.extend_i32_u (call $table_rows (local.get $table))))
    ;;=c-row-edge   (then (call $fail (i32.const 6) (; ROW ;)) (unreachable)))
    ;; cut end
    ;; cut c-own c-own-edge
    (if (i64.gt_u (i64.add (i64.extend_i32_u (local.get $buffer))
            (i64.mul (i64.extend_i32_u (local.get $count)) (i64.extend_i32_u (local.get $width))))
          (i64.shl (i64.extend_i32_u (memory.size $own)) (i64.const 16)))
      (then (call $fail (i32.const 40) (; BUFFER ;)) (unreachable)))
    ;;=c-own-edge (if (i64.ge_u (i64.add (i64.extend_i32_u (local.get $buffer))
    ;;=c-own-edge         (i64.mul (i64.extend_i32_u (local.get $count)) (i64.extend_i32_u (local.get $width))))
    ;;=c-own-edge       (i64.shl (i64.extend_i32_u (memory.size $own)) (i64.const 16)))
    ;;=c-own-edge   (then (call $fail (i32.const 40) (; BUFFER ;)) (unreachable)))
    ;; cut end
    ;; cut c-first-row
    (local.set $base (i32.add (local.get $base) (i32.mul (local.get $first) (local.get $stride))))
    ;; cut end
    (i32.add (local.get $base) (local.get $field)))
  (func $stride_of (param $slot i32) (result i32)
    (i32.load $private
      (i32.add (i32.load $private (i32.const 92)) (i32.mul (local.get $slot) (i32.const 4)))))
  (func (export "acc_column_get") (param $span i32) (param $to i32)
    (local $at i32) (local $width i32) (local $stride i32) (local $end i32) (local $k i32)
    (local.set $at (call $column (local.get $span) (local.get $to) (i32.const 0)))
    (local.set $width (i32.load $own offset=20 (local.get $span)))
    (local.set $stride (call $stride_of (i32.load $own (local.get $span))))
    (local.set $end (i32.add (local.get $to)
      (i32.mul (i32.load $own offset=12 (local.get $span)) (local.get $width))))
    ;; cut g-one g-wide
    (if (i32.eq (local.get $width) (local.get $stride))
      (then (memory.copy $own $shared (local.get $to) (local.get $at)
          (i32.sub (local.get $end) (local.get $to)))
        (return)))
    ;;=g-one (if (i32.eq (local.get $width) (local.get $stride))
    ;;=g-one   (then (memory.copy $own $shared (local.get $to) (local.get $at) (local.get $width))
    ;;=g-one     (return)))
    ;;=g-wide (if (i32.le_u (local.get $width) (local.get $stride))
    ;;=g-wide   (then (memory.copy $own $shared (local.get $to) (local.get $at)
    ;;=g-wide       (i32.sub (local.get $end) (local.get $to)))
    ;;=g-wide     (return)))
    ;; cut end
    (block $done
      (loop $row
        (br_if $done (i32.ge_u (local.get $to) (local.get $end)))
        (local.set $k (i32.const 0))
        (block $words
          (loop $word
            (br_if $words (i32.gt_u (i32.add (local.get $k) (i32.const 4)) (local.get $width)))
            (i32.store $own (i32.add (local.get $to) (local.get $k))
              (i32.load $shared (i32.add (local.get $at) (local.get $k))))
            (local.set $k (i32.add (local.get $k) (i32.const 4)))
            (br $word)))
        ;; cut g-tail
        (block $bytes
          (loop $byte
            (br_if $bytes (i32.ge_u (local.get $k) (local.get $width)))
            (i32.store8 $own (i32.add (local.get $to) (local.get $k))
              (i32.load8_u $shared (i32.add (local.get $at) (local.get $k))))
            (local.set $k (i32.add (local.get $k) (i32.const 1)))
            (br $byte)))
        ;; cut end
        (local.set $to (i32.add (local.get $to) (local.get $width)))
        ;; cut g-stride
        (local.set $at (i32.add (local.get $at) (local.get $stride)))
        ;;=g-stride (local.set $at (i32.add (local.get $at) (local.get $width)))
        ;; cut end
        (br $row))))
  (func (export "acc_column_set") (param $span i32) (param $from i32)
    (local $at i32) (local $width i32) (local $stride i32) (local $end i32) (local $k i32)
    (local.set $at (call $column (local.get $span) (local.get $from) (i32.const 1)))
    (local.set $width (i32.load $own offset=20 (local.get $span)))
    (local.set $stride (call $stride_of (i32.load $own (local.get $span))))
    (local.set $end (i32.add (local.get $from)
      (i32.mul (i32.load $own offset=12 (local.get $span)) (local.get $width))))
    ;; cut s-one s-wide
    (if (i32.eq (local.get $width) (local.get $stride))
      (then (memory.copy $shared $own (local.get $at) (local.get $from)
          (i32.sub (local.get $end) (local.get $from)))
        (return)))
    ;;=s-one (if (i32.eq (local.get $width) (local.get $stride))
    ;;=s-one   (then (memory.copy $shared $own (local.get $at) (local.get $from) (local.get $width))
    ;;=s-one     (return)))
    ;;=s-wide (if (i32.le_u (local.get $width) (local.get $stride))
    ;;=s-wide   (then (memory.copy $shared $own (local.get $at) (local.get $from)
    ;;=s-wide       (i32.sub (local.get $end) (local.get $from)))
    ;;=s-wide     (return)))
    ;; cut end
    (block $done
      (loop $row
        (br_if $done (i32.ge_u (local.get $from) (local.get $end)))
        (local.set $k (i32.const 0))
        (block $words
          (loop $word
            (br_if $words (i32.gt_u (i32.add (local.get $k) (i32.const 4)) (local.get $width)))
            (i32.store $shared (i32.add (local.get $at) (local.get $k))
              (i32.load $own (i32.add (local.get $from) (local.get $k))))
            (local.set $k (i32.add (local.get $k) (i32.const 4)))
            (br $word)))
        ;; cut s-tail
        (block $bytes
          (loop $byte
            (br_if $bytes (i32.ge_u (local.get $k) (local.get $width)))
            (i32.store8 $shared (i32.add (local.get $at) (local.get $k))
              (i32.load8_u $own (i32.add (local.get $from) (local.get $k))))
            (local.set $k (i32.add (local.get $k) (i32.const 1)))
            (br $byte)))
        ;; cut end
        (local.set $from (i32.add (local.get $from) (local.get $width)))
        ;; cut s-stride
        (local.set $at (i32.add (local.get $at) (local.get $stride)))
        ;;=s-stride (local.set $at (i32.add (local.get $at) (local.get $width)))
        ;; cut end
        (br $row))))

  (func $place (param $slot i32) (param $ab i64) (param $field i32) (param $store i32)
        (param $what i32) (result i32)
    (local $head i32) (local $rec i32) (local $n i32) (local $k i32) (local $kind i32)
    (local $e i32) (local $cell i32) (local $at i32) (local $room i32) (local $item i32)
    (local $count i32)
    (local.set $head (call $resolve (local.get $slot) (local.get $ab) (local.get $field)
      (i32.const 8) (local.get $store)))
    (local.set $rec (i32.load $private
      (i32.add (i32.load $private (i32.const 144)) (i32.mul (local.get $slot) (i32.const 4)))))
    (if (i32.eqz (local.get $rec)) (then (call $fail (i32.const 34) (; NO_LIST ;)) (unreachable)))
    (local.set $n (i32.load $shared (local.get $rec)))
    (block $found
      (loop $next
        (if (i32.ge_u (local.get $k) (local.get $n)) (then (call $fail (i32.const 34) (; NO_LIST ;)) (unreachable)))
        (br_if $found (i32.eq (local.get $field) (i32.load $shared
          (i32.add (local.get $rec) (i32.add (i32.const 8) (i32.mul (local.get $k) (i32.const 16)))))))
        (local.set $k (i32.add (local.get $k) (i32.const 1)))
        (br $next)))
    (local.set $kind (i32.load $private
      (i32.add (i32.load $private (i32.const 100)) (i32.mul (local.get $slot) (i32.const 4)))))
    (local.set $e (i32.wrap_i64 (local.get $ab)))
    (if (i32.or (i32.eq (local.get $kind) (i32.const 1)) (i32.eq (local.get $kind) (i32.const 3)))
      (then (local.set $e (i32.load $shared (i32.add (i32.load $shared
          (i32.add (i32.load $private (i32.const 88))
            (i32.mul (i32.wrap_i64 (i64.shr_u (local.get $ab) (i64.const 32))) (i32.const 4))))
        (i32.mul (local.get $e) (i32.const 8)))))))
    (if (i32.eq (local.get $kind) (i32.const 5)) (then (local.set $e (i32.const 0))))
    (local.set $cell (i32.add (i32.load $shared (i32.add (local.get $rec) (i32.const 4)))
      (i32.mul (i32.const 8) (i32.add (i32.mul (local.get $e) (local.get $n)) (local.get $k)))))
    (local.set $at (i32.load $shared (local.get $cell)))
    (local.set $room (i32.load $shared (i32.add (local.get $cell) (i32.const 4))))
    (local.set $item (i32.load $shared
      (i32.add (local.get $rec) (i32.add (i32.const 12) (i32.mul (local.get $k) (i32.const 16))))))
    (local.set $count (i32.load $shared (i32.add (local.get $head) (i32.const 4))))
    (if (i32.gt_u (local.get $count) (local.get $room)) (then (local.set $count (local.get $room))))
    (if (i32.eqz (local.get $at))
      (then (local.set $at (i32.add (local.get $head) (i32.const 8))))
      (else (if (i32.or (i32.lt_u (local.get $at) (i32.load $private (i32.const 136)))
              (i64.gt_u (i64.add (i64.extend_i32_u (local.get $at))
                  (i64.mul (i64.extend_i32_u (local.get $room)) (i64.extend_i32_u (local.get $item))))
                (i64.extend_i32_u (i32.load $private (i32.const 140)))))
          (then (call $fail (i32.const 35) (; HEAP ;)) (unreachable)))))
    (if (i32.eq (local.get $what) (i32.const 1)) (then (return (local.get $count))))
    (if (i32.eq (local.get $what) (i32.const 2)) (then (return (local.get $room))))
    (if (i32.eq (local.get $what) (i32.const 3)) (then (return (local.get $item))))
    (local.get $at))
  (func $item_at (param $slot i32) (param $ab i64) (param $field i32) (param $store i32)
        (param $i i32) (result i32)
    (if (i32.ge_u (local.get $i)
          (call $place (local.get $slot) (local.get $ab) (local.get $field) (local.get $store) (i32.const 2)))
      (then (call $fail (i32.const 32) (; LIST ;)) (unreachable)))
    (i32.add (call $place (local.get $slot) (local.get $ab) (local.get $field) (local.get $store) (i32.const 0))
      (i32.mul (local.get $i)
        (call $place (local.get $slot) (local.get $ab) (local.get $field) (local.get $store) (i32.const 3)))))
  (func (export "acc_list_count") (param $slot i32) (param $ab i64) (param $field i32) (result i32)
    (call $place (local.get $slot) (local.get $ab) (local.get $field) (i32.const 0) (i32.const 1)))
  (func (export "acc_list_room") (param $slot i32) (param $ab i64) (param $field i32) (result i32)
    (call $place (local.get $slot) (local.get $ab) (local.get $field) (i32.const 0) (i32.const 2)))
  (func (export "acc_list_get") (param $slot i32) (param $ab i64) (param $field i32) (param $to i64)
    (memory.copy $own $shared (i32.wrap_i64 (i64.shr_u (local.get $to) (i64.const 32)))
      (call $item_at (local.get $slot) (local.get $ab) (local.get $field) (i32.const 0)
        (i32.wrap_i64 (local.get $to)))
      (call $place (local.get $slot) (local.get $ab) (local.get $field) (i32.const 0) (i32.const 3))))
  (func (export "acc_list_set") (param $slot i32) (param $ab i64) (param $field i32) (param $from i64)
    (memory.copy $shared $own
      (call $item_at (local.get $slot) (local.get $ab) (local.get $field) (i32.const 1)
        (i32.wrap_i64 (local.get $from)))
      (i32.wrap_i64 (i64.shr_u (local.get $from) (i64.const 32)))
      (call $place (local.get $slot) (local.get $ab) (local.get $field) (i32.const 1) (i32.const 3))))
  (func (export "acc_list_copy") (param $slot i32) (param $ab i64) (param $field i32) (param $to i32)
    (memory.copy $own $shared (local.get $to)
      (call $place (local.get $slot) (local.get $ab) (local.get $field) (i32.const 0) (i32.const 0))
      (i32.mul
        (call $place (local.get $slot) (local.get $ab) (local.get $field) (i32.const 0) (i32.const 1))
        (call $place (local.get $slot) (local.get $ab) (local.get $field) (i32.const 0) (i32.const 3)))))

  (func (export "acc_get_location") (param $id i64) (result i64)
    (local $index i32) (local $rec i32)
    (local.set $index (i32.wrap_i64 (local.get $id)))
    ;; cut loc-index
    (if (i32.ge_u (local.get $index) (i32.load $private (i32.const 52)))
      (then (return (i64.const -1))))
    ;; cut end
    (local.set $rec (i32.add (i32.load $private (i32.const 48))
      (i32.mul (local.get $index) (i32.const 12))))
    ;; cut loc-generation
    (if (i32.ne (i32.load $shared (i32.add (local.get $rec) (i32.const 8)))
                (i32.wrap_i64 (i64.shr_u (local.get $id) (i64.const 32))))
      (then (return (i64.const -1))))
    ;; cut end
    ;; cut loc-found
    (i64.or (i64.shl (i64.extend_i32_u (i32.load $shared (local.get $rec))) (i64.const 32))
            (i64.extend_i32_u (i32.load $shared (i32.add (local.get $rec) (i32.const 4))))))
    ;;=loc-found (i64.const -1))
    ;; cut end

  (func (export "acc_get_entity") (param $table i32) (param $row i32) (result i64)
    (if (i32.ge_u (local.get $table) (i32.load $private (i32.const 44))) (then (call $fail (i32.const 4) (; TABLE ;)) (unreachable)))
    ;; cut e-row e-row-edge
    (if (i32.ge_u (local.get $row) (i32.load $shared
          (i32.add (i32.load $private (i32.const 84)) (i32.mul (local.get $table) (i32.const 4)))))
      (then (call $fail (i32.const 6) (; ROW ;)) (unreachable)))
    ;;=e-row-edge (if (i32.ge_u (i32.add (local.get $row) (i32.const 1)) (i32.load $shared
    ;;=e-row-edge       (i32.add (i32.load $private (i32.const 84)) (i32.mul (local.get $table) (i32.const 4)))))
    ;;=e-row-edge   (then (call $fail (i32.const 6) (; ROW ;)) (unreachable)))
    ;; cut end
    ;; cut entity
    (i64.load $shared (i32.add (i32.load $shared
          (i32.add (i32.load $private (i32.const 88)) (i32.mul (local.get $table) (i32.const 4))))
        (i32.mul (local.get $row) (i32.const 8)))))
    ;;=entity (i64.load $shared (i32.load $shared
    ;;=entity       (i32.add (i32.load $private (i32.const 88)) (i32.mul (local.get $table) (i32.const 4))))))
    ;; cut end

  (func (export "acc_get_rows") (param $table i32) (result i32)
    ;; cut rows-table
    (if (i32.ge_u (local.get $table) (i32.load $private (i32.const 44))) (then (call $fail (i32.const 4) (; TABLE ;)) (unreachable)))
    ;; cut end
    ;; cut rows-count
    (i32.load $shared
      (i32.add (i32.load $private (i32.const 84)) (i32.mul (local.get $table) (i32.const 4)))))
    ;;=rows-count (i32.const 0))
    ;; cut end

  (func (export "acc_has") (param $slot i32) (param $id i32) (result i32)
    (local $kind i32) (local $base i32)
    (if (i32.ge_u (local.get $slot) (i32.load $private (i32.const 40))) (then (return (i32.const 0))))
    (local.set $kind (i32.load $private
      (i32.add (i32.load $private (i32.const 100)) (i32.mul (local.get $slot) (i32.const 4)))))
    (if (i32.eq (local.get $kind) (i32.const 5))
      (then (return (i32.ne (i32.load $private
        (i32.add (i32.load $private (i32.const 80)) (i32.mul (local.get $slot) (i32.const 4))))
        (i32.const 0)))))
    (if (i32.ge_u (local.get $id) (i32.load $private (i32.const 52))) (then (return (i32.const 0))))
    (local.set $base (i32.load $private
      (i32.add (i32.load $private (i32.const 80)) (i32.mul (local.get $slot) (i32.const 4)))))
    (if (i32.eq (local.get $kind) (i32.const 2))
      (then (return (i32.ne (i32.load $shared
        (i32.add (local.get $base) (i32.mul (local.get $id) (i32.const 4)))) (i32.const 0)))))
    (if (i32.eq (local.get $kind) (i32.const 4))
      (then (return (i32.and (i32.wrap_i64 (i64.shr_u
        (i64.load $shared (i32.add (i32.load $shared (i32.sub (local.get $base) (i32.const 16)))
          (i32.mul (i32.shr_u (local.get $id) (i32.const 6)) (i32.const 8))))
        (i64.extend_i32_u (i32.and (local.get $id) (i32.const 63))))) (i32.const 1)))))
    ;; cut has-store
    (i32.const 0))
    ;;=has-store (i32.const 1))
    ;; cut end

  (func $toggle_column (param $slot i32) (param $table i32) (param $need i32) (result i32)
    (local $types i32) (local $base i32)
    (local.set $types (i32.load $private (i32.const 40)))
    (if (i32.ge_u (local.get $slot) (local.get $types)) (then (call $fail (i32.const 1) (; SLOT ;)) (unreachable)))
    (call $check_access (local.get $slot) (local.get $need))
    (if (i32.eq (local.get $need) (i32.const 2))
      (then (if (i32.eqz (i32.load $private
              (i32.add (i32.load $private (i32.const 96)) (i32.mul (local.get $slot) (i32.const 4)))))
              (then (call $fail (i32.const 2) (; WRITE ;)) (unreachable)))))
    (if (i32.ne (i32.load $private
          (i32.add (i32.load $private (i32.const 100)) (i32.mul (local.get $slot) (i32.const 4))))
          (i32.const 3))
      (then (call $fail (i32.const 9) (; TOGGLE ;)) (unreachable)))
    (if (i32.ge_u (local.get $table) (i32.load $private (i32.const 44))) (then (call $fail (i32.const 4) (; TABLE ;)) (unreachable)))
    (local.set $base (i32.load $private
      (i32.add (i32.load $private (i32.const 36))
        (i32.mul (i32.const 4)
          (i32.add (i32.mul (local.get $table) (local.get $types)) (local.get $slot))))))
    (if (i32.eqz (local.get $base)) (then (call $fail (i32.const 5) (; COLUMN ;)) (unreachable)))
    (local.get $base))
  (func $table_rows (param $table i32) (result i32)
    (i32.load $shared
      (i32.add (i32.load $private (i32.const 84)) (i32.mul (local.get $table) (i32.const 4)))))
  (func $toggle_bits (param $slot i32) (param $table i32) (param $row i32) (param $need i32)
        (result i32)
    (local $base i32)
    (local.set $base (call $toggle_column (local.get $slot) (local.get $table) (local.get $need)))
    ;; cut t-row
    (if (i32.ge_u (local.get $row) (call $table_rows (local.get $table))) (then (call $fail (i32.const 6) (; ROW ;)) (unreachable)))
    ;; cut end
    (i32.add (i32.load $shared (i32.sub (local.get $base) (i32.const 16)))
      (i32.mul (i32.shr_u (local.get $row) (i32.const 6)) (i32.const 8))))
  (func (export "acc_next_on") (param $slot i32) (param $table i32) (param $row i32) (result i32)
    (local $base i32) (local $rows i32) (local $count i32) (local $bits i32) (local $word i64)
    (local.set $base (call $toggle_column (local.get $slot) (local.get $table) (i32.const 1)))
    (local.set $rows (call $table_rows (local.get $table)))
    (if (i32.ge_u (local.get $row) (local.get $rows)) (then (return (local.get $rows))))
    (local.set $count (i32.load $shared (i32.sub (local.get $base) (i32.const 12))))
    (if (i32.eqz (local.get $count)) (then (return (local.get $rows))))
    (if (i32.eq (local.get $count) (local.get $rows)) (then (return (local.get $row))))
    (local.set $bits (i32.load $shared (i32.sub (local.get $base) (i32.const 16))))
    (loop $next
      (local.set $word (i64.shr_u
        (i64.load $shared (i32.add (local.get $bits)
          (i32.mul (i32.shr_u (local.get $row) (i32.const 6)) (i32.const 8))))
        (i64.extend_i32_u (i32.and (local.get $row) (i32.const 63)))))
      (if (i64.ne (local.get $word) (i64.const 0))
        (then (local.set $row (i32.add (local.get $row) (i32.wrap_i64 (i64.ctz (local.get $word)))))
          (return (select (local.get $row) (local.get $rows)
            (i32.lt_u (local.get $row) (local.get $rows))))))
      (local.set $row (i32.add (i32.or (local.get $row) (i32.const 63)) (i32.const 1)))
      (br_if $next (i32.lt_u (local.get $row) (local.get $rows))))
    (local.get $rows))
  (func (export "acc_is_on") (param $slot i32) (param $table i32) (param $row i32) (result i32)
    ;; cut bit
    (i32.and (i32.wrap_i64 (i64.shr_u
      (i64.load $shared (call $toggle_bits (local.get $slot) (local.get $table) (local.get $row) (i32.const 1)))
      (i64.extend_i32_u (i32.and (local.get $row) (i32.const 63))))) (i32.const 1)))
    ;;=bit (i32.and (i32.wrap_i64
    ;;=bit   (i64.load $shared (call $toggle_bits (local.get $slot) (local.get $table) (local.get $row) (i32.const 1))))
    ;;=bit   (i32.const 1)))
    ;; cut end
  (func (export "acc_set_toggle") (param $slot i32) (param $table i32) (param $row i32) (param $on i32)
    (local $base i32) (local $at i32) (local $word i64) (local $bit i64) (local $was i32)
    ;; cut t-order
    ;;=t-order (if (i32.eqz (i32.load $private
    ;;=t-order       (i32.add (i32.load $private (i32.const 96)) (i32.mul (local.get $slot) (i32.const 4)))))
    ;;=t-order   (then (call $fail (i32.const 2) (; WRITE ;)) (unreachable)))
    ;; cut end
    (local.set $base (call $toggle_column (local.get $slot) (local.get $table) (i32.const 2)))
    (if (i32.ge_u (local.get $row) (call $table_rows (local.get $table))) (then (call $fail (i32.const 6) (; ROW ;)) (unreachable)))
    (local.set $at (i32.add (i32.load $shared (i32.sub (local.get $base) (i32.const 16)))
      (i32.mul (i32.shr_u (local.get $row) (i32.const 6)) (i32.const 8))))
    (local.set $bit (i64.shl (i64.const 1) (i64.extend_i32_u (i32.and (local.get $row) (i32.const 63)))))
    (local.set $word (i64.load $shared (local.get $at)))
    (local.set $was (i64.ne (i64.and (local.get $word) (local.get $bit)) (i64.const 0)))
    ;; cut same
    (if (i32.eq (local.get $was) (i32.ne (local.get $on) (i32.const 0))) (then (return)))
    ;; cut end
    ;; cut flip
    (i64.store $shared (local.get $at) (i64.xor (local.get $word) (local.get $bit)))
    ;; cut end
    (i32.store $shared (i32.sub (local.get $base) (i32.const 12))
      (i32.add (i32.load $shared (i32.sub (local.get $base) (i32.const 12)))
        (select (i32.const -1) (i32.const 1) (local.get $was)))))

  (func (export "acc_get_own_32") (param i32) (result i32) (i32.load $private (local.get 0)))
  (func (export "acc_get_own_64") (param i32) (result i64) (i64.load $private (local.get 0)))
  (func (export "acc_set_own_32") (param $at i32) (param $v i32)
    ;; cut o-top o-width o-top-edge o-wrap
    (if (i32.or
          (i64.gt_u (i64.add (i64.extend_i32_u (local.get $at)) (i64.const 4)) (i64.load32_u $private (i32.const 32)))
          (i32.and (i32.lt_u (local.get $at) (i32.load $private (i32.const 4)))
            (i32.and (i32.ne (local.get $at) (i32.const 12)) (i32.ne (local.get $at) (i32.const 24)))))
      (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=o-top (if (i32.and (i32.lt_u (local.get $at) (i32.load $private (i32.const 4)))
    ;;=o-top       (i32.and (i32.ne (local.get $at) (i32.const 12)) (i32.ne (local.get $at) (i32.const 24))))
    ;;=o-top   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=o-width (if (i32.or
    ;;=o-width       (i64.gt_u (i64.add (i64.extend_i32_u (local.get $at)) (i64.const 1)) (i64.load32_u $private (i32.const 32)))
    ;;=o-width       (i32.and (i32.lt_u (local.get $at) (i32.load $private (i32.const 4)))
    ;;=o-width         (i32.and (i32.ne (local.get $at) (i32.const 12)) (i32.ne (local.get $at) (i32.const 24)))))
    ;;=o-width   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=o-top-edge (if (i32.or
    ;;=o-top-edge       (i64.ge_u (i64.add (i64.extend_i32_u (local.get $at)) (i64.const 4)) (i64.load32_u $private (i32.const 32)))
    ;;=o-top-edge       (i32.and (i32.lt_u (local.get $at) (i32.load $private (i32.const 4)))
    ;;=o-top-edge         (i32.and (i32.ne (local.get $at) (i32.const 12)) (i32.ne (local.get $at) (i32.const 24)))))
    ;;=o-top-edge   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=o-wrap (if (i32.or
    ;;=o-wrap       (i32.gt_u (i32.add (local.get $at) (i32.const 4)) (i32.load $private (i32.const 32)))
    ;;=o-wrap       (i32.and (i32.lt_u (local.get $at) (i32.load $private (i32.const 4)))
    ;;=o-wrap         (i32.and (i32.ne (local.get $at) (i32.const 12)) (i32.ne (local.get $at) (i32.const 24)))))
    ;;=o-wrap   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;; cut end
    (i32.store $private (local.get $at) (local.get $v)))
  (func (export "acc_copy_to_private") (param $to i32) (param $from i32) (param $len i32)
    ;; cut copy-scratch copy-table copy-wrap
    (if (i32.or (i32.lt_u (local.get $to) (i32.load $private (i32.const 4)))
          (i64.gt_u (i64.add (i64.extend_i32_u (local.get $to)) (i64.extend_i32_u (local.get $len))) (i64.load32_u $private (i32.const 32))))
      (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=copy-scratch (if (i64.gt_u (i64.add (i64.extend_i32_u (local.get $to)) (i64.extend_i32_u (local.get $len))) (i64.load32_u $private (i32.const 32)))
    ;;=copy-scratch   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=copy-wrap (if (i32.or (i32.lt_u (local.get $to) (i32.load $private (i32.const 4)))
    ;;=copy-wrap       (i32.gt_u (i32.add (local.get $to) (local.get $len)) (i32.load $private (i32.const 32))))
    ;;=copy-wrap   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=copy-table (if (i32.lt_u (local.get $to) (i32.load $private (i32.const 4)))
    ;;=copy-table   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;; cut end
    ;; cut copy-bytes
    (memory.copy $private $own (local.get $to) (local.get $from) (local.get $len)))
    ;;=copy-bytes )
    ;; cut end
  (func (export "acc_copy_from_private") (param $to i32) (param $from i32) (param $len i32)
    ;; cut p-low p-top p-wrap
    (if (i32.or (i32.lt_u (local.get $from) (i32.load $private (i32.const 4)))
          (i64.gt_u (i64.add (i64.extend_i32_u (local.get $from)) (i64.extend_i32_u (local.get $len))) (i64.load32_u $private (i32.const 32))))
      (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=p-low (if (i64.gt_u (i64.add (i64.extend_i32_u (local.get $from)) (i64.extend_i32_u (local.get $len))) (i64.load32_u $private (i32.const 32)))
    ;;=p-low   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=p-wrap (if (i32.or (i32.lt_u (local.get $from) (i32.load $private (i32.const 4)))
    ;;=p-wrap       (i32.gt_u (i32.add (local.get $from) (local.get $len)) (i32.load $private (i32.const 32))))
    ;;=p-wrap   (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;;=p-top (if (i32.lt_u (local.get $from) (i32.load $private (i32.const 4))) (then (call $fail (i32.const 41) (; PRIVATE ;)) (unreachable)))
    ;; cut end
    (memory.copy $own $private (local.get $to) (local.get $from) (local.get $len)))

  (func (export "acc_copy_to_shared") (param $to i32) (param $from i32) (param $len i32)
    (local $o i32) (local $n i32) (local $i i32) (local $at i32) (local $end i64)
    (local.set $o (i32.load $private (i32.const 104)))
    (local.set $n (i32.load $private (local.get $o)))
    ;; cut s-to-wrap
    (local.set $end (i64.add (i64.extend_i32_u (local.get $to)) (i64.extend_i32_u (local.get $len))))
    ;;=s-to-wrap (local.set $end (i64.extend_i32_u (i32.add (local.get $to) (local.get $len))))
    ;; cut end
    ;; cut s-to
    (block $ok
      (loop $next
        (if (i32.ge_u (local.get $i) (local.get $n)) (then (call $fail (i32.const 10) (; OWNED ;)) (unreachable)))
        (local.set $at (i32.load $private
          (i32.add (local.get $o) (i32.add (i32.const 4) (i32.mul (local.get $i) (i32.const 8))))))
        (if (i32.and (i32.le_u (local.get $at) (local.get $to))
              (i64.le_u (local.get $end) (i64.extend_i32_u (i32.add (local.get $at) (i32.load $private
                (i32.add (local.get $o) (i32.add (i32.const 8) (i32.mul (local.get $i) (i32.const 8)))))))))
          (then (br $ok)))
        (local.set $i (i32.add (local.get $i) (i32.const 1)))
        (br $next)))
    ;; cut end
    (memory.copy $shared $own (local.get $to) (local.get $from) (local.get $len)))
  (func (export "acc_copy_from_shared") (param $to i32) (param $from i32) (param $len i32)
    ;; cut s-from s-from-wrap
    (if (i32.or (i32.lt_u (local.get $from) (i32.load $private (i32.const 108)))
          (i64.gt_u (i64.add (i64.extend_i32_u (local.get $from)) (i64.extend_i32_u (local.get $len))) (i64.load32_u $private (i32.const 112))))
      (then (call $fail (i32.const 11) (; ARENA ;)) (unreachable)))
    ;;=s-from-wrap (if (i32.or (i32.lt_u (local.get $from) (i32.load $private (i32.const 108)))
    ;;=s-from-wrap       (i32.gt_u (i32.add (local.get $from) (local.get $len)) (i32.load $private (i32.const 112))))
    ;;=s-from-wrap   (then (call $fail (i32.const 11) (; ARENA ;)) (unreachable)))
    ;; cut end
    (memory.copy $own $shared (local.get $to) (local.get $from) (local.get $len))))

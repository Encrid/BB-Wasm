/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_ACC_H
    #define BRIDGE_WASM_ACC_H

    #include <stddef.h>

    #include "bridge_abi.h"
    #include "bridge_check.h"
    #include "bridge_schema.h"

    #define BRIDGE_IMPORT(name) \
        [[clang::import_module("bridge"), clang::import_name(#name)]]
    #define BRIDGE_ACC(name) \
        [[clang::import_module("acc"), clang::import_name(#name)]]
    #define BRIDGE_EXPORT(name) [[clang::export_name(#name)]]

    #define BRIDGE_HEADER(field) \
        acc_get_own_32(offsetof(bridge_header_t, field))

typedef struct {
    uint32_t slot;
    uint32_t table;
    uint32_t first;
    uint32_t count;
    uint32_t field;
    uint32_t width;
} bridge_wasm_column_t;

BRIDGE_IMPORT(declare) uint32_t bridge_declare(uint32_t at);
BRIDGE_IMPORT(add_system) uint32_t bridge_add_system(uint32_t at);
BRIDGE_IMPORT(observe) uint32_t bridge_observe(uint32_t at);
BRIDGE_IMPORT(spawn) uint64_t bridge_spawn(void);
BRIDGE_IMPORT(destroy) void bridge_destroy(uint64_t id);
BRIDGE_IMPORT(attach) void bridge_attach(uint64_t id, uint32_t slot,
    uint32_t ptr);
BRIDGE_IMPORT(detach) void bridge_detach(uint64_t id, uint32_t slot);
BRIDGE_IMPORT(alloc) uint32_t bridge_alloc(uint32_t len);
BRIDGE_IMPORT(describe) uint32_t bridge_describe(uint32_t at);
BRIDGE_IMPORT(find) uint32_t bridge_find(uint32_t at);
BRIDGE_IMPORT(queued) uint32_t bridge_queued(uint32_t out, uint32_t len);
BRIDGE_IMPORT(holders) uint32_t bridge_holders(uint32_t at);
BRIDGE_IMPORT(clone) uint32_t bridge_clone(uint32_t at);
BRIDGE_IMPORT(resize) void bridge_resize(uint32_t at);
BRIDGE_IMPORT(send) void bridge_send(uint32_t slot, uint32_t ptr);
BRIDGE_IMPORT(fail) void bridge_fail(uint32_t check);

static inline void bridge_check_failed(uint32_t check)
{
    bridge_fail(check);
    __builtin_trap();
}

BRIDGE_ACC(acc_list_count) uint32_t acc_list_count(uint32_t slot,
    uint64_t ab, uint32_t field);
BRIDGE_ACC(acc_list_room) uint32_t acc_list_room(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_list_get) void acc_list_get(uint32_t slot, uint64_t ab,
    uint32_t field, uint64_t to);
BRIDGE_ACC(acc_list_set) void acc_list_set(uint32_t slot, uint64_t ab,
    uint32_t field, uint64_t from);
BRIDGE_ACC(acc_list_copy) void acc_list_copy(uint32_t slot, uint64_t ab,
    uint32_t field, uint32_t to);
BRIDGE_ACC(acc_get_i8) int32_t acc_get_i8(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_get_u8) uint32_t acc_get_u8(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_get_i16) int32_t acc_get_i16(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_get_u16) uint32_t acc_get_u16(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_get_32) uint32_t acc_get_32(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_get_64) uint64_t acc_get_64(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_get_f32) float acc_get_f32(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_get_f64) double acc_get_f64(uint32_t slot, uint64_t ab,
    uint32_t field);
BRIDGE_ACC(acc_set_8) void acc_set_8(uint32_t slot, uint64_t ab,
    uint32_t field, uint32_t v);
BRIDGE_ACC(acc_set_16) void acc_set_16(uint32_t slot, uint64_t ab,
    uint32_t field, uint32_t v);
BRIDGE_ACC(acc_set_32) void acc_set_32(uint32_t slot, uint64_t ab,
    uint32_t field, uint32_t v);
BRIDGE_ACC(acc_set_64) void acc_set_64(uint32_t slot, uint64_t ab,
    uint32_t field, uint64_t v);
BRIDGE_ACC(acc_set_f32) void acc_set_f32(uint32_t slot, uint64_t ab,
    uint32_t field, float v);
BRIDGE_ACC(acc_set_f64) void acc_set_f64(uint32_t slot, uint64_t ab,
    uint32_t field, double v);

BRIDGE_ACC(acc_column_get) void acc_column_get(
    const bridge_wasm_column_t *span, void *to);
BRIDGE_ACC(acc_column_set) void acc_column_set(
    const bridge_wasm_column_t *span, const void *from);

BRIDGE_ACC(acc_get_location) uint64_t acc_get_location(uint64_t id);
BRIDGE_ACC(acc_get_entity) uint64_t acc_get_entity(uint32_t table,
    uint32_t row);
BRIDGE_ACC(acc_get_rows) uint32_t acc_get_rows(uint32_t table);
BRIDGE_ACC(acc_has) uint32_t acc_has(uint32_t slot, uint32_t id);
BRIDGE_ACC(acc_is_on) uint32_t acc_is_on(uint32_t slot, uint32_t table,
    uint32_t row);
BRIDGE_ACC(acc_set_toggle) void acc_set_toggle(uint32_t slot, uint32_t table,
    uint32_t row, uint32_t on);
BRIDGE_ACC(acc_next_on) uint32_t acc_next_on(uint32_t slot, uint32_t table,
    uint32_t row);

BRIDGE_ACC(acc_get_own_32) uint32_t acc_get_own_32(uint32_t at);
BRIDGE_ACC(acc_get_own_64) uint64_t acc_get_own_64(uint32_t at);
BRIDGE_ACC(acc_set_own_32) void acc_set_own_32(uint32_t at, uint32_t v);
BRIDGE_ACC(acc_copy_to_private) void acc_copy_to_private(uint32_t to,
    const void *from, uint32_t len);
BRIDGE_ACC(acc_copy_to_shared) void acc_copy_to_shared(uint32_t to,
    const void *from, uint32_t len);
BRIDGE_ACC(acc_copy_from_shared) void acc_copy_from_shared(void *to,
    uint32_t from, uint32_t len);
BRIDGE_ACC(acc_copy_from_private) void acc_copy_from_private(void *to,
    uint32_t from, uint32_t len);

#endif

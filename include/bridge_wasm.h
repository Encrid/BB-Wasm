/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_WASM_H
    #define BRIDGE_WASM_H

    #include "bridge_wasm_acc.h"
    #include "bridge_wasm_describe.h"
    #include "bridge_wasm_entity.h"
    #include "bridge_wasm_given.h"
    #include "bridge_wasm_items.h"
    #include "bridge_wasm_kept.h"
    #include "bridge_wasm_list.h"
    #include "bridge_wasm_log.h"
    #include "bridge_wasm_message.h"
    #include "bridge_wasm_observer.h"
    #include "bridge_wasm_refs.h"
    #include "bridge_wasm_removed.h"
    #include "bridge_wasm_scratch.h"
    #include "bridge_wasm_slice.h"
    #include "bridge_wasm_sort.h"
    #include "bridge_wasm_span.h"
    #include "bridge_wasm_toggle.h"

    #define BRIDGE_DECLARE_AS(kind, name, T, on_unload, storage, on_destroy, \
        on_clone) \
        bridge_declare(BRIDGE_STATE(bridge_declaration_t, \
            sizeof(bridge_declaration_t), \
            bridge_put(name, BRIDGE_TEXT_BYTES(name)), \
            BRIDGE_TEXT_BYTES(name), kind, sizeof(T), alignof(T), \
            bridge_put(T##_desc, BRIDGE_TEXT_BYTES(T##_desc)), \
            BRIDGE_TEXT_BYTES(T##_desc), \
            on_unload, storage, on_destroy, on_clone))
    #define BRIDGE_DECLARE(kind, name, T, on_unload, storage, on_destroy) \
        BRIDGE_DECLARE_AS(kind, name, T, on_unload, storage, on_destroy, \
            BRIDGE_ON_CLONE_COPY)
    #define BRIDGE_DECLARE_NO_COPY(kind, name, T, on_unload, storage, \
        on_destroy) \
        BRIDGE_DECLARE_AS(kind, name, T, on_unload, storage, on_destroy, \
            BRIDGE_ON_CLONE_SKIP)
    #define BRIDGE_COMPONENT(name, T, on_unload, storage, on_destroy) \
        BRIDGE_DECLARE(BRIDGE_STRUCT, name, T, on_unload, storage, on_destroy)
    #define BRIDGE_COMPONENT_NO_COPY(name, T, on_unload, storage, on_destroy) \
        BRIDGE_DECLARE_NO_COPY(BRIDGE_STRUCT, name, T, on_unload, storage, \
            on_destroy)

    #define BRIDGE_DECLARE_TAG_AS(name, on_unload, storage, on_destroy, \
        on_clone) \
        bridge_declare(BRIDGE_STATE(bridge_declaration_t, \
            sizeof(bridge_declaration_t), \
            bridge_put(name, BRIDGE_TEXT_BYTES(name)), \
            BRIDGE_TEXT_BYTES(name), BRIDGE_TAG, \
            0, 1, 0, 0, on_unload, storage, on_destroy, on_clone))
    #define BRIDGE_DECLARE_TAG(name, on_unload, storage, on_destroy) \
        BRIDGE_DECLARE_TAG_AS(name, on_unload, storage, on_destroy, \
            BRIDGE_ON_CLONE_COPY)
    #define BRIDGE_DECLARE_TAG_NO_COPY(name, on_unload, storage, on_destroy) \
        BRIDGE_DECLARE_TAG_AS(name, on_unload, storage, on_destroy, \
            BRIDGE_ON_CLONE_SKIP)

    #define BRIDGE_ADD_SYSTEM(name, phase, terms, count, changes, \
        change_count, before, before_count) \
        BRIDGE_ADD_SYSTEM_AS(name, phase, terms, count, changes, \
            change_count, before, before_count, BRIDGE_IDLE_RUN, \
            BRIDGE_RUN_SHARED)
    #define BRIDGE_ADD_SYSTEM_AS(name, phase, terms, count, changes, \
        change_count, before, before_count, idle, run) \
        bridge_add_system(BRIDGE_STATE(bridge_system_statement_t, \
            sizeof(bridge_system_statement_t), \
            bridge_put(name, BRIDGE_TEXT_BYTES(name)), \
            BRIDGE_TEXT_BYTES(name), \
            bridge_put(phase, BRIDGE_TEXT_BYTES(phase)), \
            BRIDGE_TEXT_BYTES(phase), \
            bridge_put(terms, (count) * sizeof(bridge_term_t)), count, \
            BRIDGE_PUT_SLOTS(changes, change_count), change_count, \
            BRIDGE_PUT_SLOTS(before, before_count), before_count, idle, run))
    #define BRIDGE_OBSERVER(name, events, terms, count, changes, \
        change_count, before, before_count) \
        bridge_observe(BRIDGE_STATE(bridge_observer_statement_t, \
            sizeof(bridge_observer_statement_t), \
            bridge_put(name, BRIDGE_TEXT_BYTES(name)), \
            BRIDGE_TEXT_BYTES(name), events, \
            bridge_put(terms, (count) * sizeof(bridge_term_t)), count, \
            BRIDGE_PUT_SLOTS(changes, change_count), change_count, \
            BRIDGE_PUT_SLOTS(before, before_count), before_count))
    #define BRIDGE_PUT_SLOTS(slots, count) \
        bridge_put(slots, (count) * sizeof(uint32_t))

    #define BRIDGE_ATTACH(id, slot, value) \
        bridge_attach_sized(id, slot, &(value), sizeof(value))

    #define BRIDGE_AT(a, b) (((uint64_t)(uint32_t)(a) << 32) | (uint32_t)(b))
    #define BRIDGE_GET_ID(T, field, slot, id) \
        BRIDGE_GET_(((T *)0)->field)(slot, (uint64_t)(id), \
            (uint32_t)offsetof(T, field))
    #define BRIDGE_SET_ID(T, field, slot, id, value) \
        BRIDGE_SET_(((T *)0)->field)(slot, (uint64_t)(id), \
            (uint32_t)offsetof(T, field), (value))
    #define BRIDGE_GET(T, field, slot, a, b) \
        BRIDGE_GET_(((T *)0)->field)(slot, BRIDGE_AT(a, b), \
            (uint32_t)offsetof(T, field))
    #define BRIDGE_SET(T, field, slot, a, b, value) \
        BRIDGE_SET_(((T *)0)->field)(slot, BRIDGE_AT(a, b), \
            (uint32_t)offsetof(T, field), (value))
    #define BRIDGE_COLUMN(T, field, slot, table, first, count) \
        (&(bridge_wasm_column_t){ slot, table, first, count, \
            (uint32_t)offsetof(T, field), (uint32_t)sizeof(((T *)0)->field) })
    #define BRIDGE_COLUMN_GET(T, field, slot, table, first, count, to) \
        acc_column_get(BRIDGE_COLUMN(T, field, slot, table, first, count), \
            (typeof(((T *)0)->field) *){ to })
    #define BRIDGE_COLUMN_SET(T, field, slot, table, first, count, from) \
        acc_column_set(BRIDGE_COLUMN(T, field, slot, table, first, count), \
            (const typeof(((T *)0)->field) *){ from })
    #define BRIDGE_CELLS_GET(T, slot, table, first, count, to) \
        acc_column_get(&(bridge_wasm_column_t){ slot, table, first, count, \
            0, (uint32_t)sizeof(T) }, (T *){ to })
    #define BRIDGE_CELLS_SET(T, slot, table, first, count, from) \
        acc_column_set(&(bridge_wasm_column_t){ slot, table, first, count, \
            0, (uint32_t)sizeof(T) }, (const T *){ from })
    #define BRIDGE_GET_(v) _Generic((v), \
        bool: acc_get_u8, char: acc_get_i8, signed char: acc_get_i8, \
        unsigned char: acc_get_u8, short: acc_get_i16, \
        unsigned short: acc_get_u16, int: acc_get_32, unsigned: acc_get_32, \
        long: acc_get_32, unsigned long: acc_get_32, long long: acc_get_64, \
        unsigned long long: acc_get_64, float: acc_get_f32, double: acc_get_f64)
    #define BRIDGE_SET_(v) _Generic((v), \
        bool: acc_set_8, char: acc_set_8, signed char: acc_set_8, \
        unsigned char: acc_set_8, short: acc_set_16, \
        unsigned short: acc_set_16, int: acc_set_32, unsigned: acc_set_32, \
        long: acc_set_32, unsigned long: acc_set_32, long long: acc_set_64, \
        unsigned long long: acc_set_64, float: acc_set_f32, double: acc_set_f64)

#endif

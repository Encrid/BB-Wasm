/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_MODULE_H
    #define BRIDGE_MODULE_H

    #include "bridge_wasm.h"

    #define BRIDGE_MODULE_WASM

    #define BRIDGE_MODULE static_assert(sizeof(void *) == 4)
    #define BRIDGE_FUNC(name) BRIDGE_EXPORT(name) int name(void)

    #define BRIDGE_SPANS(query) bridge_get_span_count(query)
    #define BRIDGE_SPAN_TABLE(query, i) \
        bridge_get_span_table(bridge_get_span(query, i))
    #define BRIDGE_LISTED(query, i) bridge_get_listed(query, i)
    #define BRIDGE_ROWS(table) acc_get_rows(table)
    #define BRIDGE_SLICE_FIRST(rows) bridge_slice_first(rows)
    #define BRIDGE_SLICE_END(rows) bridge_slice_end(rows)
    #define BRIDGE_TRIGGERS(observer) bridge_get_trigger_count(observer)
    #define BRIDGE_TRIGGER_ID(observer, i) \
        bridge_get_trigger_id(bridge_get_trigger(observer, i))
    #define BRIDGE_TRIGGER_EVENTS(observer, i) \
        bridge_get_trigger_events(bridge_get_trigger(observer, i))

    #define BRIDGE_SPAWN() bridge_spawn()
    #define BRIDGE_DESTROY(id) bridge_destroy(id)
    #define BRIDGE_SEND(slot, value) \
        bridge_send_sized(slot, &(value), sizeof(value))
    #define BRIDGE_SEND_ZEROED(slot) bridge_send(slot, BRIDGE_ZEROED)
    #define BRIDGE_MESSAGES(observer) bridge_get_trigger_count(observer)
    #define BRIDGE_MESSAGE_GET(T, observer, i) \
        (*(T *)bridge_get_message(observer, i, (T[1]){}, sizeof(T)))
    #define BRIDGE_TRIGGER_REMOVED(observer, i) \
        (acc_get_own_32(bridge_get_trigger(observer, i) \
            + (uint32_t)offsetof(bridge_trigger_t, removed)) != 0)
    #define BRIDGE_REMOVED_HAS(observer, i, terms, count, k) \
        bridge_removed_has(&(bridge_wasm_removed_t){ observer, i, terms, \
            count }, k)
    #define BRIDGE_REMOVED_GET(T, observer, i, terms, count, k) \
        (*(T *)bridge_removed_value(&(bridge_wasm_removed_t){ observer, i, \
            terms, count }, k, (T[1]){}, sizeof(T)))
    #define BRIDGE_ATTACH_ZEROED(id, slot) \
        bridge_attach(id, slot, BRIDGE_ZEROED)
    #define BRIDGE_DETACH(id, slot) bridge_detach(id, slot)
    #define BRIDGE_IS_ALIVE(id) bridge_is_alive(id)
    #define BRIDGE_ENTITY(table, row) acc_get_entity(table, row)
    #define BRIDGE_LOCATION(id) acc_get_location(id)
    #define BRIDGE_LOCATION_TABLE(at) bridge_get_entity_table(at)
    #define BRIDGE_LOCATION_ROW(at) bridge_get_entity_row(at)

    #define BRIDGE_HAS(slot, id) bridge_has(slot, id)
    #define BRIDGE_IS_ON(slot, table, row) bridge_is_on(slot, table, row)
    #define BRIDGE_SET_TOGGLE(slot, table, row, on) \
        bridge_set_toggle(slot, table, row, on)
    #define BRIDGE_NEXT_ON(slot, table, row) bridge_next_on(slot, table, row)

    #define BRIDGE_COPY_GIVEN(copy) bridge_copy_given(copy)
    #define BRIDGE_FIND_GIVEN(copy, key) \
        bridge_find_given(copy, key, BRIDGE_TEXT_BYTES(key))
    #define BRIDGE_GIVEN_AT(copy, at) bridge_get_given_at(copy, at)
    #define BRIDGE_COPY_DESCRIPTION(ask) bridge_copy_description(ask)
    #define BRIDGE_DESCRIBED_AT(ask, at) bridge_get_described(ask, at)
    #define BRIDGE_FIND(name) \
        bridge_find_type(name, BRIDGE_TEXT_BYTES(name), 0)
    #define BRIDGE_FIND_INDEX(index) bridge_find_type(nullptr, 0, index)
    #define BRIDGE_QUEUED(to, room) bridge_copy_queued(to, room)
    #define BRIDGE_HAS_ROOM(bytes) \
        (BRIDGE_HEADER(changes_left) >= (uint32_t)(bytes))
    #define BRIDGE_HOLDERS(ask) bridge_copy_holders(ask)
    #define BRIDGE_CLONE(from, to, count) bridge_copy_clone(from, to, count)
    #define BRIDGE_LIST_PUT(list, from, count) \
        ((list).head = bridge_put_items(from, count, \
            (uint32_t)sizeof((list).items[0])))
    #define BRIDGE_TEXT_PUT(text, bytes, len) \
        ((text) = bridge_put_text(bytes, len))
    #define BRIDGE_LIST_COUNT(T, list, slot, a, b) \
        acc_list_count(slot, BRIDGE_AT(a, b), (uint32_t)offsetof(T, list))
    #define BRIDGE_LIST_ROOM(T, list, slot, a, b) \
        acc_list_room(slot, BRIDGE_AT(a, b), (uint32_t)offsetof(T, list))
    #define BRIDGE_LIST_ITEM(T, list, slot, i) \
        (&(bridge_wasm_item_t){ slot, (uint32_t)offsetof(T, list), i })
    #define BRIDGE_LIST_GET(T, list, slot, a, b, i) \
        (*(typeof(((T *)0)->list.items[0]) *)bridge_list_take( \
            (typeof(((T *)0)->list.items[0])[1]){}, \
            BRIDGE_LIST_ITEM(T, list, slot, i), BRIDGE_AT(a, b)))
    #define BRIDGE_LIST_SET(T, list, slot, a, b, i, value) \
        bridge_list_give((typeof(((T *)0)->list.items[0])[1]){ value }, \
            BRIDGE_LIST_ITEM(T, list, slot, i), BRIDGE_AT(a, b))
    #define BRIDGE_TEXT_COPY(T, text, slot, a, b, to, room) \
        bridge_text_copy(BRIDGE_LIST_ITEM(T, text, slot, 0), BRIDGE_AT(a, b), \
            to, room)
    #define BRIDGE_RESIZE(T, list, slot, id, room) \
        bridge_ask_resize(&(bridge_resize_t){ sizeof(bridge_resize_t), slot, \
            id, (uint32_t)offsetof(T, list), room })

    #define BRIDGE_ALLOC(len) bridge_alloc(len)
    #define BRIDGE_COPY_TO_SHARED(at, from, len) \
        acc_copy_to_shared(at, from, len)
    #define BRIDGE_COPY_FROM_SHARED(to, at, len) \
        acc_copy_from_shared(to, at, len)

    #define BRIDGE_SORT(query, T, field, slot) \
        bridge_sort(query, &(bridge_sort_key_t){ slot, \
            (uint32_t)offsetof(T, field), \
            (uint32_t)sizeof(((T *)0)->field), \
            BRIDGE_SORT_KIND(((T *)0)->field) }, nullptr)
    #define BRIDGE_SORT_BY(query, compare) bridge_sort(query, nullptr, compare)
    #define BRIDGE_SORTED_ID(sorted, i) bridge_get_sorted(sorted, i)

#endif

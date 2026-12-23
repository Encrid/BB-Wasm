/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_CHECK_H
    #define BRIDGE_CHECK_H

    #include <stdint.h>

enum bridge_check : uint32_t {
    BRIDGE_CHECK_UNKNOWN,
    BRIDGE_CHECK_SLOT,
    BRIDGE_CHECK_WRITE,
    BRIDGE_CHECK_FIELD,
    BRIDGE_CHECK_TABLE,
    BRIDGE_CHECK_COLUMN,
    BRIDGE_CHECK_ROW,
    BRIDGE_CHECK_ID,
    BRIDGE_CHECK_KEPT,
    BRIDGE_CHECK_TOGGLE,
    BRIDGE_CHECK_OWNED,
    BRIDGE_CHECK_ARENA,
    BRIDGE_CHECK_SCRATCH,
    BRIDGE_CHECK_SIZE,
    BRIDGE_CHECK_QUERY,
    BRIDGE_CHECK_SPAN,
    BRIDGE_CHECK_OBSERVER,
    BRIDGE_CHECK_TRIGGER,
    BRIDGE_CHECK_START,
    BRIDGE_CHECK_SORT,
    BRIDGE_CHECK_SORTED,
    BRIDGE_CHECK_ACCESS,
    BRIDGE_CHECK_FIND,
    BRIDGE_CHECK_QUEUED,
    BRIDGE_CHECK_SCRATCH_FIND,
    BRIDGE_CHECK_SCRATCH_QUEUED,
    BRIDGE_CHECK_HOLDERS,
    BRIDGE_CHECK_CLONE,
    BRIDGE_CHECK_SCRATCH_HOLDERS,
    BRIDGE_CHECK_SCRATCH_CLONE,
    BRIDGE_CHECK_LISTED,
    BRIDGE_CHECK_RESIZE,
    BRIDGE_CHECK_LIST,
    BRIDGE_CHECK_SCRATCH_LIST,
    BRIDGE_CHECK_NO_LIST,
    BRIDGE_CHECK_HEAP,
    BRIDGE_CHECK_SEND,
    BRIDGE_CHECK_MESSAGE,
    BRIDGE_CHECK_REMOVED,
    BRIDGE_CHECK_KEY,
    BRIDGE_CHECK_BUFFER,
    BRIDGE_CHECK_PRIVATE,
    BRIDGE_CHECK_SCRATCH_ROOM,
    BRIDGE_CHECKS
};

    #define BRIDGE_CHECK_TEXTS \
        "an unknown check", \
        "a slot past the last type", \
        "a write of a type that the module cannot write", \
        "a field past the size of the type", \
        "a table past the last table", \
        "a table without the type", \
        "a row past the rows of the table", \
        "an id that is not alive", \
        "an entity without the type, or a world without the singleton", \
        "a type that is not a toggle", \
        "a copy into the shared memory outside the owned ranges", \
        "a copy from the shared memory outside the shared arena", \
        "a scratch arena too small for describe", \
        "a value whose size is not the size of the type", \
        "a query past the last query", \
        "a span past the spans of the query", \
        "an observer past the last observer", \
        "a trigger past the triggers of the observer", \
        "a function before an init or a reload of BRIDGE_FUNC", \
        "a scratch arena too small for the sort", \
        "a sorted id outside the sorted ids", \
        "a type that the terms of the system that runs do not reach", \
        "the entry find is not set", \
        "the entry queued is not set", \
        "a scratch arena too small for find", \
        "a scratch arena too small for queued", \
        "the entry holders is not set", \
        "the entry clone is not set", \
        "a scratch arena too small for holders", \
        "a scratch arena too small for clone", \
        "a listed id past the list of the query", \
        "the entry resize is not set", \
        "an item past the room of the list", \
        "a scratch arena too small for the items of a list", \
        "a field that is no list of its type", \
        "a list whose block lies outside the heap", \
        "the entry send is not set", \
        "a message past the messages of the observer", \
        "a removed value of a trigger with none, or of a term past the terms", \
        "no thread key is free for the table of the module", \
        "a buffer of a column past the memory of the module", \
        "a copy or a write of the private memory outside the part of the " \
        "module", \
        "a take of the scratch arena past its room"

#endif

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <stddef.h>
#include <stdio.h>
#include <string.h>

#include "bridge_abi.h"
#include "wasm_inside.h"

static bool imports_private(const backend_module_t *m)
{
    const wasm_name_t *field;
    size_t k = 0;
    bool found = false;

    while (k < m->imports.size) {
        field = wasm_importtype_name(m->imports.data[k]);
        found |= field->size == strlen(BRIDGE_PRIVATE)
            && !memcmp(field->data, BRIDGE_PRIVATE, field->size);
        k++;
    }
    return (found);
}

static bool refuse_bare(const backend_memory_import_t *mi,
    backend_err_t *err)
{
    if (mi)
        snprintf(err->text, sizeof(err->text), "%s: the memory '%s' is null",
            WASM_GIVE, mi->field);
    else
        snprintf(err->text, sizeof(err->text), "the instance has no private "
            "memory, so it has no header");
    return (false);
}

static bool knows_header(const backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err)
{
    uint32_t size;
    uint32_t k = 0;

    while (k < count && strcmp(memories[k].field, BRIDGE_PRIVATE))
        k++;
    if (k < count && !memories[k].memory)
        return (refuse_bare(&memories[k], err));
    if (k == count && imports_private(m))
        return (refuse_bare(nullptr, err));
    if (k == count)
        return (true);
    memcpy(&size, (const uint8_t *)memories[k].memory->ptr
        + offsetof(bridge_header_t, size), sizeof(size));
    if (WASM_ANY_HEADER || size == sizeof(bridge_header_t)
        || size == BRIDGE_HEADER_SPLIT)
        return (true);
    snprintf(err->text, sizeof(err->text), "the header has %u bytes, and "
        "this backend knows only a header of %u or %u", size,
        (uint32_t)sizeof(bridge_header_t), BRIDGE_HEADER_SPLIT);
    return (false);
}

static bool take_one(const backend_memory_import_t *mi, bool seen[2],
    backend_err_t *err)
{
    int at = !strcmp(mi->field, BRIDGE_SHARED) ? 0
        : !strcmp(mi->field, BRIDGE_PRIVATE) ? 1 : -1;

    if (at < 0)
        return (true);
    if (mi->memory && !strcmp(mi->ns, BRIDGE_NAMESPACE) && !seen[at]) {
        seen[at] = true;
        return (true);
    }
    if (!mi->memory)
        snprintf(err->text, sizeof(err->text), "%s: the memory '%s' is null",
            WASM_GIVE, mi->field);
    else if (strcmp(mi->ns, BRIDGE_NAMESPACE))
        snprintf(err->text, sizeof(err->text), "%s: the memory '%s' is of "
            "'%s', not of '%s'", WASM_GIVE, mi->field, mi->ns,
            BRIDGE_NAMESPACE);
    else
        snprintf(err->text, sizeof(err->text), "%s: the memory '%s' comes 2 "
            "times", WASM_GIVE, mi->field);
    return (false);
}

bool wasm_takes_memories(const backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err)
{
    bool seen[2] = { false, false };
    uint32_t k = 0;

    if (!knows_header(m, memories, count, err))
        return (false);
    while (k < count && take_one(&memories[k], seen, err))
        k++;
    return (k == count);
}

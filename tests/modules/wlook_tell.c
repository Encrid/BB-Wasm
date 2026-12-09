/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wlook.h"

uint32_t wlook_find(wlook_t *w, wlook_text_t name, uint32_t index)
{
    w->ask = (bridge_ask_t){ name.text, name.len, index, w->bytes,
        WLOOK_ROOM };
    return (bridge_copy_description(&w->ask));
}

uint32_t wlook_same(const wlook_t *w, uint32_t at, uint32_t len,
    wlook_text_t text)
{
    const char *got = bridge_get_described(&w->ask, at);
    uint32_t i = 0;

    if (len != text.len)
        return (0);
    while (i < len && got[i] == text.text[i])
        i++;
    return (i == len);
}

static void tell_fields(const wlook_t *w, const bridge_description_t *d)
{
    const bridge_field_t *f = bridge_get_described(&w->ask, d->fields);

    for (uint32_t i = 0; i < d->field_count; i++) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "field at", f[i].offset, f[i].count);
        BRIDGE_LOG(BRIDGE_LOG_INFO, "field kind", (uint32_t)f[i].kind,
            f[i].type_len);
    }
}

void wlook_tell(const wlook_t *w)
{
    const bridge_description_t *d = (const void *)w->bytes;
    const bridge_constant_t *k = bridge_get_described(&w->ask,
        d->constants);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "type size", d->declaration.size,
        d->declaration.align);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "type rows", d->field_count,
        d->constant_count);
    tell_fields(w, d);
    for (uint32_t i = 0; i < d->constant_count; i++)
        BRIDGE_LOG(BRIDGE_LOG_INFO, "constant", (uint32_t)k[i].value,
            k[i].name_len);
}

void wlook_short(void)
{
    static uint64_t bytes[WLOOK_ROOM / 8];
    bridge_ask_t a = { "kind:body_t", 11, 0, bytes, 0 };
    uint32_t size = bridge_copy_description(&a);

    bytes[0] = UINT64_MAX;
    a.room = size ? size - SHORT : 0;
    (void)bridge_copy_description(&a);
    BRIDGE_LOG(BRIDGE_LOG_INFO, "short", size != 0, bytes[0] != UINT64_MAX);
}

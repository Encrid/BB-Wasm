/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_idle.h"
#include "wlook.h"

static const wlook_text_t LISTED[] = { WLOOK_TEXT("kind:body_t"),
    WLOOK_TEXT("kind:flags_t"), WLOOK_TEXT("kind:team_t"),
    WLOOK_TEXT("kind:vec2_t") };

static wlook_t look;

static void walk(void)
{
    const bridge_declaration_t *d = (const void *)look.bytes;
    uint32_t i = 0;

    while (wlook_find(&look, (wlook_text_t){}, i)) {
        BRIDGE_LOG(BRIDGE_LOG_INFO, "listed", i, i < 4
            && wlook_same(&look, d->name, d->name_len, LISTED[i]));
        i++;
    }
    BRIDGE_LOG(BRIDGE_LOG_INFO, "end", i, 0);
}

static void name(wlook_text_t text)
{
    const bridge_description_t *d = (const void *)look.bytes;
    uint32_t size = wlook_find(&look, text, 0);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "named", size, size && wlook_same(&look,
        d->declaration.name, d->declaration.name_len, text));
    if (size)
        wlook_tell(&look);
}

BRIDGE_EXPORT(init) int init(void)
{
    walk();
    name(WLOOK_TEXT("kind:body_t"));
    name(WLOOK_TEXT("kind:team_t"));
    name(WLOOK_TEXT("kind:flags_t"));
    wlook_short();
    BRIDGE_ADD_SYSTEM("again", "update", nullptr, 0, nullptr, 0, nullptr, 0);
    return (0);
}

BRIDGE_EXPORT(again) int again(void)
{
    const bridge_description_t *d = (const void *)look.bytes;
    uint32_t size = wlook_find(&look, WLOOK_TEXT("kind:body_t"), 0);

    BRIDGE_LOG(BRIDGE_LOG_INFO, "again", size ? d->declaration.size : 0,
        size ? d->field_count : 0);
    return (0);
}

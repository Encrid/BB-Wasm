/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_wasm.h"
#include "namer.h"
#include "wasm_idle.h"

static const char HELLO[] = "kept in the arena";

static uint32_t name;
static uint32_t saying;

BRIDGE_EXPORT(say) int say(void)
{
    char text[32];
    uint32_t span;
    uint32_t table;
    uint32_t len;

    if (!bridge_get_span_count(saying))
        return (0);
    span = bridge_get_span(saying, 0);
    table = bridge_get_span_table(span);
    len = bridge_text_copy(&(bridge_wasm_item_t){ name,
        (uint32_t)offsetof(name_t, text), 0 }, BRIDGE_AT(table, 0), text,
        sizeof(text));
    if (len > sizeof(text))
        len = 0;
    bridge_log(BRIDGE_LOG_INFO, &(bridge_line_t){ text, len, 0, 0 });
    return (0);
}

BRIDGE_EXPORT(init) int init(void)
{
    bridge_term_t terms[1] = {{ 0, BRIDGE_READ, BRIDGE_AND, 0 }};
    name_t n = {};
    char kept[sizeof(HELLO) - 1];
    uint32_t at = bridge_alloc(sizeof(kept));

    name = BRIDGE_COMPONENT("game:Name", name_t, BRIDGE_DELETE, BRIDGE_TABLE,
        BRIDGE_ON_DESTROY_REMOVE);
    terms[0].slot = name;
    saying = BRIDGE_ADD_SYSTEM("say", "update", terms, 1, nullptr, 0, nullptr, 0);
    acc_copy_to_shared(at, HELLO, sizeof(kept));
    acc_copy_from_shared(kept, at, sizeof(kept));
    n.text = bridge_put_text(kept, sizeof(kept));
    BRIDGE_ATTACH(bridge_spawn(), name, n);
    return (0);
}

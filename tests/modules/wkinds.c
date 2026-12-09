/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "bridge_wasm.h"
#include "kinds.h"

#ifdef OTHER
    #define KINDS_NAME(bare) "other:" bare
#else
    #define KINDS_NAME(bare) "kind:" bare
#endif

BRIDGE_EXPORT(init) int init(void)
{
    BRIDGE_DECLARE(BRIDGE_STRUCT, KINDS_NAME("vec2_t"), vec2_t, BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    BRIDGE_DECLARE(BRIDGE_ENUM, KINDS_NAME("team_t"), team_t, BRIDGE_STRIP,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    BRIDGE_DECLARE(BRIDGE_BITMASK, KINDS_NAME("flags_t"), flags_t,
        BRIDGE_STRIP, BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    BRIDGE_COMPONENT(KINDS_NAME("body_t"), body_t, BRIDGE_DELETE,
        BRIDGE_TABLE, BRIDGE_ON_DESTROY_REMOVE);
    return (0);
}

BRIDGE_EXPORT(reload) int reload(void)
{
    return (init());
}

BRIDGE_EXPORT(shutdown) int shutdown(void)
{
    return (0);
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_TWIN_H
    #define TEST_TWIN_H

    #include "bridge_abi.h"
    #include "bridge_schema.h"
    #include "game.h"

    #define LABEL_FIELDS { bridge_text_t text; }

BRIDGE_SCHEMA_STRUCT_TYPE(label_t, LABEL_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(label_t, LABEL_FIELDS);

#endif

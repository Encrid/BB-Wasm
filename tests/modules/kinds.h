/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_KINDS_H
    #define TEST_KINDS_H

    #include "bridge_abi.h"
    #include "bridge_schema.h"

    #define VEC2_FIELDS { \
        float x; \
        float y; \
    }
    #ifdef BLUE_EIGHT
        #define TEAM_VALUES { \
            RED, \
            GREEN, \
            BLUE = 8 \
        }
    #else
        #define TEAM_VALUES { \
            RED, \
            GREEN, \
            BLUE = 7 \
        }
    #endif
    #define FLAGS_VALUES { \
        SOLID = 1, \
        HIDDEN = 0x8000 \
    }
    #ifdef WIDE
        #define BODY_FIELDS { \
            vec2_t at; \
            vec2_t path[3]; \
            team_t team; \
            flags_t flags; \
            bridge_text_t label; \
            double mass; \
            float extra; \
        }
    #elif defined(LIGHT)
        #define BODY_FIELDS { \
            vec2_t at; \
            vec2_t path[3]; \
            team_t team; \
            flags_t flags; \
            bridge_text_t label; \
            float mass; \
        }
    #else
        #define BODY_FIELDS { \
            vec2_t at; \
            vec2_t path[3]; \
            team_t team; \
            flags_t flags; \
            bridge_text_t label; \
            double mass; \
        }
    #endif

BRIDGE_SCHEMA_STRUCT_TYPE(vec2_t, VEC2_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(vec2_t, VEC2_FIELDS);
BRIDGE_SCHEMA_ENUM_TYPE(team_t, uint8_t, TEAM_VALUES);
BRIDGE_SCHEMA_ENUM_DESC(team_t, uint8_t, TEAM_VALUES);
BRIDGE_SCHEMA_BITMASK_TYPE(flags_t, uint16_t, FLAGS_VALUES);
BRIDGE_SCHEMA_BITMASK_DESC(flags_t, uint16_t, FLAGS_VALUES);
BRIDGE_SCHEMA_STRUCT_TYPE(body_t, BODY_FIELDS);
BRIDGE_SCHEMA_STRUCT_DESC(body_t, BODY_FIELDS);

#endif

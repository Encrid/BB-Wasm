/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_WLOOK_H
    #define TEST_WLOOK_H

    #include "bridge_wasm.h"

    #ifndef SHORT
        #define SHORT 1
    #endif

    #define WLOOK_ROOM 1024

typedef struct {
    bridge_ask_t ask;
    uint8_t bytes[WLOOK_ROOM];
} wlook_t;

typedef struct {
    const char *text;
    uint32_t len;
} wlook_text_t;

    #define WLOOK_TEXT(text) ((wlook_text_t){ text, sizeof(text) - 1 })

uint32_t wlook_find(wlook_t *w, wlook_text_t name, uint32_t index);

uint32_t wlook_same(const wlook_t *w, uint32_t at, uint32_t len,
    wlook_text_t text);

void wlook_tell(const wlook_t *w);

void wlook_short(void);

#endif

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include <string.h>

#include "wasm_scan.h"

uint8_t scan_byte(scan_t *s)
{
    if (s->bad || (s->at >= s->end && !SCAN_NO_BYTE_END)) {
        s->bad = true;
        return (0);
    }
    return (*s->at++);
}

void scan_name(scan_t *s, scan_name_t *name)
{
    name->len = scan_u32(s);
    name->at = s->at;
    scan_skip(s, name->len);
    if (s->bad && !SCAN_NO_NAME_END)
        name->len = 0;
}

bool scan_name_is(const scan_name_t *name, const char *text)
{
    return (name->len == strlen(text) && !memcmp(name->at, text, name->len));
}

static void scan_limit(scan_t *s, bool wide)
{
    if (wide || SCAN_NO_MEM32_WIDE)
        (void)scan_u64(s);
    else
        (void)scan_u32(s);
}

bool scan_limits(scan_t *s)
{
    uint8_t flags = scan_byte(s);
    bool wide = flags & SCAN_LIMITS_WIDE;

    if ((flags & ~SCAN_LIMITS_KNOWN) && !SCAN_NO_LIMIT_FLAGS)
        s->bad = true;
    scan_limit(s, wide);
    if (flags & 1)
        scan_limit(s, wide);
    return (wide);
}

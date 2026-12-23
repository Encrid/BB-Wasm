/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_scan.h"

constexpr uint32_t SCAN_SHIFT_U32 = 35;
constexpr uint32_t SCAN_SHIFT_TEN = 70;

static uint64_t leb(scan_t *s, uint32_t *shift, uint8_t *last)
{
    uint64_t value = 0;
    uint8_t byte = 0x80;

    *shift = 0;
    while (!s->bad && (byte & 0x80)) {
        if ((s->at >= s->end && !SCAN_NO_NUMBER_END) || *shift > 63) {
            s->bad = true;
            return (0);
        }
        byte = *s->at++;
        value |= (uint64_t)(byte & 0x7F) << *shift;
        *shift += 7;
    }
    *last = byte;
    return (value);
}

uint64_t scan_u64(scan_t *s)
{
    uint32_t shift;
    uint8_t last;
    uint64_t value = leb(s, &shift, &last);

    if (shift == SCAN_SHIFT_TEN && (last & 0x7E) && !SCAN_NO_U64_WIDE)
        s->bad = true;
    return (value);
}

uint32_t scan_u32(scan_t *s)
{
    uint32_t shift;
    uint8_t last;
    uint64_t value = leb(s, &shift, &last);

    if (value > UINT32_MAX || (shift > SCAN_SHIFT_U32 && !SCAN_NO_U32_LONG))
        s->bad = true;
    return ((uint32_t)value);
}

int64_t scan_s64(scan_t *s)
{
    uint32_t shift;
    uint8_t last;
    uint64_t value = leb(s, &shift, &last);

    if (shift == SCAN_SHIFT_TEN && last != 0 && last != 0x7F
        && !SCAN_NO_S64_WIDE)
        s->bad = true;
    if (shift < 64 && (last & 0x40))
        value |= ~(uint64_t)0 << shift;
    return ((int64_t)value);
}

void scan_skip(scan_t *s, size_t n)
{
    if (s->bad || ((size_t)(s->end - s->at) < n && !SCAN_NO_SKIP_END)) {
        s->bad = true;
        return;
    }
    s->at += n;
}

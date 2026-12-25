/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_scan.h"

constexpr int64_t SCAN_S33_LEAST = -((int64_t)1 << 32);

static int64_t signed_leb(scan_t *s, uint32_t *shift, uint8_t *last)
{
    uint64_t value = scan_leb(s, shift, last);

    if (*shift < 64 && (*last & 0x40))
        value |= ~(uint64_t)0 << *shift;
    return ((int64_t)value);
}

int64_t scan_s64(scan_t *s)
{
    uint32_t shift;
    uint8_t last;
    int64_t value = signed_leb(s, &shift, &last);

    if (shift == SCAN_SHIFT_TEN && last != 0 && last != 0x7F
        && !SCAN_NO_S64_WIDE)
        s->bad = true;
    return (value);
}

int32_t scan_s32(scan_t *s)
{
    uint32_t shift;
    uint8_t last;
    int64_t value = signed_leb(s, &shift, &last);

    if ((shift > SCAN_SHIFT_U32 || value < INT32_MIN || value > INT32_MAX)
        && !SCAN_NO_S32_WIDE)
        s->bad = true;
    return ((int32_t)value);
}

int64_t scan_s33(scan_t *s)
{
    uint32_t shift;
    uint8_t last;
    int64_t value = signed_leb(s, &shift, &last);

    if ((shift > SCAN_SHIFT_U32 || value < SCAN_S33_LEAST
        || value > -(SCAN_S33_LEAST + 1)) && !SCAN_NO_S33_WIDE)
        s->bad = true;
    return (value);
}

void scan_skip_const(scan_t *s, uint8_t op)
{
    if (op == 0x41)
        (void)scan_s32(s);
    else
        (void)scan_s64(s);
}

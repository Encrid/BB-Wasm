/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#include "wasm_scan.h"

static bool is_math(uint8_t op)
{
    bool low = op >= 0x6A && op <= 0x6C;

    return (low || (op >= 0x7C && op <= 0x7E));
}

static void skip_other(scan_t *s, uint8_t op)
{
    bool other = op == 0xFD ? scan_u32(s) != 12 : !is_math(op);

    s->bad = (other && !SCAN_NO_GLOBAL_OP) || (s->bad && !SCAN_NO_SUB_KEEP);
    scan_skip(s, op == 0xFD && !s->bad ? 16 : 0);
}

static void skip_operand(scan_t *s, uint8_t op)
{
    switch (op) {
        case 0x41:
        case 0x42:
            scan_skip_const(s, op);
            break;
        case 0x43:
        case 0x44:
            scan_skip(s, op == 0x43 ? 4 : 8);
            break;
        case 0x23:
        case 0xD2:
            (void)scan_u32(s);
            break;
        case 0xD0:
            (void)scan_byte(s);
            break;
        default:
            skip_other(s, op);
    }
}

static void skip_init(scan_t *s)
{
    uint8_t op = scan_byte(s);

    while (op != 0x0B && !s->bad) {
        skip_operand(s, op);
        op = scan_byte(s);
    }
}

void scan_globals(scan_module_t *m, scan_t *s)
{
    uint32_t count = scan_u32(s);

    while (count && !s->bad) {
        (void)scan_byte(s);
        m->mutables += scan_byte(s) == 1;
        skip_init(s);
        count--;
    }
}

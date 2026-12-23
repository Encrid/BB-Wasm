/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the check reads each number at the width of the binary format, and
** refuses a number past it, though its low bits read as a valid number.
** Each seed makes 1 small module of each kind:
**   init-12        global of v128: the u32 after 0xFD is 12 in 1 to 5 bytes;
**   init-wide      the same 12 in 5 to 10 bytes, with 1 bit from 32 to 63;
**   init-long      the same 12 in 6 to 10 bytes, and no other bit;
**   u64-ten        memory of 64 bits (flag 0x04): its u64 first size takes
**                  10 bytes, the last 0 or 1;
**   u64-wide       the same, with a last byte of 2 to 127: bits past 64;
**   s64-ten        global of i64: its s64 takes 10 bytes, the last 0 or 0x7F;
**   s64-wide       the same, with any other last byte;
**   i32-ok         global of i32: an s32 in range, in at most 5 bytes;
**   i32-wide       the same global, with an s32 past its range or 5 bytes;
**   data-i32-wide  the s32 offset of a data segment, past its width;
**   code-i32-wide  i32.const in a function, past its width;
**   block-ok       a block of a 1-byte type;
**   block-wide     a block whose s33 type is past its range or 5 bytes;
**   mem32-ok       memory of 32 bits: a u32 first size in at most 5 bytes;
**   mem32-wide     the same, with a first size past 32 bits or 5 bytes;
**   memarg32-wide  i32.load on a memory of 32 bits: a u32 offset past 32
**                  bits or 5 bytes;
**   memarg64-ok    i64 load on a memory of 64 bits: a u64 offset past 32 bits.
** The check accepts each kind that ends in -ok, -12 or -ten, and refuses each
** other. Each kind is reached on each seed.
*/
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "scan_reads.h"
#include "wasm_scan.h"

enum read_kind : uint8_t {
    READ_INIT_12 = 0,
    READ_INIT_WIDE,
    READ_INIT_LONG,
    READ_U64_TEN,
    READ_U64_WIDE,
    READ_S64_TEN,
    READ_S64_WIDE,
    READ_I32_OK,
    READ_I32_WIDE,
    READ_DATA_I32_WIDE,
    READ_CODE_I32_WIDE,
    READ_BLOCK_OK,
    READ_BLOCK_WIDE,
    READ_MEM32_OK,
    READ_MEM32_WIDE,
    READ_MEMARG32_WIDE,
    READ_MEMARG64_OK
};

static const char *const READ_NAMES[SCAN_READS] = {
    "init-12", "init-wide", "init-long", "u64-ten", "u64-wide", "s64-ten",
    "s64-wide", "i32-ok", "i32-wide", "data-i32-wide", "code-i32-wide",
    "block-ok", "block-wide", "mem32-ok", "mem32-wide", "memarg32-wide",
    "memarg64-ok"
};

typedef struct {
    uint8_t b[128];
    size_t at;
    uint64_t x;
} read_out_t;

static uint64_t read_next(read_out_t *o)
{
    o->x ^= o->x << 13;
    o->x ^= o->x >> 7;
    o->x ^= o->x << 17;
    return (o->x);
}

static void read_put(read_out_t *o, const uint8_t *bytes, size_t n)
{
    memcpy(o->b + o->at, bytes, n);
    o->at += n;
}

/* The value v in n bytes of LEB128: 7 bits a byte, with the sign kept. */
static void read_leb(read_out_t *o, int64_t v, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        uint8_t low = (uint8_t)((uint64_t)(v >> (i < 9 ? 7 * i : 63)) & 0x7F);

        o->b[o->at++] = (uint8_t)(low | (i + 1 < n ? 0x80 : 0));
    }
}

/* The fewest bytes of the signed value v. */
static size_t read_least(int64_t v)
{
    size_t n = 1;

    while (n < 10 && (v >> (7 * n - 1) != 0 && v >> (7 * n - 1) != -1))
        n++;
    return (n);
}

/*
** A value past the range of a signed number of bits, in 5 bytes, or a value
** inside it in 6 to 10 bytes.
*/
static void read_signed_wide(read_out_t *o, uint32_t bits)
{
    int64_t edge = (int64_t)1 << (bits - 1);
    int64_t room = ((int64_t)1 << 34) - edge;
    int64_t v = edge + (int64_t)(read_next(o) % (uint64_t)room);

    if (read_next(o) % 2) {
        read_leb(o, read_next(o) % 2 ? v : -v - 1, 5);
        return;
    }
    v = (int64_t)(read_next(o) % 128) - 64;
    read_leb(o, v, 6 + read_next(o) % 5);
}

/* A value past 32 bits in 5 bytes, or a small value in 6 to 10 bytes. */
static void read_unsigned_wide(read_out_t *o)
{
    if (read_next(o) % 2) {
        read_leb(o, (int64_t)((1ULL << 32) + read_next(o) % (7ULL << 32)), 5);
        return;
    }
    read_leb(o, (int64_t)(read_next(o) % 64), 6 + read_next(o) % 5);
}

/* 1 bit of the last of n bytes, past bit 31 and inside 64 bits. */
static uint8_t read_high(read_out_t *o, size_t n)
{
    int shift = (int)(7 * (n - 1));
    int low = shift < 32 ? 32 - shift : 0;
    int high = shift + 6 < 63 ? 6 : 63 - shift;

    return ((uint8_t)(1u << (low + (int)(read_next(o) % (uint64_t)(high
        - low + 1)))));
}

/* The number 12 in n bytes, with the bits high in the last byte. */
static void read_twelve(read_out_t *o, size_t n, uint8_t high)
{
    read_leb(o, 12, n);
    o->b[o->at - 1] |= high;
}

/* A number in 10 bytes: 9 bytes that the seed chooses, then the byte last. */
static void read_ten(read_out_t *o, uint8_t last)
{
    for (size_t i = 0; i < 9; i++)
        o->b[o->at++] = (uint8_t)(0x80 | read_next(o) % 128);
    o->b[o->at++] = last;
}

/* The number of a kind of a global, after its opcode. */
static void read_global_number(read_out_t *o, enum read_kind k)
{
    size_t n = k == READ_INIT_12 ? 1 + read_next(o) % 5
        : k == READ_INIT_WIDE ? 5 + read_next(o) % 6 : 6 + read_next(o) % 5;
    int32_t v = (int32_t)read_next(o);

    if (k == READ_S64_TEN)
        read_ten(o, read_next(o) % 2 ? 0x7F : 0);
    else if (k == READ_S64_WIDE)
        read_ten(o, (uint8_t)(1 + read_next(o) % 126));
    else if (k == READ_I32_OK)
        read_leb(o, v, read_least(v) + read_next(o) % (6 - read_least(v)));
    else if (k == READ_I32_WIDE)
        read_signed_wide(o, 32);
    else
        read_twelve(o, n, k == READ_INIT_WIDE ? read_high(o, n) : 0);
}

/* The body of a global section of 1 global of the kind k. */
static void read_global(read_out_t *o, enum read_kind k)
{
    bool v128 = k <= READ_INIT_LONG;
    bool i64 = k == READ_S64_TEN || k == READ_S64_WIDE;
    uint8_t head[] = { 1, v128 ? 0x7B : i64 ? 0x7E : 0x7F,
        (uint8_t)(read_next(o) % 2), v128 ? 0xFD : i64 ? 0x42 : 0x41 };
    static const uint8_t zero[16] = { };

    read_put(o, head, sizeof(head));
    read_global_number(o, k);
    read_put(o, zero, v128 ? 16 : 0);
    o->b[o->at++] = 0x0B;
}

/* The body of a memory section of 1 memory of the kind k. */
static void read_memory(read_out_t *o, enum read_kind k)
{
    bool wide = k == READ_U64_TEN || k == READ_U64_WIDE
        || k == READ_MEMARG64_OK;
    uint32_t least = (uint32_t)(read_next(o) % 65536);

    o->b[o->at++] = 1;
    o->b[o->at++] = wide ? SCAN_LIMITS_WIDE : 0;
    if (k == READ_U64_TEN)
        read_ten(o, (uint8_t)(read_next(o) % 2));
    else if (k == READ_U64_WIDE)
        read_ten(o, (uint8_t)(2 + read_next(o) % 126));
    else if (k == READ_MEM32_WIDE)
        read_unsigned_wide(o);
    else
        read_leb(o, k == READ_MEM32_OK ? least : 1, k == READ_MEM32_OK
            ? 1 + read_next(o) % 3 : 1);
}

/* The instructions of the function of the kind k, before its end. */
static void read_code(read_out_t *o, enum read_kind k)
{
    static const uint8_t load32[] = { 0x41, 0, 0x28, 2 };
    static const uint8_t load64[] = { 0x42, 0, 0x28, 2 };
    static const uint8_t types[] = { 0x40, 0x7F, 0x7E, 0x7D };

    if (k == READ_CODE_I32_WIDE)
        o->b[o->at++] = 0x41;
    if (k == READ_CODE_I32_WIDE)
        read_signed_wide(o, 32);
    if (k == READ_BLOCK_OK || k == READ_BLOCK_WIDE)
        o->b[o->at++] = 0x02;
    if (k == READ_BLOCK_OK)
        o->b[o->at++] = types[read_next(o) % 4];
    if (k == READ_BLOCK_WIDE)
        read_signed_wide(o, 33);
    read_put(o, k == READ_MEMARG64_OK ? load64 : load32, k == READ_MEMARG32_WIDE
        || k == READ_MEMARG64_OK ? 4 : 0);
    if (k == READ_MEMARG32_WIDE)
        read_unsigned_wide(o);
    if (k == READ_MEMARG64_OK)
        read_leb(o, (int64_t)((1ULL << 32) + read_next(o) % (1ULL << 40)), 6);
    o->b[o->at++] = k == READ_BLOCK_OK || k == READ_BLOCK_WIDE ? 0x0B : 0x1A;
}

/* A section of the id, with a body that fn writes, and its 1-byte size. */
static void read_section(read_out_t *o, uint8_t id, enum read_kind k,
    void (*fn)(read_out_t *, enum read_kind))
{
    size_t size;

    o->b[o->at++] = id;
    size = o->at++;
    fn(o, k);
    o->b[size] = (uint8_t)(o->at - size - 1);
}

/* The body of a code section of 1 function. */
static void read_function(read_out_t *o, enum read_kind k)
{
    size_t size;

    o->b[o->at++] = 1;
    size = o->at++;
    o->b[o->at++] = 0;
    read_code(o, k);
    o->b[o->at++] = 0x0B;
    o->b[size] = (uint8_t)(o->at - size - 1);
}

/* The body of a data section of 1 active segment with a wide s32 offset. */
static void read_data(read_out_t *o, enum read_kind k)
{
    (void)k;
    o->b[o->at++] = 1;
    o->b[o->at++] = 0;
    o->b[o->at++] = 0x41;
    read_signed_wide(o, 32);
    o->b[o->at++] = 0x0B;
    o->b[o->at++] = 0;
}

/* The module of the kind k. */
static size_t read_module(read_out_t *o, enum read_kind k)
{
    static const uint8_t head[] = { 0, 'a', 's', 'm', 1, 0, 0, 0 };
    static const uint8_t type[] = { 1, 4, 1, 0x60, 0, 0, 3, 2, 1, 0 };
    bool code = k == READ_CODE_I32_WIDE || k == READ_BLOCK_OK
        || k == READ_BLOCK_WIDE || k == READ_MEMARG32_WIDE
        || k == READ_MEMARG64_OK;
    bool memory = k == READ_U64_TEN || k == READ_U64_WIDE || k >= READ_MEM32_OK
        || k == READ_DATA_I32_WIDE;

    o->at = 0;
    read_put(o, head, sizeof(head));
    read_put(o, type, code ? sizeof(type) : 0);
    if (memory)
        read_section(o, 5, k, read_memory);
    if (!code && !memory)
        read_section(o, 6, k, read_global);
    if (code)
        read_section(o, 10, k, read_function);
    if (k == READ_DATA_I32_WIDE)
        read_section(o, 11, k, read_data);
    return (o->at);
}

int scan_reads_seed(uint32_t *reach, uint64_t seed)
{
    read_out_t o = { .x = seed * 0x2545F4914F6CDD1Du + 1 };
    char why[SCAN_REFUSED_WHY];
    uint32_t mutables;
    int failed = 0;

    for (int k = 0; k < SCAN_READS; k++) {
        bool valid = k == READ_INIT_12 || k == READ_U64_TEN || k == READ_S64_TEN
            || k == READ_I32_OK || k == READ_BLOCK_OK || k == READ_MEM32_OK
            || k == READ_MEMARG64_OK;
        bool refused = scan_refused(o.b, read_module(&o, (enum read_kind)k),
            why, &mutables);

        reach[k]++;
        if (refused == valid) {
            printf("seed %llu: %s %s\n", (unsigned long long)seed,
                READ_NAMES[k], refused ? why : "accepted");
            failed = 1;
        }
    }
    return (failed);
}

int scan_reads_reached(const uint32_t *reach)
{
    int missed = 0;

    for (int k = 0; k < SCAN_READS; k++)
        printf(" %s %u", READ_NAMES[k], reach[k]);
    printf("\n");
    for (int k = 0; k < SCAN_READS; k++) {
        if (!reach[k]) {
            printf("the seeds did not reach %s\n", READ_NAMES[k]);
            missed = 1;
        }
    }
    return (missed);
}

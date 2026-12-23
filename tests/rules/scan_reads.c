/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the check reads each number at the width that the engine reads, and
** refuses a number past it, though its low bits read as a valid number.
** Each seed makes 1 small module of each kind:
**   init-12          global of v128: the u32 after 0xFD is 12 in 1 to 5 bytes;
**   init-wide        the same 12 in 5 to 10 bytes, with 1 bit from 32 to 63;
**   init-long        the same 12 in 6 to 10 bytes, and no other bit;
**   u64-ten          memory of 64 bits (flag 0x04): its u64 first size takes
**                    10 bytes, the last 0 or 1;
**   u64-wide         the same, with a last byte of 2 to 127: bits past 64;
**   s64-ten          global of i64: its s64 takes 10 bytes, the last 0 or 0x7F;
**   s64-wide         the same, with any other last byte;
**   i32-ok           global of i32: an s32 in range, in at most 5 bytes;
**   i32-wide         the same global, with an s32 past its range, or past 5
**                    bytes;
**   data-i32-wide    the s32 offset of a data segment, past its width;
**   code-i32-wide    i32.const in a function, past its width;
**   block-ok         a block of a 1-byte type, or of a type index of 0 to
**                    2^32 - 1 in at most 5 bytes;
**   block-wide       a block whose s33 type is past its range, or past 5 bytes;
**   block-neg        a block whose negative type is no type code: a 1-byte
**                    value that names no type, or a value of 2 to 5 bytes;
**   mem32-ok         memory of 32 bits: a u32 first size in at most 5 bytes;
**   mem32-wide       the same, with a first size past 32 bits, or past 5 bytes;
**   mem-flags        memory with a flag that has a bit past 0x07, and no most
**                    size, so the rest of the module reads;
**   memarg32-wide    i32.load on a memory of 32 bits: a u32 offset past 32
**                    bits, or past 5 bytes;
**   memarg64-ok      i32.load with an i64 address on a memory of 64 bits: a
**                    u64 offset past 32 bits;
**   memarg-index-64  memories of 32 and 64 bits: i32.load names memory 1 by
**                    bit 6 of its alignment, with a u64 offset past 32 bits;
**   memarg-index-32  memories of 64 and 32 bits: the same load on memory 1,
**                    with a u32 offset past 32 bits, or past 5 bytes;
**   memarg-import64  an imported memory of 64 bits: a u64 offset past 32 bits.
** The check accepts each kind that the table marks valid, and refuses each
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
    READ_BLOCK_NEG,
    READ_MEM32_OK,
    READ_MEM32_WIDE,
    READ_MEM_FLAGS,
    READ_MEMARG32_WIDE,
    READ_MEMARG64_OK,
    READ_MEMARG_INDEX64,
    READ_MEMARG_INDEX32,
    READ_MEMARG_IMPORT64
};

/* The name of a kind, whether the check loads it, and its sections. */
typedef struct {
    const char *name;
    bool valid;
    bool code;
    bool memory;
} read_kind_t;

static const read_kind_t READ_KINDS[SCAN_READS] = {
    { "init-12", true, false, false },
    { "init-wide", false, false, false },
    { "init-long", false, false, false },
    { "u64-ten", true, false, true },
    { "u64-wide", false, false, true },
    { "s64-ten", true, false, false },
    { "s64-wide", false, false, false },
    { "i32-ok", true, false, false },
    { "i32-wide", false, false, false },
    { "data-i32-wide", false, false, true },
    { "code-i32-wide", false, true, false },
    { "block-ok", true, true, false },
    { "block-wide", false, true, false },
    { "block-neg", false, true, false },
    { "mem32-ok", true, false, true },
    { "mem32-wide", false, false, true },
    { "mem-flags", false, false, true },
    { "memarg32-wide", false, true, true },
    { "memarg64-ok", true, true, true },
    { "memarg-index-64", true, true, true },
    { "memarg-index-32", false, true, true },
    { "memarg-import64", true, true, false }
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

/*
** The value v in n bytes of LEB128: 7 bits a byte, with the sign kept. The
** bits of the first 9 bytes are bits of v as an unsigned number, so no shift
** of a negative number is made. The 10th byte holds the sign.
*/
static void read_leb(read_out_t *o, int64_t v, size_t n)
{
    for (size_t i = 0; i < n; i++) {
        uint64_t bits = i < 9 ? (uint64_t)v >> (7 * i) : (v < 0 ? 0x7F : 0);
        uint8_t low = (uint8_t)(bits & 0x7F);

        o->b[o->at++] = (uint8_t)(low | (i + 1 < n ? 0x80 : 0));
    }
}

/* The fewest bytes of the signed value v. */
static size_t read_least(int64_t v)
{
    size_t n = 1;

    while (n < 10 && (v < -((int64_t)1 << (7 * n - 1))
        || v >= (int64_t)1 << (7 * n - 1)))
        n++;
    return (n);
}

/* The signed value v in its fewest bytes up to 5, chosen by the seed. */
static void read_fit(read_out_t *o, int64_t v)
{
    size_t least = read_least(v);

    read_leb(o, v, least + read_next(o) % (6 - least));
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

/* A u64 offset past 32 bits, in 6 bytes. */
static void read_offset64(read_out_t *o)
{
    read_leb(o, (int64_t)((1ULL << 32) + read_next(o) % (1ULL << 40)), 6);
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

    if (k == READ_S64_TEN)
        read_ten(o, read_next(o) % 2 ? 0x7F : 0);
    else if (k == READ_S64_WIDE)
        read_ten(o, (uint8_t)(1 + read_next(o) % 126));
    else if (k == READ_I32_OK)
        read_fit(o, (int32_t)read_next(o));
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

/* The flag and the first size of 1 memory of the kind k. */
static void read_limits(read_out_t *o, enum read_kind k)
{
    bool wide = k == READ_U64_TEN || k == READ_U64_WIDE
        || k == READ_MEMARG64_OK;

    o->b[o->at++] = k == READ_MEM_FLAGS
        ? (uint8_t)((8 + read_next(o) % 248) & 0xFE)
        : wide ? SCAN_LIMITS_WIDE : 0;
    if (k == READ_U64_TEN)
        read_ten(o, (uint8_t)(read_next(o) % 2));
    else if (k == READ_U64_WIDE)
        read_ten(o, (uint8_t)(2 + read_next(o) % 126));
    else if (k == READ_MEM32_WIDE)
        read_unsigned_wide(o);
    else if (k == READ_MEM32_OK)
        read_fit(o, (int64_t)(read_next(o) % (1ULL << 32)));
    else
        o->b[o->at++] = 1;
}

/*
** The body of a memory section of the kind k: 1 memory, or 2 for the kinds of
** a memory index, where memory 1 has the width of the kind.
*/
static void read_memory(read_out_t *o, enum read_kind k)
{
    bool two = k == READ_MEMARG_INDEX64 || k == READ_MEMARG_INDEX32;
    uint8_t pair[] = { 2, k == READ_MEMARG_INDEX32 ? SCAN_LIMITS_WIDE : 0, 1,
        k == READ_MEMARG_INDEX64 ? SCAN_LIMITS_WIDE : 0, 1 };

    if (two) {
        read_put(o, pair, sizeof(pair));
        return;
    }
    o->b[o->at++] = 1;
    read_limits(o, k);
}

/* The body of an import section of 1 memory of 64 bits, "e" "m". */
static void read_import(read_out_t *o, enum read_kind k)
{
    static const uint8_t one[] = { 1, 1, 'e', 1, 'm', 2, SCAN_LIMITS_WIDE, 1 };

    (void)k;
    read_put(o, one, sizeof(one));
}

/* The type of a block of the kind block-ok or block-neg. */
static void read_block_type(read_out_t *o, enum read_kind k)
{
    static const uint8_t types[] = { 0x40, 0x7F, 0x7E, 0x7D, 0x7C, 0x7B, 0x70,
        0x6F };
    int64_t named = read_next(o) % 2 ? -6 - (int64_t)(read_next(o) % 10)
        : -18 - (int64_t)(read_next(o) % 46);

    if (k == READ_BLOCK_OK && read_next(o) % 2)
        o->b[o->at++] = types[read_next(o) % sizeof(types)];
    else if (k == READ_BLOCK_OK)
        read_fit(o, (int64_t)(read_next(o) % (1ULL << 32)));
    else if (read_next(o) % 2)
        read_leb(o, named, 1);
    else
        read_leb(o, -1 - (int64_t)(read_next(o) % 64), 2 + read_next(o) % 4);
}

/* The load of a memarg kind: its address, opcode and alignment. */
static void read_load(read_out_t *o, enum read_kind k)
{
    bool index = k == READ_MEMARG_INDEX64 || k == READ_MEMARG_INDEX32;
    bool i64 = k == READ_MEMARG64_OK || k == READ_MEMARG_INDEX64
        || k == READ_MEMARG_IMPORT64;
    uint8_t load[] = { i64 ? 0x42 : 0x41, 0, 0x28, index ? 0x42 : 2, 1 };

    read_put(o, load, index ? 5 : 4);
    if (k == READ_MEMARG32_WIDE || k == READ_MEMARG_INDEX32)
        read_unsigned_wide(o);
    else
        read_offset64(o);
}

/* The instructions of the function of the kind k, before its end. */
static void read_code(read_out_t *o, enum read_kind k)
{
    bool block = k == READ_BLOCK_OK || k == READ_BLOCK_WIDE
        || k == READ_BLOCK_NEG;

    if (k == READ_CODE_I32_WIDE)
        o->b[o->at++] = 0x41;
    if (k == READ_CODE_I32_WIDE)
        read_signed_wide(o, 32);
    if (block)
        o->b[o->at++] = 0x02;
    if (k == READ_BLOCK_WIDE)
        read_signed_wide(o, 33);
    else if (block)
        read_block_type(o, k);
    if (!block && k != READ_CODE_I32_WIDE)
        read_load(o, k);
    o->b[o->at++] = block ? 0x0B : 0x1A;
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

/* The module of the kind k, with its sections in the order of the format. */
static size_t read_module(read_out_t *o, enum read_kind k)
{
    static const uint8_t head[] = { 0, 'a', 's', 'm', 1, 0, 0, 0 };
    static const uint8_t type[] = { 1, 4, 1, 0x60, 0, 0 };
    static const uint8_t function[] = { 3, 2, 1, 0 };
    const read_kind_t *kind = &READ_KINDS[k];

    o->at = 0;
    read_put(o, head, sizeof(head));
    read_put(o, type, kind->code ? sizeof(type) : 0);
    if (k == READ_MEMARG_IMPORT64)
        read_section(o, 2, k, read_import);
    read_put(o, function, kind->code ? sizeof(function) : 0);
    if (kind->memory)
        read_section(o, 5, k, read_memory);
    if (!kind->code && !kind->memory)
        read_section(o, 6, k, read_global);
    if (kind->code)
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
        bool refused = scan_refused(o.b, read_module(&o, (enum read_kind)k),
            why, &mutables);

        reach[k]++;
        if (refused == READ_KINDS[k].valid) {
            printf("seed %llu: %s %s\n", (unsigned long long)seed,
                READ_KINDS[k].name, refused ? why : "accepted");
            failed = 1;
        }
    }
    return (failed);
}

int scan_reads_reached(const uint32_t *reach)
{
    int missed = 0;

    for (int k = 0; k < SCAN_READS; k++)
        printf(" %s %u", READ_KINDS[k].name, reach[k]);
    printf("\n");
    for (int k = 0; k < SCAN_READS; k++) {
        if (!reach[k]) {
            printf("the seeds did not reach %s\n", READ_KINDS[k].name);
            missed = 1;
        }
    }
    return (missed);
}

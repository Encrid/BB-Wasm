/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: bridge_get_slice gives the slice of the header that the doc states,
** include/bridge_wasm_slice.h: a header that is not of 152 bytes is slice 0
** of 1, and a header of 152 bytes is its slice, or slice 0 of 0 when the
** count is 0 or the slice is not below it. bridge_slice_first and
** bridge_slice_end give the rows of that slice, and the slices 0 to n - 1 of
** a table cover each row 1 time.
** Usage: slice-rules <seeds>. The program reads the header from an array of
** its own, in place of the own memory of a module. Each seed makes 1 header
** of each kind first: of 148 bytes, a slice below its count, a slice not below
** its count, and a count of 0 with a slice that is not 0. Then it makes
** headers of seeded sizes and slices, and tables of seeded rows. Each kind
** must be reached across the seeds. A program of a cut of the header must
** fail by this claim.
*/
#include <stdio.h>
#include <string.h>

#pragma clang diagnostic ignored "-Wignored-attributes"
#pragma clang diagnostic ignored "-Wunknown-attributes"

#include "bridge_wasm_slice.h"

constexpr int RULE_ROUNDS = 64;
constexpr uint32_t RULE_OLD = sizeof(bridge_header_t);
constexpr uint32_t RULE_SPLIT = BRIDGE_HEADER_SPLIT;

enum rule_reach : uint8_t {
    R_OLD = 0,
    R_BELOW,
    R_PAST,
    R_ZERO,
    R_COUNT
};

static const char *const RULE_REACH[R_COUNT] = {
    "old-header", "slice-below-its-count", "slice-not-below-its-count",
    "count-of-0"
};

static uint8_t rule_own[256];
static uint64_t rule_x;
static uint32_t rule_reach[R_COUNT];

uint32_t acc_get_own_32(uint32_t at)
{
    uint32_t v = 0;

    if (at + sizeof(v) <= sizeof(rule_own))
        memcpy(&v, rule_own + at, sizeof(v));
    return (v);
}

static uint32_t next(uint32_t n)
{
    rule_x ^= rule_x << 13;
    rule_x ^= rule_x >> 7;
    rule_x ^= rule_x << 17;
    return ((uint32_t)(rule_x % n));
}

static void put_header(uint32_t size, uint32_t slice, uint32_t slices)
{
    uint32_t packed = slice | slices << 16;

    memcpy(rule_own + offsetof(bridge_header_t, size), &size, sizeof(size));
    memcpy(rule_own + BRIDGE_SLICE_AT, &packed, sizeof(packed));
}

/* The slice of the doc, for a header. */
static void model(uint32_t size, uint32_t slice, uint32_t slices,
    uint32_t out[2])
{
    out[0] = 0;
    out[1] = 1;
    if (size != RULE_SPLIT)
        return;
    out[1] = 0;
    if (slices && slice < slices) {
        out[0] = slice;
        out[1] = slices;
    }
}

static int check_rows(unsigned long long seed, const uint32_t want[2],
    uint32_t rows)
{
    uint32_t first = want[1] ? (uint32_t)((uint64_t)rows * want[0] / want[1])
        : 0;
    uint32_t end = want[1] ? (uint32_t)((uint64_t)rows * (want[0] + 1)
        / want[1]) : 0;

    if (bridge_slice_first(rows) != first || bridge_slice_end(rows) != end)
        return (printf("seed %llu: slice %u of %u of %u rows walks %u to %u, "
            "and the doc says %u to %u\n", seed, want[0], want[1], rows,
            bridge_slice_first(rows), bridge_slice_end(rows), first, end), 1);
    return (0);
}

/* The slices 0 to n - 1 of a table: each one starts at the end of the one
** before it, and the last one ends at the count of rows. */
static int check_cover(unsigned long long seed, uint32_t rows)
{
    uint32_t n = 1 + next(16);
    uint32_t at = 0;

    for (uint32_t k = 0; k < n; k++) {
        put_header(RULE_SPLIT, k, n);
        if (bridge_slice_first(rows) != at)
            return (printf("seed %llu: slice %u of %u of %u rows starts at "
                "%u, not at %u\n", seed, k, n, rows, bridge_slice_first(rows),
                at), 1);
        at = bridge_slice_end(rows);
    }
    if (at != rows)
        return (printf("seed %llu: %u slices of %u rows end at %u\n", seed, n,
            rows, at), 1);
    return (0);
}

static int check_one(unsigned long long seed, uint32_t size, uint32_t slice,
    uint32_t slices)
{
    uint32_t want[2];
    uint32_t rows = next(100'000);
    bridge_slice_t got;

    model(size, slice, slices, want);
    put_header(size, slice, slices);
    got = bridge_get_slice();
    rule_reach[size != RULE_SPLIT ? R_OLD : !slices ? R_ZERO : slice < slices
        ? R_BELOW : R_PAST]++;
    if (got.slice != want[0] || got.slices != want[1])
        return (printf("seed %llu: a header of %u bytes with slice %u of %u "
            "gives slice %u of %u, and the doc says %u of %u\n", seed, size,
            slice, slices, got.slice, got.slices, want[0], want[1]), 1);
    return (check_rows(seed, want, rows) || check_cover(seed, rows));
}

static int check_seed(unsigned long long seed)
{
    static const uint32_t sizes[4] = { RULE_OLD, RULE_SPLIT, RULE_SPLIT,
        RULE_OLD - 12 };
    uint32_t slices = 1 + next(0xFFFF);
    uint32_t slice = next(slices);
    uint32_t past = slices + next(0x10000 - slices);
    uint32_t zero = 1 + next(0xFFFF);
    int fail = check_one(seed, RULE_OLD, slice, slices)
        || check_one(seed, RULE_SPLIT, slice, slices)
        || check_one(seed, RULE_SPLIT, past, slices)
        || check_one(seed, RULE_SPLIT, zero, 0);
    uint32_t size;

    for (int k = 0; k < RULE_ROUNDS && !fail; k++) {
        size = sizes[next(4)];
        slice = next(64);
        slices = next(64);
        fail = check_one(seed, size, slice, slices);
    }
    return (fail);
}

int main(int argc, char **argv)
{
    FILE *f = argc == 2 ? fopen(argv[1], "r") : nullptr;
    unsigned long long seed;
    int count = 0;
    int fail = 0;
    int missed = 0;

    setvbuf(stdout, nullptr, _IONBF, 0);
    if (!f)
        return (printf("usage: slice-rules <seeds>\n"), 2);
    while (fscanf(f, "%llu", &seed) == 1) {
        rule_x = seed * 2'685'821'657'736'338'717ull + 1;
        fail += check_seed(seed);
        count++;
    }
    fclose(f);
    printf("reach:");
    for (int r = 0; r < R_COUNT; r++)
        printf(" %s %u", RULE_REACH[r], rule_reach[r]);
    printf("\n");
    for (int r = 0; r < R_COUNT; r++) {
        if (!rule_reach[r]) {
            printf("the seeds did not reach %s\n", RULE_REACH[r]);
            missed = 1;
        }
    }
    printf("the slices: %d seeds, %d fail\n", count, fail);
    return (fail || missed || !count);
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the check refuses each cut or changed copy of a valid module, and
** never accepts it. The valid module is the accessor module of the check.
** Argument "--wrong" cuts at a section end instead, so the rule must fail.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "wasm_scan.h"

constexpr int RULE_TRIES = 64;
constexpr size_t RULE_SECTIONS = 64;

static uint64_t rule_next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static size_t rule_ends(const uint8_t *b, size_t len, size_t *ends)
{
    size_t at = 8;
    size_t n = 0;

    while (at < len && n < RULE_SECTIONS) {
        uint64_t size = 0;
        uint32_t shift = 0;

        at++;
        while (b[at] & 0x80) {
            size |= (uint64_t)(b[at++] & 0x7F) << shift;
            shift += 7;
        }
        size |= (uint64_t)b[at++] << shift;
        at += size;
        ends[n++] = at;
    }
    return (n);
}

static bool rule_is_end(const size_t *ends, size_t n, size_t cut)
{
    size_t i = 0;

    while (i < n) {
        if (ends[i] == cut)
            return (true);
        i++;
    }
    return (cut == 8);
}

static int rule_seed(uint64_t seed, bool wrong, const uint8_t *base,
    size_t len, const size_t *ends, size_t n)
{
    uint8_t *copy = malloc(len);
    char why[SCAN_REFUSED_WHY];
    uint32_t mutables;
    uint64_t x = seed * 0x9E3779B97F4A7C15u + 1;
    int t = 0;

    while (copy && t < RULE_TRIES) {
        size_t cut = 0;

        memcpy(copy, base, len);
        if (rule_next(&x) % 4 == 0) {
            copy[4 + rule_next(&x) % 4] ^= (uint8_t)(1 + rule_next(&x) % 255);
            cut = len;
        } else if (wrong) {
            cut = ends[rule_next(&x) % (n - 1)];
        } else {
            do
                cut = rule_next(&x) % len;
            while (rule_is_end(ends, n, cut));
        }
        if (!scan_refused(copy, cut, why, &mutables)) {
            printf("seed %llu: accepted a cut module of %zu of %zu bytes\n",
                (unsigned long long)seed, cut, len);
            free(copy);
            return (1);
        }
        t++;
    }
    free(copy);
    return (copy ? 0 : 1);
}

int main(int argc, char **argv)
{
    size_t len = 0;
    const uint8_t *base = scan_acc(&len);
    size_t ends[RULE_SECTIONS];
    size_t n = rule_ends(base, len, ends);
    bool wrong = argc > 2 && strcmp(argv[2], "--wrong") == 0;
    char why[SCAN_REFUSED_WHY];
    uint32_t mutables;
    unsigned long long seed;
    int seeds = 0;
    int fail = 0;
    FILE *f = argc > 1 ? fopen(argv[1], "r") : nullptr;

    if (!f || n < 2 || scan_refused(base, len, why, &mutables)) {
        printf("scan_closed: no seed file, or the valid module is refused\n");
        return (1);
    }
    while (fscanf(f, "%llu", &seed) == 1) {
        fail += rule_seed(seed, wrong, base, len, ends, n);
        seeds++;
    }
    fclose(f);
    printf("scan_closed: %d seeds, %d fail\n", seeds, fail);
    return (fail ? 1 : 0);
}

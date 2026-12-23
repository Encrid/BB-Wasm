/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: the check refuses each cut or changed copy of a valid module, and
** never accepts it. The valid module is the accessor module of the check.
** Each seed makes 1 copy of each kind first, then copies of a kind that the
** seed chooses:
**   version  a changed byte of the version;
**   header   a cut inside the 8 bytes of the header;
**   section  a cut inside a section;
**   number   a cut just after a byte of a number that says more bytes come;
**   size     the same cut in the size of a section, so the check reads that
**            number before it knows the section ends past the cut.
** Each kind must be reached across the seeds, else the rule fails.
** Each copy ends at the last byte before a page that no read may reach. A
** read past the cut faults there: the rule catches the fault, counts it, and
** fails, so a check of the end that is cut out fails by the claim "refused,
** and no read past the cut", not by a crash.
** Each seed also makes 1 module of each read of a number, with 1 item:
**   init-12    a global of v128: the u32 after 0xFD is 12 in 1 to 5 bytes;
**   init-wide  the same 12 in 5 to 10 bytes, with 1 bit from 32 to 63;
**   init-long  the same 12 in 6 to 10 bytes, and no other bit;
**   u64-ten    a memory whose u64 first size takes 10 bytes, the last 0 or 1;
**   u64-wide   the same, with a last byte of 2 to 127: bits past 64;
**   s64-ten    a global of i64 whose s64 value takes 10 bytes, the last 0
**              or 0x7F, the sign of bit 63;
**   s64-wide   the same, with any other last byte.
** The check accepts init-12, u64-ten and s64-ten, and refuses each other,
** though the low bits of each read as a valid number.
** A variant of the program with a check of the source cut out must fail.
*/
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
    #include <windows.h>
#else
    #include <signal.h>
    #include <sys/mman.h>
#endif

#include "wasm_scan.h"

constexpr int RULE_TRIES = 64;
constexpr size_t RULE_GRANULE = 65536;

/* The pages of the copies: rw bytes, then 1 granule that no read may reach. */
static uint8_t *rule_pages;
static size_t rule_rw;
static volatile uint32_t rule_faults;

static bool rule_in_guard(uintptr_t at)
{
    return (at >= (uintptr_t)rule_pages + rule_rw
        && at < (uintptr_t)rule_pages + rule_rw + RULE_GRANULE);
}

#ifdef _WIN32

static void rule_guard(bool open)
{
    DWORD old;

    (void)VirtualProtect(rule_pages + rule_rw, RULE_GRANULE,
        open ? PAGE_READONLY : PAGE_NOACCESS, &old);
}

/* A read in the guard: count it, open the guard, and run the read again. */
static LONG CALLBACK rule_caught(EXCEPTION_POINTERS *e)
{
    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION
        || !rule_in_guard((uintptr_t)e->ExceptionRecord->ExceptionInformation[1]))
        return (EXCEPTION_CONTINUE_SEARCH);
    rule_faults++;
    rule_guard(true);
    return (EXCEPTION_CONTINUE_EXECUTION);
}

static bool rule_pages_make(size_t len)
{
    rule_rw = (len + RULE_GRANULE - 1) / RULE_GRANULE * RULE_GRANULE;
    rule_pages = VirtualAlloc(nullptr, rule_rw + RULE_GRANULE,
        MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!rule_pages || !AddVectoredExceptionHandler(1, rule_caught))
        return (false);
    rule_guard(false);
    return (true);
}

#else

static void rule_guard(bool open)
{
    (void)mprotect(rule_pages + rule_rw, RULE_GRANULE,
        open ? PROT_READ : PROT_NONE);
}

/* A read in the guard: count it, open the guard, and run the read again. */
static void rule_caught(int sig, siginfo_t *info, void *context)
{
    (void)context;
    if (!rule_in_guard((uintptr_t)info->si_addr)) {
        signal(sig, SIG_DFL);
        return;
    }
    rule_faults++;
    rule_guard(true);
}

static bool rule_pages_make(size_t len)
{
    struct sigaction act = { };

    rule_rw = (len + RULE_GRANULE - 1) / RULE_GRANULE * RULE_GRANULE;
    rule_pages = mmap(nullptr, rule_rw + RULE_GRANULE, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (rule_pages == MAP_FAILED)
        return (false);
    act.sa_sigaction = rule_caught;
    act.sa_flags = SA_SIGINFO;
    sigemptyset(&act.sa_mask);
    if (sigaction(SIGSEGV, &act, nullptr) || sigaction(SIGBUS, &act, nullptr))
        return (false);
    rule_guard(false);
    return (true);
}

#endif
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

enum rule_kind : uint8_t {
    RULE_VERSION = 0,
    RULE_HEADER,
    RULE_SECTION,
    RULE_NUMBER,
    RULE_SIZE,
    RULE_KINDS
};

static const char *const RULE_KIND_NAMES[RULE_KINDS] = {
    "version", "header", "section", "number", "size"
};

typedef struct {
    const uint8_t *base;
    size_t len;
    const size_t *ends;
    size_t n;
    size_t numbers[4096];
    size_t sizes[RULE_SECTIONS];
    size_t size_count;
    size_t number_count;
    uint32_t reach[RULE_KINDS];
    uint32_t reads[7];
} rule_input_t;

/* The cut of a copy of the kind k, after a change of the copy if k needs it. */
static size_t rule_cut(rule_input_t *in, uint8_t *copy, uint64_t *x,
    enum rule_kind k)
{
    size_t cut;

    if (k == RULE_VERSION) {
        copy[4 + rule_next(x) % 4] ^= (uint8_t)(1 + rule_next(x) % 255);
        return (in->len);
    }
    if (k == RULE_HEADER)
        return (rule_next(x) % 8);
    if (k == RULE_NUMBER)
        return (in->numbers[rule_next(x) % in->number_count]);
    if (k == RULE_SIZE)
        return (in->sizes[rule_next(x) % in->size_count]);
    do
        cut = 8 + rule_next(x) % (in->len - 8);
    while (rule_is_end(in->ends, in->n, cut));
    return (cut);
}

static int rule_seed(rule_input_t *in, uint64_t seed)
{
    uint8_t *copy = malloc(in->len);
    char why[SCAN_REFUSED_WHY];
    uint32_t mutables;
    uint64_t x = seed * 0x9E3779B97F4A7C15u + 1;
    int failed = copy ? 0 : 1;
    int t = 0;

    while (copy && !failed && t < RULE_TRIES) {
        enum rule_kind k = t < RULE_KINDS ? (enum rule_kind)t
            : (enum rule_kind)(rule_next(&x) % RULE_KINDS);
        size_t cut;

        uint8_t *at;
        bool refused;

        memcpy(copy, in->base, in->len);
        cut = rule_cut(in, copy, &x, k);
        in->reach[k]++;
        at = rule_pages + rule_rw - cut;
        memcpy(at, copy, cut);
        rule_faults = 0;
        refused = scan_refused(at, cut, why, &mutables);
        if (rule_faults)
            rule_guard(false);
        if (!refused || rule_faults) {
            printf("seed %llu: %s a copy of the kind %s, cut at %zu of %zu "
                "bytes\n", (unsigned long long)seed, refused ? "read past the "
                "cut of" : "accepted", RULE_KIND_NAMES[k], cut, in->len);
            failed = 1;
        }
        t++;
    }
    free(copy);
    return (failed);
}

/* Whether the byte at p is a byte of the size of a section. */
static bool rule_is_size(const rule_input_t *in, size_t p)
{
    size_t start = 8;

    for (size_t i = 0; i < in->n; i++) {
        size_t at = start + 1;

        while (at < in->len && (in->base[at] & 0x80) && at != p)
            at++;
        if (at == p)
            return (true);
        start = in->ends[i];
    }
    return (false);
}

/* The cuts just after a byte of a number that says more bytes come. */
static void rule_numbers(rule_input_t *in)
{
    size_t p = 9;

    in->number_count = 0;
    while (p < in->len && in->number_count < 4096) {
        if ((in->base[p - 1] & 0x80) && !rule_is_end(in->ends, in->n, p))
            in->numbers[in->number_count++] = p;
        if ((in->base[p - 1] & 0x80) && rule_is_size(in, p - 1)
            && in->size_count < RULE_SECTIONS)
            in->sizes[in->size_count++] = p;
        p++;
    }
}

enum rule_read : uint8_t {
    READ_INIT_12 = 0,
    READ_INIT_WIDE,
    READ_INIT_LONG,
    READ_U64_TEN,
    READ_U64_WIDE,
    READ_S64_TEN,
    READ_S64_WIDE,
    RULE_READS
};

static const char *const RULE_READ_NAMES[RULE_READS] = {
    "init-12", "init-wide", "init-long", "u64-ten", "u64-wide", "s64-ten",
    "s64-wide"
};

/* The number 12 in n bytes, with the bits high in the last byte. */
static size_t rule_twelve(uint8_t *b, size_t n, uint8_t high)
{
    for (size_t i = 0; i < n; i++)
        b[i] = (uint8_t)((i ? 0 : 12) | (i + 1 < n ? 0x80 : 0));
    b[n - 1] |= high;
    return (n);
}

/* A number in 10 bytes: 9 bytes that the seed chooses, then the byte last. */
static size_t rule_ten(uint8_t *b, uint64_t *x, uint8_t last)
{
    for (size_t i = 0; i < 9; i++)
        b[i] = (uint8_t)(0x80 | rule_next(x) % 128);
    b[9] = last;
    return (10);
}

/*
** 1 bit of the last of n bytes, past bit 31 of the number and inside its 64
** bits, as a number reads no bit past 64.
*/
static uint8_t rule_high(size_t n, uint64_t *x)
{
    int shift = (int)(7 * (n - 1));
    int low = shift < 32 ? 32 - shift : 0;
    int high = shift + 6 < 63 ? 6 : 63 - shift;

    return ((uint8_t)(1u << (low + (int)(rule_next(x) % (uint64_t)(high - low
        + 1)))));
}

/* The number of a read of the kind k, at b. */
static size_t rule_number(uint8_t *b, uint64_t *x, enum rule_read k)
{
    size_t n = k == READ_INIT_12 ? 1 + rule_next(x) % 5
        : k == READ_INIT_WIDE ? 5 + rule_next(x) % 6 : 6 + rule_next(x) % 5;

    if (k == READ_U64_TEN)
        return (rule_ten(b, x, (uint8_t)(rule_next(x) % 2)));
    if (k == READ_U64_WIDE)
        return (rule_ten(b, x, (uint8_t)(2 + rule_next(x) % 126)));
    if (k == READ_S64_TEN)
        return (rule_ten(b, x, rule_next(x) % 2 ? 0x7F : 0));
    if (k == READ_S64_WIDE)
        return (rule_ten(b, x, (uint8_t)(1 + rule_next(x) % 126)));
    return (rule_twelve(b, n, k == READ_INIT_WIDE ? rule_high(n, x) : 0));
}

/*
** A module of 1 section that holds 1 item with the number of k: a global of
** v128 (init kinds), a memory with that first size (u64 kinds), or a global
** of i64 (s64 kinds).
*/
static size_t rule_read_module(uint8_t *b, uint64_t *x, enum rule_read k)
{
    static const uint8_t head[] = { 0, 'a', 's', 'm', 1, 0, 0, 0 };
    bool memory = k == READ_U64_TEN || k == READ_U64_WIDE;
    bool v128 = k <= READ_INIT_LONG;
    size_t at = sizeof(head) + 2;

    memcpy(b, head, sizeof(head));
    b[sizeof(head)] = memory ? 5 : 6;
    b[at++] = 1;
    b[at++] = memory ? 0 : v128 ? 0x7B : 0x7E;
    if (!memory) {
        b[at++] = (uint8_t)(rule_next(x) % 2);
        b[at++] = v128 ? 0xFD : 0x42;
    }
    at += rule_number(b + at, x, k);
    memset(b + at, 0, v128 ? 16 : 0);
    at += v128 ? 16 : 0;
    if (!memory)
        b[at++] = 0x0B;
    b[sizeof(head) + 1] = (uint8_t)(at - sizeof(head) - 2);
    return (at);
}

/* The modules of the number reads of a seed, 1 of each kind. */
static int rule_reads(uint32_t *reach, uint64_t seed)
{
    uint8_t b[64];
    char why[SCAN_REFUSED_WHY];
    uint32_t mutables;
    uint64_t x = seed * 0x2545F4914F6CDD1Du + 1;
    int failed = 0;

    for (int k = 0; k < RULE_READS; k++) {
        bool valid = k == READ_INIT_12 || k == READ_U64_TEN
            || k == READ_S64_TEN;
        size_t len = rule_read_module(b, &x, (enum rule_read)k);
        bool refused = scan_refused(b, len, why, &mutables);

        reach[k]++;
        if (refused == valid) {
            printf("seed %llu: %s %s\n", (unsigned long long)seed,
                RULE_READ_NAMES[k], refused ? why : "accepted");
            failed = 1;
        }
    }
    return (failed);
}

/* Prints the reach of the reads, and gives 1 if a kind is not reached. */
static int rule_read_reached(const rule_input_t *in)
{
    int missed = 0;

    for (int k = 0; k < RULE_READS; k++)
        printf(" %s %u", RULE_READ_NAMES[k], in->reads[k]);
    printf("\n");
    for (int k = 0; k < RULE_READS; k++) {
        if (!in->reads[k]) {
            printf("the seeds did not reach %s\n", RULE_READ_NAMES[k]);
            missed = 1;
        }
    }
    return (missed);
}

static int rule_reached(const rule_input_t *in)
{
    int missed;

    printf("reach:");
    for (int k = 0; k < RULE_KINDS; k++)
        printf(" %s %u", RULE_KIND_NAMES[k], in->reach[k]);
    missed = rule_read_reached(in);
    for (int k = 0; k < RULE_KINDS; k++) {
        if (!in->reach[k]) {
            printf("the seeds did not reach %s\n", RULE_KIND_NAMES[k]);
            missed = 1;
        }
    }
    return (missed);
}

int main(int argc, char **argv)
{
    static rule_input_t in;
    size_t ends[RULE_SECTIONS];
    char why[SCAN_REFUSED_WHY];
    uint32_t mutables;
    unsigned long long seed;
    int seeds = 0;
    int fail = 0;
    FILE *f = argc == 2 ? fopen(argv[1], "r") : nullptr;

    in.base = scan_acc(&in.len);
    in.n = rule_ends(in.base, in.len, ends);
    in.ends = ends;
    rule_numbers(&in);
    if (!f || in.n < 2 || !in.number_count || !in.size_count || !rule_pages_make(in.len)
        || scan_refused(in.base, in.len, why, &mutables)) {
        printf("scan_closed: no seed file, or the valid module is refused\n");
        return (f && fclose(f), 1);
    }
    while (fscanf(f, "%llu", &seed) == 1) {
        fail += rule_seed(&in, seed);
        fail += rule_reads(in.reads, seed);
        seeds++;
    }
    fclose(f);
    fail += rule_reached(&in);
    printf("scan_closed: %d seeds, %d fail\n", seeds, fail);
    return (fail ? 1 : 0);
}

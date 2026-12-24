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
** and no read past the cut", not by a crash. After such a read the scan can run
** on past that page too. Then the rule ends there, with a line that says so.
** Each seed also runs the rule of the widths of the numbers: tests/rules/
** scan_reads.c.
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

#include "cut_main.h"
#include "scan_reads.h"
#include "wasm_scan.h"

constexpr int RULE_TRIES = 64;
constexpr size_t RULE_GRANULE = 65536;

/* The pages of the copies: rw bytes, then 1 granule that no read may reach. */
static uint8_t *rule_pages;
static size_t rule_rw;
static volatile uint32_t rule_faults;

/* The seed and the input of the scan that runs, or no input. */
static uint64_t rule_seed_now;
static const char *volatile rule_what;

static bool rule_in_guard(uintptr_t at)
{
    return (at >= (uintptr_t)rule_pages + rule_rw
        && at < (uintptr_t)rule_pages + rule_rw + RULE_GRANULE);
}

/* Ends a scan that read past the module and then faulted outside the guard,
** with the line of its input. Without it, such a scan ends by a crash, which
** proves no claim. A fault with no read past the module before it, and each
** fault outside a scan, stays a crash. The fault comes from an access of the
** scan, so no call of the standard output is open here. */
static void rule_ran_on(void)
{
    if (!rule_faults || !rule_what)
        return;
    printf("seed %llu: %s: a read past the end of the module, and then a "
        "fault outside its guard\n", (unsigned long long)rule_seed_now,
        rule_what);
    fflush(stdout);
    _Exit(1);
}

#ifdef _WIN32

static void rule_guard(bool open)
{
    DWORD old;

    (void)VirtualProtect(rule_pages + rule_rw, RULE_GRANULE,
        open ? PAGE_READONLY : PAGE_NOACCESS, &old);
}

/* A read in the guard: count it, open the guard, and run the read again. A
** second fault in the open guard is a write, so it stays a crash. */
static LONG CALLBACK rule_caught(EXCEPTION_POINTERS *e)
{
    bool in;

    if (e->ExceptionRecord->ExceptionCode != EXCEPTION_ACCESS_VIOLATION)
        return (EXCEPTION_CONTINUE_SEARCH);
    in = rule_in_guard((uintptr_t)e->ExceptionRecord->ExceptionInformation[1]);
    if (!in)
        rule_ran_on();
    if (!in || rule_faults)
        return (EXCEPTION_CONTINUE_SEARCH);
    rule_faults++;
    rule_guard(true);
    return (EXCEPTION_CONTINUE_EXECUTION);
}

static bool rule_pages_make(void)
{
    rule_rw = RULE_GRANULE;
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

/* A read in the guard: count it, open the guard, and run the read again. A
** second fault in the open guard is a write, so it stays a crash. */
static void rule_caught(int sig, siginfo_t *info, void *context)
{
    bool in = rule_in_guard((uintptr_t)info->si_addr);

    (void)context;
    if (!in)
        rule_ran_on();
    if (!in || rule_faults) {
        signal(sig, SIG_DFL);
        return;
    }
    rule_faults++;
    rule_guard(true);
}

static bool rule_pages_make(void)
{
    struct sigaction act = { };

    rule_rw = RULE_GRANULE;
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
    uint32_t reads[SCAN_READS];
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
        uint32_t faults;

        memcpy(copy, in->base, in->len);
        cut = rule_cut(in, copy, &x, k);
        in->reach[k]++;
        at = rule_pages + rule_rw - cut;
        memcpy(at, copy, cut);
        rule_faults = 0;
        rule_seed_now = seed;
        rule_what = RULE_KIND_NAMES[k];
        refused = scan_refused(at, cut, why, &mutables);
        rule_what = nullptr;
        faults = rule_faults;
        rule_faults = 0;
        if (faults)
            rule_guard(false);
        if (!refused || faults) {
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

static int rule_reached(const rule_input_t *in)
{
    int missed;

    printf("reach:");
    for (int k = 0; k < RULE_KINDS; k++)
        printf(" %s %u", RULE_KIND_NAMES[k], in->reach[k]);
    missed = scan_reads_reached(in->reads);
    for (int k = 0; k < RULE_KINDS; k++) {
        if (!in->reach[k]) {
            printf("the seeds did not reach %s\n", RULE_KIND_NAMES[k]);
            missed = 1;
        }
    }
    return (missed);
}

static int rule_main(int argc, char **argv)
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
    if (in.len >= RULE_GRANULE) {
        printf("scan_closed: the valid module is not shorter than 64 KiB\n");
        return (f && fclose(f), 1);
    }
    if (!f || in.n < 2 || !in.number_count || !in.size_count || !rule_pages_make()
        || scan_refused(in.base, in.len, why, &mutables)) {
        printf("scan_closed: no seed file, or the valid module is refused\n");
        return (f && fclose(f), 1);
    }
    while (fscanf(f, "%llu", &seed) == 1) {
        fail += rule_seed(&in, seed);
        fail += scan_reads_seed(in.reads, seed);
        seeds++;
    }
    fclose(f);
    fail += rule_reached(&in);
    printf("scan_closed: %d seeds, %d fail\n", seeds, fail);
    return (fail ? 1 : 0);
}

int main(int argc, char **argv)
{
    return (cut_main(argc, argv, rule_main));
}

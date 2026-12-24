/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** Rule: an own memory starts only when its first size is at most the
** reservation, and grows only up to the reservation. A memory that starts
** reports its size and the reservation, and each committed byte takes a
** write. A refused start gives its exact text, and a refused growth gives its
** exact text and keeps the size.
** Usage: own-rules <seed file>
** Each seed makes 8 reservations, each with a guard of 1 to 4 pages. Each
** reservation tries 1 first size and 4 growths. The first 4 reservations
** force each kind of first size: at the reservation, 1 page past it, inside
** it, and far past it, and the fifth is a reservation of 0 with a first size
** of 0. So each edge is reached on each seed. Each size past
** the reservation stays inside the guard: a start or a growth with its check
** cut then gets room, and the rule fails by its claim, not by a crash.
** Each kind of start and growth must be reached across the seeds, else the
** rule fails.
*/
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "cut_main.h"
#include "wasm_inside.h"

constexpr size_t PAGE = 65536;
constexpr int TRIES = 8;
constexpr int GROWTHS = 4;

static const char START_TEXT[] = "no room for a module's own memory: it "
    "starts past the reservation, or the address space is full";
static const char GROW_TEXT[] = "out of address space for a module's own "
    "memory";

enum reach : uint8_t {
    REACH_START_INSIDE,
    REACH_START_EDGE,
    REACH_START_PAST,
    REACH_START_PAST_EDGE,
    REACH_GROW_INSIDE,
    REACH_GROW_EDGE,
    REACH_GROW_PAST,
    REACH_ZERO,
    REACH_COUNT
};

static const char *const REACH_NAMES[REACH_COUNT] = {
    "start-inside", "start-edge", "start-past", "start-past-edge",
    "grow-inside", "grow-edge", "grow-past", "zero-reservation"
};

static uint32_t reach[REACH_COUNT];

static uint64_t next(uint64_t *x)
{
    *x ^= *x << 13;
    *x ^= *x >> 7;
    *x ^= *x << 17;
    return (*x);
}

static size_t pick(uint64_t *x, size_t n)
{
    return ((size_t)(next(x) % n));
}

/* The pages at most the reservation, and the first page count past it. */
static size_t pages_in(size_t reserve)
{
    return (reserve / PAGE);
}

static size_t pages_past(size_t reserve)
{
    return (reserve / PAGE + 1);
}

/*
** A first size of the kind: 0 at the reservation, 1 one page past it, 2
** inside it, 3 past it inside the guard. The edge kinds need a reservation of
** whole pages, which the caller makes.
*/
static size_t first_size(uint64_t *x, int kind, size_t reserve, size_t guard)
{
    size_t past = pages_past(reserve);
    size_t last = (reserve + guard) / PAGE;

    if (kind == 0)
        return (pages_in(reserve) * PAGE);
    if (kind == 1)
        return (past * PAGE);
    if (kind == 2)
        return (pick(x, pages_in(reserve) + 1) * PAGE);
    return ((past + pick(x, last - past + 1)) * PAGE);
}

/* The size after a growth: at the reservation, inside it, or past it. */
static size_t grown_size(uint64_t *x, size_t size, size_t reserve,
    size_t guard)
{
    size_t from = size / PAGE;
    size_t in = pages_in(reserve);
    size_t last = (reserve + guard) / PAGE;
    size_t way = pick(x, 3);

    if (way == 0 && in >= from)
        return (in * PAGE);
    if (way == 1 && in >= from)
        return ((from + pick(x, in - from + 1)) * PAGE);
    if (last < from)
        return (size);
    return ((from + pick(x, last - from + 1)) * PAGE);
}

/* Writes the last byte of the size, and reads it back. */
static int touch(uint8_t *base, size_t size, uint8_t value)
{
    if (!size)
        return (0);
    base[size - 1] = value;
    return (base[size - 1] != value);
}

/* The program takes each error of a growth, as the library does: the count of
** the leaks reads it here, .toolchain/config/leaks.toml. */
static void take_growth([[maybe_unused]] const wasmtime_error_t *error)
{
}

static int has_text(wasmtime_error_t *error, const char *want)
{
    wasm_byte_vec_t text;
    int same;

    wasmtime_error_message(error, &text);
    same = text.size >= strlen(want) && !memcmp(text.data, want, strlen(want));
    wasm_byte_vec_delete(&text);
    wasmtime_error_delete(error);
    return (same);
}

static int check_size(uint64_t seed, wasmtime_linear_memory_t *mem,
    size_t want, size_t reserve, uint8_t **base)
{
    size_t size = 0;
    size_t capacity = 0;

    *base = mem->get_memory(mem->env, &size, &capacity);
    if (size != want || capacity != reserve || (want && !*base)) {
        printf("seed %" PRIu64 ": size %zu and capacity %zu, and they must be "
            "%zu and %zu\n", seed, size, capacity, want, reserve);
        return (1);
    }
    if (touch(*base, size, (uint8_t)(size >> 16))) {
        printf("seed %" PRIu64 ": the last byte of %zu took no write\n", seed,
            size);
        return (1);
    }
    return (0);
}

static void count_grow(size_t to, size_t reserve)
{
    if (to > reserve)
        reach[REACH_GROW_PAST]++;
    else if (to == reserve)
        reach[REACH_GROW_EDGE]++;
    else
        reach[REACH_GROW_INSIDE]++;
}

static int check_grow(uint64_t seed, uint64_t *x, wasmtime_linear_memory_t *mem,
    size_t reserve, size_t guard)
{
    size_t size = 0;
    size_t capacity = 0;
    size_t to;
    uint8_t *base;
    wasmtime_error_t *error;

    for (int g = 0; g < GROWTHS; g++) {
        (void)mem->get_memory(mem->env, &size, &capacity);
        to = grown_size(x, size, reserve, guard);
        count_grow(to, reserve);
        error = mem->grow_memory(mem->env, to);
        take_growth(error);
        if (to > reserve && !error) {
            printf("seed %" PRIu64 ": a growth to %zu past the reservation %zu "
                "was taken\n", seed, to, reserve);
            return (1);
        }
        if (to <= reserve && error) {
            printf("seed %" PRIu64 ": a growth to %zu inside the reservation "
                "%zu was refused\n", seed, to, reserve);
            return (wasmtime_error_delete(error), 1);
        }
        if (error && !has_text(error, GROW_TEXT)) {
            printf("seed %" PRIu64 ": a refused growth gave another text\n",
                seed);
            return (1);
        }
        if (check_size(seed, mem, to > reserve ? size : to, reserve, &base))
            return (1);
    }
    return (0);
}

static void count_start(size_t first, size_t reserve)
{
    reach[REACH_ZERO] += reserve == 0 && first == 0;
    if (first == reserve)
        reach[REACH_START_EDGE]++;
    else if (first < reserve)
        reach[REACH_START_INSIDE]++;
    else if (first == pages_past(reserve) * PAGE)
        reach[REACH_START_PAST_EDGE]++;
    else
        reach[REACH_START_PAST]++;
}

static int check_try(uint64_t seed, uint64_t *x, int t)
{
    backend_t b = {};
    wasmtime_linear_memory_t mem = {};
    size_t reserve = pick(x, 64) * PAGE;
    size_t guard = (1 + pick(x, 4)) * PAGE;
    size_t first;
    uint8_t *base;
    wasmtime_error_t *error;
    int bad;

    if (t == 4)
        reserve = 0;
    if (t > 4 && pick(x, 2))
        reserve += (1 + pick(x, 15)) * 4096;
    first = first_size(x, t < 4 ? t : (t == 4 ? 2 : (int)pick(x, 4)), reserve,
        guard);
    b.settings.reservation = reserve;
    b.settings.guard = guard;
    count_start(first, reserve);
    error = wasm_make_own(&b, first, &mem);
    if (first > reserve && !error) {
        printf("seed %" PRIu64 ": a memory of %zu that starts past the "
            "reservation %zu got room\n", seed, first, reserve);
        return (mem.finalizer(mem.env), 1);
    }
    if (first <= reserve && error) {
        printf("seed %" PRIu64 ": a memory of %zu inside the reservation %zu "
            "got no room\n", seed, first, reserve);
        return (wasmtime_error_delete(error), 1);
    }
    if (error) {
        if (has_text(error, START_TEXT))
            return (0);
        printf("seed %" PRIu64 ": a refused start gave another text\n", seed);
        return (1);
    }
    bad = check_size(seed, &mem, first, reserve, &base)
        || check_grow(seed, x, &mem, reserve, guard);
    mem.finalizer(mem.env);
    return (bad);
}

static int check_seed(uint64_t seed)
{
    uint64_t x = seed * 0x9e3779b97f4a7c15ull + 0x2545f4914f6cdd1dull;
    int bad = 0;

    if (!x)
        x = 1;
    for (int t = 0; t < TRIES && !bad; t++)
        bad = check_try(seed, &x, t);
    return (bad);
}

static int reached(void)
{
    int missed = 0;

    printf("reach:");
    for (int r = 0; r < REACH_COUNT; r++)
        printf(" %s %u", REACH_NAMES[r], reach[r]);
    printf("\n");
    for (int r = 0; r < REACH_COUNT; r++) {
        if (!reach[r]) {
            printf("the seeds did not reach %s\n", REACH_NAMES[r]);
            missed = 1;
        }
    }
    return (missed);
}

static int rule_main(int argc, char **argv)
{
    unsigned long long seed;
    FILE *file = argc == 2 ? fopen(argv[1], "r") : nullptr;
    int seeds = 0;
    int fails = 0;

    if (!file) {
        printf("usage: own-rules <seeds>\n");
        return (2);
    }
    while (fscanf(file, "%llu", &seed) == 1) {
        fails += check_seed(seed);
        seeds++;
    }
    fclose(file);
    fails += reached();
    printf("the own memories: %d seeds, %d fail\n", seeds, fails);
    return (fails != 0);
}

int main(int argc, char **argv)
{
    return (cut_main(argc, argv, rule_main));
}

/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef TEST_TWIN_GEN_H
    #define TEST_TWIN_GEN_H

    #include <stdint.h>

constexpr uint32_t TWIN_GEN_CALLS = 256;
constexpr uint32_t TWIN_GEN_ROWS = 8;
constexpr uint32_t TWIN_GEN_FAR = 0xFFFF'FFFFu;
/* The rows of the table that the module twin-rows splits into slices. */
constexpr uint32_t TWIN_BOUND_ROWS = 10;

typedef struct {
    uint32_t op;
    uint32_t slot;
    uint32_t table;
    uint32_t field;
    uint32_t first;
    uint32_t count;
} twin_call_t;

static const uint32_t TWIN_GEN_SIZE[4] = { 8, 4, 4, 8 };

static const uint32_t TWIN_GEN_OFFSET[3] = { 0, 4, 0 };

static inline uint32_t twin_gen_next(uint64_t *s)
{
    uint64_t z = (*s += 0x9E37'79B9'7F4A'7C15u);

    z = (z ^ (z >> 30)) * 0xBF58'476D'1CE4'E5B9u;
    z = (z ^ (z >> 27)) * 0x94D0'49BB'1331'11EBu;
    return ((uint32_t)((z ^ (z >> 31)) >> 32));
}

/*
** The value that frame writes to row k of the span: part 0 is x, 1 is y and 2
** is by. A float takes the value as a whole number, so it is exact.
*/
static inline uint32_t twin_gen_value(uint32_t frame, uint32_t k,
    uint32_t part)
{
    return (frame * 64u + k * 4u + part + 1u);
}

/* The value that init gives to row i of the span, for the part as above. */
static inline uint32_t twin_gen_start(uint64_t seed, uint32_t i, uint32_t part)
{
    return ((uint32_t)(seed % 1'000u) * 64u + i * 4u + part + 100'000u);
}

/*
** Mixes bytes into a sum of FNV-1a. A call that reads nothing keeps the
** basis.
*/
static inline uint32_t twin_gen_mix(uint32_t sum, const void *bytes,
    uint32_t len)
{
    const uint8_t *b = bytes;

    for (uint32_t k = 0; k < len; k++)
        sum = (sum ^ b[k]) * 16'777'619u;
    return (sum);
}

constexpr uint32_t TWIN_GEN_BASIS = 2'166'136'261u;

static inline uint32_t twin_gen_rows(uint32_t table)
{
    return (table == 0 ? TWIN_GEN_ROWS : 1u);
}

static inline uint32_t twin_gen_pick(uint32_t choice, uint32_t rows)
{
    const uint32_t values[6] = { 0, 1, rows - 1, rows, rows + 1,
        TWIN_GEN_FAR };

    return (values[choice % 6]);
}

/*
** Makes the call copy a span that has cells: a write names slot 0 and a read
** slot 0 or 1, in table 0, with a field that the slot holds, and 1 or more
** rows in the table. Half of the calls are made so.
*/
static inline twin_call_t twin_gen_span(twin_call_t c, uint64_t *s)
{
    c.table = 0;
    c.slot = c.op % 2 == 1 ? 0 : twin_gen_next(s) % 2;
    if (c.slot == 1 && (c.field == 1 || c.op >= 4))
        c.field = 2;
    c.first = twin_gen_next(s) % TWIN_GEN_ROWS;
    c.count = 1 + twin_gen_next(s) % (TWIN_GEN_ROWS - c.first);
    return (c);
}

static inline twin_call_t twin_gen_call(uint64_t seed, uint32_t i)
{
    uint64_t s = seed * 0x1'0000'0001u + i;
    twin_call_t c = { twin_gen_next(&s) % 6, twin_gen_next(&s) % 5,
        twin_gen_next(&s) % 3, twin_gen_next(&s) % 3, 0, 0 };
    uint32_t rows = twin_gen_rows(c.table);

    if (c.op < 2 && c.slot == 2)
        c.slot = 3;
    c.first = twin_gen_pick(twin_gen_next(&s), rows);
    c.count = twin_gen_pick(twin_gen_next(&s), rows);
    return (twin_gen_next(&s) % 2 ? twin_gen_span(c, &s) : c);
}

static inline uint32_t twin_gen_width(const twin_call_t *c)
{
    return (c->op >= 4 ? TWIN_GEN_SIZE[c->field == 2 ? 1 : 0] : 4u);
}

static inline bool twin_gen_reached(const twin_call_t *c)
{
    bool store = c->op % 2 == 1;
    uint32_t offset = c->op >= 4 ? 0 : TWIN_GEN_OFFSET[c->field];

    if (c->slot == 4 || (store && c->slot != 0) || c->slot == 3)
        return (false);
    return (offset + twin_gen_width(c) <= TWIN_GEN_SIZE[c->slot]
        && c->slot != 2 && c->table == 0);
}

/*
** The rule: a call passes only when each check of the API passes. Slot 4 is
** past the last type, slot 2 is a sparse set, slot 3 no term names, and only
** slot 0 is written. Table 1 holds slot 3 only, and table 2 is past the last.
*/
static inline bool twin_gen_passes(const twin_call_t *c)
{
    uint64_t end = c->op < 2 ? (uint64_t)c->first + 1u
        : (uint64_t)c->first + c->count;

    return (twin_gen_reached(c) && end <= twin_gen_rows(c->table));
}

#endif

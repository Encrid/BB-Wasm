/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The helpers of the rules of the backend: the generator, the settings, the
** blocks, and the writer of the wasm modules that the rules make.
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cut_backend.h"
#include "os.h"
#include "rule.h"

static const backend_setting_t RULE_SETTINGS[RULE_SETTING_COUNT] = {
    { .key = "reservation", .kind = BACKEND_INT,
        .v = { .i = RULE_RESERVATION } },
    { .key = "guard", .kind = BACKEND_INT, .v = { .i = RULE_GUARD } },
    { .key = "max_wasm_stack", .kind = BACKEND_INT,
        .v = { .i = RULE_WASM_STACK } },
    { .key = "stack_margin", .kind = BACKEND_INT, .v = { .i = RULE_MARGIN } },
    { .key = "watchdog_stack", .kind = BACKEND_INT, .v = { .i = 64 << 10 } },
    { .key = "opt_level", .kind = BACKEND_STRING, .v = { .s = "speed" } },
    { .key = "parallel_compilation", .kind = BACKEND_BOOL,
        .v = { .b = false } }
};

uint64_t rule_next(rule_t *r)
{
    r->x ^= r->x << 13;
    r->x ^= r->x >> 7;
    r->x ^= r->x << 17;
    return (r->x);
}

uint32_t rule_below(rule_t *r, uint32_t n)
{
    return ((uint32_t)(rule_next(r) % n));
}

/* The settings of a backend, and the setting of the cut of the row last. */
uint32_t rule_settings(const rule_t *r,
    backend_setting_t out[RULE_SETTING_COUNT + 1])
{
    return (cut_settings(RULE_SETTINGS, RULE_SETTING_COUNT, r->cut, out));
}

backend_t *rule_backend(rule_t *r, backend_err_t *err)
{
    backend_setting_t settings[RULE_SETTING_COUNT + 1];

    return (r->api.backend_create(settings, rule_settings(r, settings), err));
}

backend_module_t *rule_compile(rule_t *r, backend_t *be, const void *bytes,
    size_t len, backend_err_t *err)
{
    backend_source_t source = { .bytes = bytes, .len = len };

    return (r->api.module_compile(be, &source, err));
}

void *rule_read_file(const char *path, size_t *len)
{
    FILE *f = fopen(path, "rb");
    void *bytes = nullptr;

    *len = 0;
    if (f && !fseek(f, 0, SEEK_END)) {
        *len = (size_t)ftell(f);
        bytes = malloc(*len ? *len : 1);
        rewind(f);
    }
    if (bytes && fread(bytes, 1, *len, f) != *len) {
        free(bytes);
        bytes = nullptr;
    }
    if (f)
        fclose(f);
    return (bytes);
}

int rule_call(rule_t *r, backend_instance_t *i, const char *name,
    int32_t *status, backend_err_t *err)
{
    backend_func_t *f = r->api.instance_get_func(i, name, err);

    *status = -1;
    return (f ? r->api.call(f, status, err) : -1);
}

/* A block lies at the start of a reservation of the shape of the settings. */
void *rule_block_make(size_t len)
{
    return (os_reserve((size_t)(RULE_RESERVATION + RULE_GUARD), len));
}

void rule_block_free(void *block)
{
    if (block)
        os_release(block, (size_t)(RULE_RESERVATION + RULE_GUARD));
}

void rule_byte(rule_buf_t *o, uint8_t v)
{
    if (o->n >= RULE_ROOM) {
        o->full = true;
        return;
    }
    o->b[o->n++] = v;
}

void rule_u32(rule_buf_t *o, uint64_t v)
{
    while (v >= 0x80) {
        rule_byte(o, (uint8_t)((v & 0x7f) | 0x80));
        v >>= 7;
    }
    rule_byte(o, (uint8_t)v);
}

void rule_s64(rule_buf_t *o, int64_t v)
{
    bool more = true;
    uint8_t byte;

    while (more) {
        byte = (uint8_t)(v & 0x7f);
        v >>= 7;
        more = !((v == 0 && !(byte & 0x40)) || (v == -1 && (byte & 0x40)));
        rule_byte(o, more ? (uint8_t)(byte | 0x80) : byte);
    }
}

void rule_name(rule_buf_t *o, const char *text)
{
    size_t len = strlen(text);

    rule_u32(o, len);
    for (size_t k = 0; k < len; k++)
        rule_byte(o, (uint8_t)text[k]);
}

void rule_add(rule_buf_t *o, const rule_buf_t *part)
{
    o->full |= part->full;
    for (size_t k = 0; k < part->n; k++)
        rule_byte(o, part->b[k]);
}

void rule_section(rule_buf_t *o, uint8_t id, const rule_buf_t *body)
{
    rule_byte(o, id);
    rule_u32(o, body->n);
    rule_add(o, body);
}

void rule_head(rule_buf_t *o)
{
    static const uint8_t head[8] = { 0, 'a', 's', 'm', 1, 0, 0, 0 };

    for (size_t k = 0; k < sizeof(head); k++)
        rule_byte(o, head[k]);
}

/* Adds 1 entry to a code section: its size, its locals, its body and end. */
void rule_code(rule_buf_t *codes, const rule_buf_t *locals,
    const rule_buf_t *body)
{
    rule_u32(codes, locals->n + body->n + 1);
    rule_add(codes, locals);
    rule_add(codes, body);
    rule_byte(codes, 0x0B);
}

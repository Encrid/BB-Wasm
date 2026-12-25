/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The shared part of the rules of the backend: tests/backend_rule/main.c.
** Each rule drives the API of a backend that a row names, so the false of a
** row runs the same rule on a build with a check of the source cut out.
*/
#ifndef TESTS_BACKEND_RULE_RULE_H
    #define TESTS_BACKEND_RULE_RULE_H

    #include <stddef.h>
    #include <stdint.h>

    #include "bridge_backend.h"

constexpr uint32_t RULE_PAGE = 65'536;
constexpr int64_t RULE_RESERVATION = 1ll << 32;
constexpr int64_t RULE_GUARD = 64ll << 20;
constexpr int64_t RULE_WASM_STACK = 512 << 10;
constexpr int64_t RULE_MARGIN = 64 << 10;
constexpr uint32_t RULE_SETTING_COUNT = 7;
constexpr int RULE_REACH = 40;
constexpr size_t RULE_ROOM = 4'096;

typedef struct {
    uint8_t b[RULE_ROOM];
    size_t n;
    bool full;
} rule_buf_t;

typedef struct {
    backend_api_t api;
    void *lib;
    uint64_t x;
    unsigned long long seed;
    int position;
    uint32_t reach[RULE_REACH];
    void *data;
    const char *cut;
} rule_t;

typedef struct {
    const char *name;
    const char *title;
    const char *const *reach;
    int reach_count;
    int (*start)(rule_t *r);
    int (*seed)(rule_t *r);
    void (*stop)(rule_t *r);
} rule_kind_t;

extern const rule_kind_t RULE_REFUSE;
extern const rule_kind_t RULE_MEMORIES;
extern const rule_kind_t RULE_HOST;
extern const rule_kind_t RULE_STORES;
extern const rule_kind_t RULE_EFFECT;
extern const rule_kind_t RULE_COPY;

[[gnu::format(printf, 1, 2)]] void rule_say(const char *form, ...);

uint64_t rule_next(rule_t *r);
uint32_t rule_below(rule_t *r, uint32_t n);

uint32_t rule_settings(const rule_t *r,
    backend_setting_t out[RULE_SETTING_COUNT + 1]);
backend_t *rule_backend(rule_t *r, backend_err_t *err);
backend_module_t *rule_compile(rule_t *r, backend_t *be, const void *bytes,
    size_t len, backend_err_t *err);
void *rule_read_file(const char *path, size_t *len);
int rule_call(rule_t *r, backend_instance_t *i, const char *name,
    int32_t *status, backend_err_t *err);

void *rule_block_make(size_t len);
void rule_block_free(void *block);

void rule_byte(rule_buf_t *o, uint8_t v);
void rule_u32(rule_buf_t *o, uint64_t v);
void rule_s64(rule_buf_t *o, int64_t v);
void rule_name(rule_buf_t *o, const char *text);
void rule_add(rule_buf_t *o, const rule_buf_t *part);
void rule_section(rule_buf_t *o, uint8_t id, const rule_buf_t *body);
void rule_head(rule_buf_t *o);
void rule_code(rule_buf_t *codes, const rule_buf_t *locals,
    const rule_buf_t *body);

#endif

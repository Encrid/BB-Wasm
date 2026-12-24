/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
/*
** The cuts of a test build, chosen at run time: docs/intern/wasm_stack.c.md,
** *The cuts*. Each constant of a cut is a variable here, with its clean value.
** The cut build of the backend takes the setting cut, last of its settings,
** and a cut build of a rule program takes the cut as its first argument.
** Each choice sets 1 variable to its cut value, and each other one to its
** clean value. Each choice of a cut writes cut: <name>. The setting
** cut_unsaid chooses in silence: the rows of the twin suite are the same bytes
** in BB-Native, so they name no line of a cut.
*/
#ifndef TEST_BUILD
    #error "tests/cuts/wasm_cut.c is a source of a test build only"
#endif
#include <stdio.h>
#include <string.h>

#include "wasm_inside.h"
#include "wasm_scan.h"

#define WASM_CUT_FLAGS(X) \
    X(WASM_CUT_NO_RESTORE, WASM_NO_RESTORE) \
    X(WASM_CUT_NO_LOWER, WASM_NO_LOWER) \
    X(WASM_CUT_STACK_OLD, WASM_STACK_OLD) \
    X(WASM_CUT_SAVE_ONCE, WASM_SAVE_ONCE) \
    X(WASM_CUT_SETTING_KEY_TEXT, WASM_NO_KEY_TEXT) \
    X(WASM_CUT_SETTING_KIND, WASM_NO_KIND) \
    X(WASM_CUT_SETTING_RANGE, WASM_NO_RANGE) \
    X(WASM_CUT_SETTING_STACK_LEAST, WASM_NO_STACK_LEAST) \
    X(WASM_CUT_SETTING_EDGE, WASM_NO_EDGE) \
    X(WASM_CUT_SETTING_LEVEL, WASM_NO_LEVEL) \
    X(WASM_CUT_SETTING_UNSET_TEXT, WASM_NO_UNSET_TEXT) \
    X(WASM_CUT_SETTING_FLAG_FIELD, WASM_NO_FLAG_FIELD) \
    X(WASM_CUT_METER, WASM_NO_METER) \
    X(WASM_CUT_REFILL, WASM_NO_REFILL) \
    X(WASM_CUT_TIMEOUT, WASM_NO_TIMEOUT) \
    X(WASM_CUT_WATCH, WASM_NO_WATCH) \
    X(WASM_CUT_GIVEN_LEN, WASM_NO_GIVEN_LEN) \
    X(WASM_CUT_EXPORT_FIND, WASM_NO_EXPORT_FIND) \
    X(WASM_CUT_SETTING_LEVEL_NONE, WASM_NO_LEVEL_NONE) \
    X(WASM_CUT_SETTING_LEVEL_SIZE, WASM_NO_LEVEL_SIZE) \
    X(WASM_CUT_OWN_START, WASM_NO_OWN_START) \
    X(WASM_CUT_OWN_START_EDGE, WASM_OWN_START_EDGE) \
    X(WASM_CUT_OWN_GROW, WASM_NO_OWN_GROW) \
    X(WASM_CUT_OWN_GROW_EDGE, WASM_OWN_GROW_EDGE) \
    X(WASM_CUT_STACK_FIXED, WASM_STACK_FIXED) \
    X(WASM_CUT_IMPORT_MEMORY, WASM_IMPORT_NO_MEMORY) \
    X(WASM_CUT_IMPORT_FUNC, WASM_IMPORT_FUNC_MEMORY) \
    X(WASM_CUT_IMPORT_FIELD, WASM_IMPORT_FIELD_NS) \
    X(WASM_CUT_IMPORT_LIST, WASM_IMPORT_NO_LIST) \
    X(WASM_CUT_IMPORT_MAX, WASM_IMPORT_NO_MAX) \
    X(WASM_CUT_IMPORT_COUNT, WASM_IMPORT_COUNT_LISTED) \
    X(WASM_CUT_SHAPE_PARAMS, WASM_ANY_PARAMS) \
    X(WASM_CUT_SHAPE_RESULT, WASM_ANY_RESULT) \
    X(WASM_CUT_NO_EXPORT_TEXT, WASM_NO_EXPORT_TEXT) \
    X(WASM_CUT_MEMORY_LIMIT, WASM_NO_MEMORY_LIMIT) \
    X(WASM_CUT_OWN_MEMORIES, WASM_NO_MEMORY_COUNT) \
    X(WASM_CUT_OWN_TABLES, WASM_NO_TABLE_COUNT) \
    X(WASM_CUT_TRAP, WASM_NO_TRAP) \
    X(WASM_CUT_IMPORT_OTHER, WASM_OTHER_AS_FUNC) \
    X(WASM_CUT_ANSWER_UNKNOWN, WASM_ANSWER_UNKNOWN) \
    X(WASM_CUT_SAY_CREATE, WASM_SILENT_CREATE) \
    X(WASM_CUT_SAY_EVENT, WASM_SILENT_EVENT) \
    X(WASM_CUT_SAY_MUTEX, WASM_SILENT_MUTEX) \
    X(WASM_CUT_SAY_THREAD, WASM_SILENT_THREAD) \
    X(WASM_CUT_SAY_ADOPT, WASM_SILENT_ADOPT) \
    X(WASM_CUT_SAY_MODULE, WASM_SILENT_MODULE) \
    X(WASM_CUT_SAY_INSTANCE, WASM_SILENT_INSTANCE) \
    X(WASM_CUT_SAY_DEFINE, WASM_SILENT_DEFINE) \
    X(WASM_CUT_SAY_OWN, WASM_SILENT_OWN) \
    X(WASM_CUT_SAY_RESERVE, WASM_SILENT_RESERVE) \
    X(WASM_CUT_COMMIT, WASM_NO_COMMIT_CHECK) \
    X(WASM_CUT_STACK_LEFT, WASM_NO_STACK_LEFT) \
    X(WASM_CUT_MARGIN_EDGE, WASM_MARGIN_EDGE) \
    X(WASM_CUT_HEADER_ANY, WASM_HEADER_ANY) \
    X(WASM_CUT_HEADER_148, WASM_NO_HEADER_148) \
    X(WASM_CUT_HEADER_152, WASM_NO_HEADER_152) \
    X(WASM_CUT_HEADER_LATE, WASM_HEADER_LATE) \
    X(WASM_CUT_BARE, WASM_NO_BARE) \
    X(WASM_CUT_FIND_PRIVATE, WASM_NO_FIND_PRIVATE) \
    X(WASM_CUT_IMPORTS_PRIVATE, WASM_ALL_PRIVATE) \
    X(WASM_CUT_NULL_TEXT, WASM_NO_NULL_TEXT) \
    X(WASM_CUT_NULL_PRIVATE, WASM_NO_NULL_PRIVATE) \
    X(WASM_CUT_NAMESPACE, WASM_NO_NAMESPACE) \
    X(WASM_CUT_TWICE, WASM_NO_TWICE) \
    X(WASM_CUT_TYPE_I32, WASM_TYPE_NO_I32) \
    X(WASM_CUT_TYPE_I64, WASM_TYPE_NO_I64) \
    X(WASM_CUT_SIG_PARAMS, WASM_NO_SIG_PARAMS) \
    X(WASM_CUT_FIELD, WASM_NO_FIELD) \
    X(WASM_CUT_NS, WASM_NO_NS) \
    X(WASM_CUT_DEFINE_SKIP, WASM_DEFINE_SKIP) \
    X(WASM_CUT_OWN_BLOCK, WASM_OWN_BLOCK) \
    X(WASM_CUT_GIVE, WASM_NO_GIVE) \
    X(WASM_CUT_TRAP_REASON, WASM_NO_REASON) \
    X(WASM_CUT_SHAPE_GUARD, WASM_NO_SHAPE_GUARD) \
    X(WASM_CUT_COPY_GROW, WASM_NO_COPY_GROW) \
    X(WASM_CUT_COPY_START, WASM_NO_COPY_START) \
    X(WASM_CUT_COPY_GLOBAL, WASM_NO_COPY_GLOBAL) \
    X(WASM_CUT_LOWER_ALL, WASM_LOWER_ALL) \
    X(WASM_CUT_NO_TIME_BACK, WASM_NO_TIME_BACK) \
    X(WASM_CUT_NO_WATCH_BACK, WASM_NO_WATCH_BACK) \
    X(WASM_CUT_NO_TIME_MIN, WASM_NO_TIME_MIN) \
    X(WASM_CUT_NO_FUEL_BACK, WASM_NO_FUEL_BACK) \
    X(WASM_CUT_NO_FUEL_MIN, WASM_NO_FUEL_MIN) \
    X(WASM_CUT_NO_CHARGE, WASM_NO_CHARGE) \
    X(WASM_CUT_WORK_NOW, WASM_WORK_NOW) \
    X(WASM_CUT_NO_PAYER, WASM_NO_PAYER) \
    X(WASM_CUT_ANY_EPOCH, WASM_ANY_EPOCH) \
    X(WASM_CUT_OLD_END, WASM_OLD_END) \
    X(WASM_CUT_OWN_THREAD, WASM_OWN_THREAD) \
    X(WASM_CUT_FIRST_OFF, WASM_FIRST_OFF) \
    X(WASM_CUT_END_WRAP, WASM_END_WRAP) \
    X(WASM_CUT_NO_RETICK, WASM_NO_RETICK) \
    X(WASM_CUT_TICK_ALL, WASM_TICK_ALL) \
    X(WASM_CUT_PRIVATE_SPACE, WASM_ANY_PRIVATE_SPACE) \
    X(WASM_CUT_PRIVATE_KIND, WASM_ANY_PRIVATE_KIND) \
    X(WASM_CUT_ANY_BACKEND, WASM_ANY_BACKEND) \
    X(WASM_CUT_LOCK_ALL, WASM_LOCK_ALL) \
    X(WASM_CUT_NO_REASON, WASM_NO_CHECK_TEXT) \
    X(WASM_CUT_CHECK_ZERO, WASM_CHECK_ZERO) \
    X(WASM_CUT_CHECK_PAST, WASM_CHECK_PAST) \
    X(WASM_CUT_CHECK_START, WASM_CHECK_START) \
    X(SCAN_CUT_U32_LONG, SCAN_NO_U32_LONG) \
    X(SCAN_CUT_U64_WIDE, SCAN_NO_U64_WIDE) \
    X(SCAN_CUT_S64_WIDE, SCAN_NO_S64_WIDE) \
    X(SCAN_CUT_S32_WIDE, SCAN_NO_S32_WIDE) \
    X(SCAN_CUT_S33_WIDE, SCAN_NO_S33_WIDE) \
    X(SCAN_CUT_MEM32_WIDE, SCAN_NO_MEM32_WIDE) \
    X(SCAN_CUT_MEMARG32_WIDE, SCAN_NO_MEMARG32_WIDE) \
    X(SCAN_CUT_BLOCK_NEG, SCAN_NO_BLOCK_NEG) \
    X(SCAN_CUT_LIMIT_FLAGS, SCAN_NO_LIMIT_FLAGS) \
    X(SCAN_CUT_SHORT, SCAN_NO_SHORT) \
    X(SCAN_CUT_SKIP, SCAN_NO_SKIP_END) \
    X(SCAN_CUT_NUMBER, SCAN_NO_NUMBER_END) \
    X(SCAN_CUT_BYTE, SCAN_NO_BYTE_END) \
    X(SCAN_CUT_ELEVEN, SCAN_NO_SHIFT_MOST) \
    X(SCAN_CUT_U32, SCAN_NO_U32_MOST) \
    X(SCAN_CUT_FUNCTIONS, SCAN_NO_FUNCTIONS_MOST) \
    X(SCAN_CUT_SECOND, SCAN_NO_SECOND) \
    X(SCAN_CUT_COUNT, SCAN_NO_CODE_COUNT) \
    X(SCAN_CUT_MODE, SCAN_NO_MODE_MOST) \
    X(SCAN_CUT_GLOBAL, SCAN_NO_GLOBAL_OFFSET) \
    X(SCAN_CUT_I64, SCAN_NO_I64_OFFSET) \
    X(SCAN_CUT_OFFSET, SCAN_NO_OFFSET_OP) \
    X(SCAN_CUT_OFFSET_END, SCAN_NO_OFFSET_END) \
    X(SCAN_CUT_IMPORT, SCAN_NO_IMPORT_KIND) \
    X(SCAN_CUT_FC, SCAN_NO_FC_MOST) \
    X(SCAN_CUT_FD, SCAN_NO_FD_MOST) \
    X(SCAN_CUT_ROLE, SCAN_NO_ROLE_BOUND) \
    X(SCAN_CUT_UNKNOWN, SCAN_NO_UNKNOWN) \
    X(SCAN_CUT_TAIL, SCAN_NO_TAIL) \
    X(SCAN_CUT_MERGE, SCAN_NO_MERGE) \
    X(SCAN_CUT_NAME, SCAN_NO_NAME_END) \
    X(SCAN_CUT_EXPORT, SCAN_NO_EXPORT_CHECK) \
    X(SCAN_CUT_EXPORT_ANY, SCAN_EXPORT_ANY) \
    X(SCAN_CUT_DATA, SCAN_NO_DATA_CHECK) \
    X(SCAN_CUT_DATA_ANY, SCAN_DATA_ANY) \
    X(SCAN_CUT_REACH, SCAN_NO_REACH) \
    X(SCAN_CUT_TOUCH_OWN, SCAN_TOUCH_OWN) \
    X(SCAN_CUT_NO_MATCH, SCAN_NO_MATCH) \
    X(SCAN_CUT_MATCH_LEN, SCAN_MATCH_LEN) \
    X(SCAN_CUT_FILL, SCAN_NO_FILL) \
    X(SCAN_CUT_LAST_REASON, SCAN_LAST_REASON) \
    X(SCAN_CUT_MEMORIES, SCAN_NO_MEMORY_LIMIT) \
    X(SCAN_CUT_LANE, SCAN_NO_LANE) \
    X(SCAN_CUT_GLOBAL_OP, SCAN_NO_GLOBAL_OP) \
    X(SCAN_CUT_INIT_SUB, SCAN_NO_SUB_KEEP) \
    X(SCAN_CUT_SAY_BODIES, SCAN_SILENT_BODIES) \
    X(SCAN_CUT_SAY_CANONS, SCAN_SILENT_CANONS) \
    X(SCAN_CUT_SAY_MATCH, SCAN_SILENT_MATCH) \
    X(SCAN_CUT_SAY_TOUCHED, SCAN_SILENT_TOUCHED) \
    X(SCAN_CUT_SAY_FRAMES, SCAN_SILENT_FRAMES) \
    X(SCAN_CUT_SAY_PUT, SCAN_SILENT_PUT)

#define WASM_CUT_DEFINE(cut, name) bool name;
WASM_CUT_FLAGS(WASM_CUT_DEFINE)
size_t SCAN_HEADER_CHECKED = 8;
uint32_t SCAN_SHIFT_MOST = 63;

typedef struct {
    const char *name;
    void *at;
    size_t width;
    uint64_t cut;
    uint64_t clean;
} wasm_cut_t;

#define WASM_CUT_ROW(cut, name) { #cut, &name, sizeof(bool), 1, 0 },
static const wasm_cut_t WASM_CUTS[] = {
    WASM_CUT_FLAGS(WASM_CUT_ROW)
    { "SCAN_CUT_VERSION", &SCAN_HEADER_CHECKED, sizeof(size_t), 4, 8 },
    { "SCAN_CUT_TENTH", &SCAN_SHIFT_MOST, sizeof(uint32_t), 56, 63 },
};

constexpr size_t WASM_CUT_COUNT = sizeof(WASM_CUTS) / sizeof(*WASM_CUTS);


static void wasm_cut_put(const wasm_cut_t *c, bool on)
{
    uint64_t v = on ? c->cut : c->clean;

    if (c->width == sizeof(bool))
        *(bool *)c->at = v != 0;
    else if (c->width == sizeof(uint32_t))
        *(uint32_t *)c->at = (uint32_t)v;
    else
        *(size_t *)c->at = (size_t)v;
}

/* Chooses the cut of the name in silence, or no cut with no name. It gives 1 and a text
** for a name that is no cut. */
static int choose(const char *name, char *text, size_t room)
{
    size_t k = 0;

    while (name && k < WASM_CUT_COUNT && strcmp(WASM_CUTS[k].name, name))
        k++;
    if (name && k == WASM_CUT_COUNT) {
        snprintf(text, room, "it knows no cut '%.100s'", name);
        return (1);
    }
    k = name ? k : WASM_CUT_COUNT;
    for (size_t n = 0; n < WASM_CUT_COUNT; n++)
        wasm_cut_put(&WASM_CUTS[n], n == k);
    return (0);
}

/* Chooses the cut of the name as choose does, and says its line. */
int wasm_cut_pick(const char *name, char *text, size_t room)
{
    if (choose(name, text, room))
        return (1);
    if (name) {
        printf("cut: %s\n", name);
        fflush(stdout);
    }
    return (0);
}

/* Takes the setting cut, when it is the last one, out of the count of the
** settings, and chooses its cut. A create with no setting cut runs clean. */
int wasm_cut_take(const backend_setting_t *settings, uint32_t *count,
    backend_err_t *err)
{
    const backend_setting_t *last = *count ? &settings[*count - 1] : nullptr;

    bool unsaid = last && last->key && !strcmp(last->key, "cut_unsaid");

    if (!last || !last->key || (strcmp(last->key, "cut") && !unsaid))
        return (choose(nullptr, err->text, sizeof(err->text)));
    (*count)--;
    if (last->kind != BACKEND_STRING || !last->v.s) {
        snprintf(err->text, sizeof(err->text), "cut must be a text");
        return (1);
    }
    if (unsaid)
        return (choose(last->v.s, err->text, sizeof(err->text)));
    return (wasm_cut_pick(last->v.s, err->text, sizeof(err->text)));
}

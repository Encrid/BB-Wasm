/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_BACKENDS_WASM_SCAN_H
    #define BRIDGE_BACKENDS_WASM_SCAN_H

    #if defined(SCAN_CUT_VERSION) && !defined(TEST_BUILD)
        #error "SCAN_CUT_VERSION is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_SHORT) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SHORT is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_SKIP) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SKIP is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_NUMBER) && !defined(TEST_BUILD)
        #error "SCAN_CUT_NUMBER is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_U32_LONG) && !defined(TEST_BUILD)
        #error "SCAN_CUT_U32_LONG is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_U64_WIDE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_U64_WIDE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_S64_WIDE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_S64_WIDE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_S32_WIDE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_S32_WIDE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_S33_WIDE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_S33_WIDE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_MEM32_WIDE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_MEM32_WIDE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_MEMARG32_WIDE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_MEMARG32_WIDE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_BLOCK_NEG) && !defined(TEST_BUILD)
        #error "SCAN_CUT_BLOCK_NEG is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_LIMIT_FLAGS) && !defined(TEST_BUILD)
        #error "SCAN_CUT_LIMIT_FLAGS is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_EXPORT) && !defined(TEST_BUILD)
        #error "SCAN_CUT_EXPORT is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_EXPORT_ANY) && !defined(TEST_BUILD)
        #error "SCAN_CUT_EXPORT_ANY is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_DATA) && !defined(TEST_BUILD)
        #error "SCAN_CUT_DATA is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_DATA_ANY) && !defined(TEST_BUILD)
        #error "SCAN_CUT_DATA_ANY is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_REACH) && !defined(TEST_BUILD)
        #error "SCAN_CUT_REACH is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_TOUCH_OWN) && !defined(TEST_BUILD)
        #error "SCAN_CUT_TOUCH_OWN is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_NO_MATCH) && !defined(TEST_BUILD)
        #error "SCAN_CUT_NO_MATCH is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_MATCH_LEN) && !defined(TEST_BUILD)
        #error "SCAN_CUT_MATCH_LEN is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_FILL) && !defined(TEST_BUILD)
        #error "SCAN_CUT_FILL is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_LAST_REASON) && !defined(TEST_BUILD)
        #error "SCAN_CUT_LAST_REASON is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_MEMORIES) && !defined(TEST_BUILD)
        #error "SCAN_CUT_MEMORIES is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_LANE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_LANE is a cut of a test build only"
    #endif

    #if defined(SCAN_CUT_BYTE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_BYTE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_ELEVEN) && !defined(TEST_BUILD)
        #error "SCAN_CUT_ELEVEN is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_TENTH) && !defined(TEST_BUILD)
        #error "SCAN_CUT_TENTH is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_U32) && !defined(TEST_BUILD)
        #error "SCAN_CUT_U32 is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_FUNCTIONS) && !defined(TEST_BUILD)
        #error "SCAN_CUT_FUNCTIONS is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_SECOND) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SECOND is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_COUNT) && !defined(TEST_BUILD)
        #error "SCAN_CUT_COUNT is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_MODE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_MODE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_GLOBAL) && !defined(TEST_BUILD)
        #error "SCAN_CUT_GLOBAL is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_I64) && !defined(TEST_BUILD)
        #error "SCAN_CUT_I64 is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_OFFSET) && !defined(TEST_BUILD)
        #error "SCAN_CUT_OFFSET is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_OFFSET_END) && !defined(TEST_BUILD)
        #error "SCAN_CUT_OFFSET_END is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_IMPORT) && !defined(TEST_BUILD)
        #error "SCAN_CUT_IMPORT is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_FC) && !defined(TEST_BUILD)
        #error "SCAN_CUT_FC is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_FD) && !defined(TEST_BUILD)
        #error "SCAN_CUT_FD is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_ROLE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_ROLE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_UNKNOWN) && !defined(TEST_BUILD)
        #error "SCAN_CUT_UNKNOWN is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_TAIL) && !defined(TEST_BUILD)
        #error "SCAN_CUT_TAIL is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_MERGE) && !defined(TEST_BUILD)
        #error "SCAN_CUT_MERGE is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_NAME) && !defined(TEST_BUILD)
        #error "SCAN_CUT_NAME is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_GLOBAL_OP) && !defined(TEST_BUILD)
        #error "SCAN_CUT_GLOBAL_OP is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_INIT_SUB) && !defined(TEST_BUILD)
        #error "SCAN_CUT_INIT_SUB is a cut of a test build only"
    #endif

    #include <stddef.h>
    #include <stdint.h>

    #ifdef SCAN_CUT_VERSION
constexpr size_t SCAN_HEADER_CHECKED = 4;
    #elif defined(TEST_BUILD)
extern size_t SCAN_HEADER_CHECKED;
    #else
constexpr size_t SCAN_HEADER_CHECKED = 8;
    #endif
    #ifdef SCAN_CUT_SHORT
constexpr bool SCAN_NO_SHORT = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_SHORT;
    #else
constexpr bool SCAN_NO_SHORT = false;
    #endif
    #ifdef SCAN_CUT_SKIP
constexpr bool SCAN_NO_SKIP_END = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_SKIP_END;
    #else
constexpr bool SCAN_NO_SKIP_END = false;
    #endif
    #ifdef SCAN_CUT_NUMBER
constexpr bool SCAN_NO_NUMBER_END = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_NUMBER_END;
    #else
constexpr bool SCAN_NO_NUMBER_END = false;
    #endif
    #ifdef SCAN_CUT_U32_LONG
constexpr bool SCAN_NO_U32_LONG = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_U32_LONG;
    #else
constexpr bool SCAN_NO_U32_LONG = false;
    #endif
    #ifdef SCAN_CUT_U64_WIDE
constexpr bool SCAN_NO_U64_WIDE = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_U64_WIDE;
    #else
constexpr bool SCAN_NO_U64_WIDE = false;
    #endif
    #ifdef SCAN_CUT_S64_WIDE
constexpr bool SCAN_NO_S64_WIDE = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_S64_WIDE;
    #else
constexpr bool SCAN_NO_S64_WIDE = false;
    #endif
    #ifdef SCAN_CUT_S32_WIDE
constexpr bool SCAN_NO_S32_WIDE = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_S32_WIDE;
    #else
constexpr bool SCAN_NO_S32_WIDE = false;
    #endif
    #ifdef SCAN_CUT_S33_WIDE
constexpr bool SCAN_NO_S33_WIDE = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_S33_WIDE;
    #else
constexpr bool SCAN_NO_S33_WIDE = false;
    #endif
    #ifdef SCAN_CUT_MEM32_WIDE
constexpr bool SCAN_NO_MEM32_WIDE = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_MEM32_WIDE;
    #else
constexpr bool SCAN_NO_MEM32_WIDE = false;
    #endif
    #ifdef SCAN_CUT_MEMARG32_WIDE
constexpr bool SCAN_NO_MEMARG32_WIDE = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_MEMARG32_WIDE;
    #else
constexpr bool SCAN_NO_MEMARG32_WIDE = false;
    #endif
    #ifdef SCAN_CUT_BLOCK_NEG
constexpr bool SCAN_NO_BLOCK_NEG = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_BLOCK_NEG;
    #else
constexpr bool SCAN_NO_BLOCK_NEG = false;
    #endif
    #ifdef SCAN_CUT_LIMIT_FLAGS
constexpr bool SCAN_NO_LIMIT_FLAGS = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_LIMIT_FLAGS;
    #else
constexpr bool SCAN_NO_LIMIT_FLAGS = false;
    #endif
    #ifdef SCAN_CUT_BYTE
constexpr bool SCAN_NO_BYTE_END = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_BYTE_END;
    #else
constexpr bool SCAN_NO_BYTE_END = false;
    #endif
    #ifdef SCAN_CUT_ELEVEN
constexpr bool SCAN_NO_SHIFT_MOST = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_SHIFT_MOST;
    #else
constexpr bool SCAN_NO_SHIFT_MOST = false;
    #endif
    #ifdef SCAN_CUT_TENTH
constexpr uint32_t SCAN_SHIFT_MOST = 56;
    #elif defined(TEST_BUILD)
extern uint32_t SCAN_SHIFT_MOST;
    #else
constexpr uint32_t SCAN_SHIFT_MOST = 63;
    #endif
    #ifdef SCAN_CUT_U32
constexpr bool SCAN_NO_U32_MOST = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_U32_MOST;
    #else
constexpr bool SCAN_NO_U32_MOST = false;
    #endif
    #ifdef SCAN_CUT_FUNCTIONS
constexpr bool SCAN_NO_FUNCTIONS_MOST = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_FUNCTIONS_MOST;
    #else
constexpr bool SCAN_NO_FUNCTIONS_MOST = false;
    #endif
    #ifdef SCAN_CUT_SECOND
constexpr bool SCAN_NO_SECOND = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_SECOND;
    #else
constexpr bool SCAN_NO_SECOND = false;
    #endif
    #ifdef SCAN_CUT_COUNT
constexpr bool SCAN_NO_CODE_COUNT = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_CODE_COUNT;
    #else
constexpr bool SCAN_NO_CODE_COUNT = false;
    #endif
    #ifdef SCAN_CUT_MODE
constexpr bool SCAN_NO_MODE_MOST = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_MODE_MOST;
    #else
constexpr bool SCAN_NO_MODE_MOST = false;
    #endif
    #ifdef SCAN_CUT_GLOBAL
constexpr bool SCAN_NO_GLOBAL_OFFSET = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_GLOBAL_OFFSET;
    #else
constexpr bool SCAN_NO_GLOBAL_OFFSET = false;
    #endif
    #ifdef SCAN_CUT_I64
constexpr bool SCAN_NO_I64_OFFSET = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_I64_OFFSET;
    #else
constexpr bool SCAN_NO_I64_OFFSET = false;
    #endif
    #ifdef SCAN_CUT_OFFSET
constexpr bool SCAN_NO_OFFSET_OP = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_OFFSET_OP;
    #else
constexpr bool SCAN_NO_OFFSET_OP = false;
    #endif
    #ifdef SCAN_CUT_OFFSET_END
constexpr bool SCAN_NO_OFFSET_END = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_OFFSET_END;
    #else
constexpr bool SCAN_NO_OFFSET_END = false;
    #endif
    #ifdef SCAN_CUT_IMPORT
constexpr bool SCAN_NO_IMPORT_KIND = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_IMPORT_KIND;
    #else
constexpr bool SCAN_NO_IMPORT_KIND = false;
    #endif
    #ifdef SCAN_CUT_FC
constexpr bool SCAN_NO_FC_MOST = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_FC_MOST;
    #else
constexpr bool SCAN_NO_FC_MOST = false;
    #endif
    #ifdef SCAN_CUT_FD
constexpr bool SCAN_NO_FD_MOST = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_FD_MOST;
    #else
constexpr bool SCAN_NO_FD_MOST = false;
    #endif
    #ifdef SCAN_CUT_ROLE
constexpr bool SCAN_NO_ROLE_BOUND = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_ROLE_BOUND;
    #else
constexpr bool SCAN_NO_ROLE_BOUND = false;
    #endif
    #ifdef SCAN_CUT_UNKNOWN
constexpr bool SCAN_NO_UNKNOWN = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_UNKNOWN;
    #else
constexpr bool SCAN_NO_UNKNOWN = false;
    #endif
    #ifdef SCAN_CUT_TAIL
constexpr bool SCAN_NO_TAIL = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_TAIL;
    #else
constexpr bool SCAN_NO_TAIL = false;
    #endif
    #ifdef SCAN_CUT_MERGE
constexpr bool SCAN_NO_MERGE = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_MERGE;
    #else
constexpr bool SCAN_NO_MERGE = false;
    #endif
    #ifdef SCAN_CUT_NAME
constexpr bool SCAN_NO_NAME_END = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_NAME_END;
    #else
constexpr bool SCAN_NO_NAME_END = false;
    #endif
    #ifdef SCAN_CUT_EXPORT
constexpr bool SCAN_NO_EXPORT_CHECK = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_EXPORT_CHECK;
    #else
constexpr bool SCAN_NO_EXPORT_CHECK = false;
    #endif
    #ifdef SCAN_CUT_EXPORT_ANY
constexpr bool SCAN_EXPORT_ANY = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_EXPORT_ANY;
    #else
constexpr bool SCAN_EXPORT_ANY = false;
    #endif
    #ifdef SCAN_CUT_DATA
constexpr bool SCAN_NO_DATA_CHECK = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_DATA_CHECK;
    #else
constexpr bool SCAN_NO_DATA_CHECK = false;
    #endif
    #ifdef SCAN_CUT_DATA_ANY
constexpr bool SCAN_DATA_ANY = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_DATA_ANY;
    #else
constexpr bool SCAN_DATA_ANY = false;
    #endif
    #ifdef SCAN_CUT_REACH
constexpr bool SCAN_NO_REACH = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_REACH;
    #else
constexpr bool SCAN_NO_REACH = false;
    #endif
    #ifdef SCAN_CUT_TOUCH_OWN
constexpr bool SCAN_TOUCH_OWN = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_TOUCH_OWN;
    #else
constexpr bool SCAN_TOUCH_OWN = false;
    #endif
    #ifdef SCAN_CUT_NO_MATCH
constexpr bool SCAN_NO_MATCH = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_MATCH;
    #else
constexpr bool SCAN_NO_MATCH = false;
    #endif
    #ifdef SCAN_CUT_MATCH_LEN
constexpr bool SCAN_MATCH_LEN = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_MATCH_LEN;
    #else
constexpr bool SCAN_MATCH_LEN = false;
    #endif
    #ifdef SCAN_CUT_FILL
constexpr bool SCAN_NO_FILL = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_FILL;
    #else
constexpr bool SCAN_NO_FILL = false;
    #endif
    #ifdef SCAN_CUT_LAST_REASON
constexpr bool SCAN_LAST_REASON = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_LAST_REASON;
    #else
constexpr bool SCAN_LAST_REASON = false;
    #endif
    #ifdef SCAN_CUT_MEMORIES
constexpr bool SCAN_NO_MEMORY_LIMIT = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_MEMORY_LIMIT;
    #else
constexpr bool SCAN_NO_MEMORY_LIMIT = false;
    #endif
    #ifdef SCAN_CUT_LANE
constexpr bool SCAN_NO_LANE = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_LANE;
    #else
constexpr bool SCAN_NO_LANE = false;
    #endif
    #ifdef SCAN_CUT_GLOBAL_OP
constexpr bool SCAN_NO_GLOBAL_OP = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_GLOBAL_OP;
    #else
constexpr bool SCAN_NO_GLOBAL_OP = false;
    #endif
    #ifdef SCAN_CUT_INIT_SUB
constexpr bool SCAN_NO_SUB_KEEP = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_NO_SUB_KEEP;
    #else
constexpr bool SCAN_NO_SUB_KEEP = false;
    #endif

constexpr uint32_t SCAN_MEMORIES = 16;
constexpr uint8_t SCAN_LIMITS_WIDE = 0x04;
constexpr uint8_t SCAN_LIMITS_KNOWN = 0x07;
constexpr uint32_t SCAN_SHIFT_U32 = 35;
constexpr uint32_t SCAN_SHIFT_TEN = 70;
constexpr uint32_t SCAN_FUNCTIONS = 65'536;
constexpr uint32_t SCAN_WHY = 200;
constexpr size_t SCAN_REFUSED_WHY = SCAN_WHY + 32;
constexpr int32_t SCAN_UNKNOWN = -2;
constexpr int32_t SCAN_BUSY = -3;
constexpr uint32_t SCAN_NO_WAIT = UINT32_MAX;
constexpr uint32_t SCAN_NO_FAIL = UINT32_MAX;

enum scan_role : uint8_t {
    SCAN_OTHER = 0,
    SCAN_SHARED = 1,
    SCAN_PRIVATE = 2,
    SCAN_OWN = 3,
    SCAN_FAIL = 4
};

enum scan_kind : uint8_t {
    SCAN_BAD = 0,
    SCAN_NONE,
    SCAN_BLOCK,
    SCAN_LABEL,
    SCAN_LABELS,
    SCAN_CALL,
    SCAN_CALL_INDIRECT,
    SCAN_INDEX,
    SCAN_MEMARG,
    SCAN_MEMORY,
    SCAN_I32,
    SCAN_I64,
    SCAN_F32,
    SCAN_F64,
    SCAN_TYPES,
    SCAN_REF_TYPE,
    SCAN_PREFIX_FC,
    SCAN_PREFIX_FD,
    SCAN_INIT,
    SCAN_COPY,
    SCAN_TWO,
    SCAN_V128,
    SCAN_LANE,
    SCAN_MEMARG_LANE,
    SCAN_KIND_COUNT
};

typedef struct {
    const uint8_t *at;
    const uint8_t *end;
    bool bad;
} scan_t;

typedef struct {
    const uint8_t *at;
    uint32_t len;
} scan_name_t;

typedef struct {
    const uint8_t *at;
    uint32_t len;
} scan_body_t;

typedef struct {
    uint8_t *bytes;
    size_t len;
    size_t cap;
    bool bad;
} scan_out_t;

typedef struct {
    enum scan_role roles[SCAN_MEMORIES];
    bool wide[SCAN_MEMORIES];
    uint32_t memories;
    uint32_t imported;
    uint32_t fail;
    uint32_t defined;
    scan_body_t *bodies;
    uint32_t refused;
    uint32_t mutables;
    bool no_memory;
    char why[SCAN_WHY];
} scan_module_t;

enum scan_step : uint8_t {
    SCAN_FAILED = 0,
    SCAN_DONE,
    SCAN_WAITS
};

typedef struct scan_frame scan_frame_t;

typedef struct {
    scan_module_t acc;
    scan_module_t m;
    scan_out_t *canons;
    int32_t *match;
    bool *touched;
    scan_frame_t *frames;
    bool broken;
    bool no_memory;
} scan_job_t;

typedef struct {
    scan_job_t *job;
    const scan_module_t *m;
    scan_out_t *out;
    bool touches;
    uint32_t wait;
} scan_walk_t;

struct scan_frame {
    scan_walk_t w;
    scan_out_t out;
    scan_t s;
    uint32_t depth;
    uint32_t function;
};

typedef bool (*scan_handler_t)(scan_walk_t *w, scan_t *s,
    enum scan_kind kind);
typedef void (*scan_section_t)(scan_module_t *m, scan_t *s);

uint64_t scan_leb(scan_t *s, uint32_t *shift, uint8_t *last);
uint64_t scan_u64(scan_t *s);
uint32_t scan_u32(scan_t *s);
int64_t scan_s64(scan_t *s);
int32_t scan_s32(scan_t *s);
int64_t scan_s33(scan_t *s);
void scan_skip_const(scan_t *s, uint8_t op);
void scan_skip(scan_t *s, size_t n);

uint8_t scan_byte(scan_t *s);
void scan_name(scan_t *s, scan_name_t *name);
bool scan_name_is(const scan_name_t *name, const char *text);
bool scan_limits(scan_t *s);

void scan_put(scan_out_t *o, const void *bytes, size_t n);
void scan_put_u64(scan_out_t *o, uint64_t value);
void scan_refuse(scan_module_t *m, const char *head, uint32_t index,
    const char *tail);
void scan_free(scan_module_t *m);

void scan_add_memory(scan_module_t *m, scan_t *s, enum scan_role role,
    bool wide);
void scan_imports(scan_module_t *m, scan_t *s);
void scan_memories(scan_module_t *m, scan_t *s);

bool scan_is_bridge(const scan_module_t *m, uint32_t memory);
void scan_exports(scan_module_t *m, scan_t *s);
void scan_datas(scan_module_t *m, scan_t *s);

void scan_globals(scan_module_t *m, scan_t *s);

void scan_functions(scan_module_t *m, scan_t *s);
void scan_codes(scan_module_t *m, scan_t *s);
bool scan_read(scan_module_t *m, const uint8_t *bytes, size_t len);

enum scan_kind scan_kind_of(uint8_t op);
enum scan_kind scan_kind_of_fc(uint32_t op);
enum scan_kind scan_kind_of_fd(uint32_t op);

bool scan_immediate(scan_walk_t *w, scan_t *s, enum scan_kind kind);
enum scan_step scan_begin(scan_frame_t *f, const scan_body_t *body);
enum scan_step scan_resume(scan_frame_t *f);

bool scan_none(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_raw(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_number(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_labels(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_types(scan_walk_t *w, scan_t *s, enum scan_kind kind);

bool scan_block(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_call(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_two(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_prefix(scan_walk_t *w, scan_t *s, enum scan_kind kind);

bool scan_memarg(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_memory(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_copy(scan_walk_t *w, scan_t *s, enum scan_kind kind);
bool scan_init(scan_walk_t *w, scan_t *s, enum scan_kind kind);

bool scan_load(scan_job_t *job, const uint8_t *bytes, size_t len);
void scan_free_job(scan_job_t *job);
const uint8_t *scan_acc(size_t *len);

int32_t scan_matched(const scan_walk_t *w, uint32_t function);
void scan_match_from(scan_job_t *job, uint32_t root);
const char *scan_refused(const uint8_t *bytes, size_t len, char *why,
    uint32_t *mutables);

    #if defined(SCAN_CUT_SAY_BODIES) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SAY_BODIES is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_SAY_CANONS) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SAY_CANONS is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_SAY_MATCH) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SAY_MATCH is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_SAY_TOUCHED) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SAY_TOUCHED is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_SAY_FRAMES) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SAY_FRAMES is a cut of a test build only"
    #endif
    #if defined(SCAN_CUT_SAY_PUT) && !defined(TEST_BUILD)
        #error "SCAN_CUT_SAY_PUT is a cut of a test build only"
    #endif
    #ifdef SCAN_CUT_SAY_BODIES
constexpr bool SCAN_SILENT_BODIES = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_SILENT_BODIES;
    #else
constexpr bool SCAN_SILENT_BODIES = false;
    #endif
    #ifdef SCAN_CUT_SAY_CANONS
constexpr bool SCAN_SILENT_CANONS = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_SILENT_CANONS;
    #else
constexpr bool SCAN_SILENT_CANONS = false;
    #endif
    #ifdef SCAN_CUT_SAY_MATCH
constexpr bool SCAN_SILENT_MATCH = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_SILENT_MATCH;
    #else
constexpr bool SCAN_SILENT_MATCH = false;
    #endif
    #ifdef SCAN_CUT_SAY_TOUCHED
constexpr bool SCAN_SILENT_TOUCHED = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_SILENT_TOUCHED;
    #else
constexpr bool SCAN_SILENT_TOUCHED = false;
    #endif
    #ifdef SCAN_CUT_SAY_FRAMES
constexpr bool SCAN_SILENT_FRAMES = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_SILENT_FRAMES;
    #else
constexpr bool SCAN_SILENT_FRAMES = false;
    #endif
    #ifdef SCAN_CUT_SAY_PUT
constexpr bool SCAN_SILENT_PUT = true;
    #elif defined(TEST_BUILD)
extern bool SCAN_SILENT_PUT;
    #else
constexpr bool SCAN_SILENT_PUT = false;
    #endif

#endif

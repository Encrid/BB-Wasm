/*
** Copyright (C) 2026 Enkrid
**
** Under the GNU Affero General Public License, version 3 only: see license.
*/
#ifndef BRIDGE_BACKENDS_WASM_INSIDE_H
    #define BRIDGE_BACKENDS_WASM_INSIDE_H

    #if defined(WASM_CUT_NO_RESTORE) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_RESTORE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_LOWER) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_LOWER is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_STACK_OLD) && !defined(TEST_BUILD)
        #error "WASM_CUT_STACK_OLD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SAVE_ONCE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SAVE_ONCE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_KEY_TEXT) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_KEY_TEXT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_KIND) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_KIND is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_RANGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_RANGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_STACK_LEAST) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_STACK_LEAST is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_EDGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_EDGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_LEVEL) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_LEVEL is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_UNSET_TEXT) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_UNSET_TEXT is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_SETTING_FLAG_FIELD) && !defined(TEST_BUILD)
        #error "WASM_CUT_SETTING_FLAG_FIELD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_HEADER_SIZE) && !defined(TEST_BUILD)
        #error "WASM_CUT_HEADER_SIZE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_TIME_BACK) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_TIME_BACK is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_WATCH_BACK) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_WATCH_BACK is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_TIME_MIN) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_TIME_MIN is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_FUEL_BACK) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_FUEL_BACK is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_FUEL_MIN) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_FUEL_MIN is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_CHARGE) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_CHARGE is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_WORK_NOW) && !defined(TEST_BUILD)
        #error "WASM_CUT_WORK_NOW is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_PAYER) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_PAYER is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_ANY_EPOCH) && !defined(TEST_BUILD)
        #error "WASM_CUT_ANY_EPOCH is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_OWN_THREAD) && !defined(TEST_BUILD)
        #error "WASM_CUT_OWN_THREAD is a cut of a test build only"
    #endif
    #if defined(WASM_CUT_NO_REASON) && !defined(TEST_BUILD)
        #error "WASM_CUT_NO_REASON is a cut of a test build only"
    #endif

    #include <wasm.h>
    #include <wasmtime.h>

    #include "bridge_backend.h"
    #include "bridge_check.h"
    #include "os.h"

    #ifdef WASM_CUT_NO_RESTORE
constexpr bool WASM_NO_RESTORE = true;
    #else
constexpr bool WASM_NO_RESTORE = false;
    #endif
    #ifdef WASM_CUT_NO_LOWER
constexpr bool WASM_NO_LOWER = true;
    #else
constexpr bool WASM_NO_LOWER = false;
    #endif
    #ifdef WASM_CUT_STACK_OLD
constexpr bool WASM_STACK_OLD = true;
    #else
constexpr bool WASM_STACK_OLD = false;
    #endif
    #ifdef WASM_CUT_SAVE_ONCE
constexpr bool WASM_SAVE_ONCE = true;
    #else
constexpr bool WASM_SAVE_ONCE = false;
    #endif
    #ifdef WASM_CUT_SETTING_KEY_TEXT
constexpr bool WASM_NO_KEY_TEXT = true;
    #else
constexpr bool WASM_NO_KEY_TEXT = false;
    #endif
    #ifdef WASM_CUT_SETTING_KIND
constexpr bool WASM_NO_KIND = true;
    #else
constexpr bool WASM_NO_KIND = false;
    #endif
    #ifdef WASM_CUT_SETTING_RANGE
constexpr bool WASM_NO_RANGE = true;
    #else
constexpr bool WASM_NO_RANGE = false;
    #endif
    #ifdef WASM_CUT_SETTING_STACK_LEAST
constexpr bool WASM_NO_STACK_LEAST = true;
    #else
constexpr bool WASM_NO_STACK_LEAST = false;
    #endif
    #ifdef WASM_CUT_SETTING_EDGE
constexpr bool WASM_NO_EDGE = true;
    #else
constexpr bool WASM_NO_EDGE = false;
    #endif
    #ifdef WASM_CUT_SETTING_LEVEL
constexpr bool WASM_NO_LEVEL = true;
    #else
constexpr bool WASM_NO_LEVEL = false;
    #endif
    #ifdef WASM_CUT_SETTING_UNSET_TEXT
constexpr bool WASM_NO_UNSET_TEXT = true;
    #else
constexpr bool WASM_NO_UNSET_TEXT = false;
    #endif
    #ifdef WASM_CUT_SETTING_FLAG_FIELD
constexpr bool WASM_NO_FLAG_FIELD = true;
    #else
constexpr bool WASM_NO_FLAG_FIELD = false;
    #endif
    #ifdef WASM_CUT_HEADER_SIZE
constexpr bool WASM_ANY_HEADER = true;
    #else
constexpr bool WASM_ANY_HEADER = false;
    #endif
    #ifdef WASM_CUT_NO_TIME_BACK
constexpr bool WASM_NO_TIME_BACK = true;
    #else
constexpr bool WASM_NO_TIME_BACK = false;
    #endif
    #ifdef WASM_CUT_NO_WATCH_BACK
constexpr bool WASM_NO_WATCH_BACK = true;
    #else
constexpr bool WASM_NO_WATCH_BACK = false;
    #endif
    #ifdef WASM_CUT_NO_TIME_MIN
constexpr bool WASM_NO_TIME_MIN = true;
    #else
constexpr bool WASM_NO_TIME_MIN = false;
    #endif
    #ifdef WASM_CUT_NO_FUEL_BACK
constexpr bool WASM_NO_FUEL_BACK = true;
    #else
constexpr bool WASM_NO_FUEL_BACK = false;
    #endif
    #ifdef WASM_CUT_NO_FUEL_MIN
constexpr bool WASM_NO_FUEL_MIN = true;
    #else
constexpr bool WASM_NO_FUEL_MIN = false;
    #endif
    #ifdef WASM_CUT_NO_CHARGE
constexpr bool WASM_NO_CHARGE = true;
    #else
constexpr bool WASM_NO_CHARGE = false;
    #endif
    #ifdef WASM_CUT_WORK_NOW
constexpr bool WASM_WORK_NOW = true;
    #else
constexpr bool WASM_WORK_NOW = false;
    #endif
    #ifdef WASM_CUT_NO_PAYER
constexpr bool WASM_NO_PAYER = true;
    #else
constexpr bool WASM_NO_PAYER = false;
    #endif
    #ifdef WASM_CUT_ANY_EPOCH
constexpr bool WASM_ANY_EPOCH = true;
    #else
constexpr bool WASM_ANY_EPOCH = false;
    #endif
    #ifdef WASM_CUT_OWN_THREAD
constexpr bool WASM_OWN_THREAD = true;
    #else
constexpr bool WASM_OWN_THREAD = false;
    #endif
    #ifdef WASM_CUT_NO_REASON
constexpr bool WASM_NO_REASON = true;
    #else
constexpr bool WASM_NO_REASON = false;
    #endif

constexpr uint32_t WASM_PAGE = 65'536;

constexpr uint64_t WASM_FAR = (uint64_t)1 << 62;
constexpr uint64_t WASM_RETICK = 1'000'000;
constexpr uint64_t WASM_FUEL = UINT64_MAX;
constexpr int64_t WASM_OWN = 1;

constexpr char WASM_NO_MEMORY[] = "out of memory";
constexpr char WASM_STACK[] = "__stack_pointer";
constexpr char WASM_GIVE[] = "cannot give a module the memory it imports";
constexpr char WASM_LOWERED[] = "did not run: a trap left the stack of the "
    "module lower, and it exports no mutable i32 or i64 __stack_pointer: "
    "link it with -Wl,--export=__stack_pointer, or in Rust "
    "-C link-arg=--export=__stack_pointer";

enum wasm_engine : uint8_t {
    WASM_METERED = 1,
    WASM_INTERRUPTIBLE = 2
};

constexpr int WASM_ENGINES = 4;

enum wasm_key : uint8_t {
    WASM_KEY_RESERVATION = 0,
    WASM_KEY_GUARD = 1,
    WASM_KEY_STACK = 2,
    WASM_KEY_MARGIN = 3,
    WASM_KEY_WATCHDOG = 4,
    WASM_KEY_LEVEL = 5,
    WASM_KEY_COMPILE = 6
};

constexpr int WASM_SETTINGS = 7;

typedef struct {
    uint64_t reservation;
    uint64_t guard;
    uint64_t wasm_stack;
    uint64_t stack_margin;
    uint64_t watchdog_stack;
    wasmtime_opt_level_t opt_level;
    bool parallel_compilation;
} wasm_settings_t;

typedef struct wasm_around wasm_around_t;

struct backend {
    wasm_engine_t *engines[WASM_ENGINES];
    os_thread_t *watchdog;
    os_event_t *wake;
    os_mutex_t *lock;
    uint64_t until;
    uint64_t retick;
    wasm_around_t *running;
    backend_memory_t *adopting;
    wasm_settings_t settings;
    int quit;
};

typedef struct {
    uint64_t until;
    int quit;
} wasm_armed_t;

struct backend_memory {
    void *ptr;
    uint64_t len;
    wasmtime_module_t *holder[WASM_ENGINES];
};

struct backend_module {
    backend_t *b;
    enum wasm_engine kind;
    wasmtime_module_t *module;
    wasm_importtype_vec_t imports;
    wasm_exporttype_vec_t exports;
    uint32_t mutables;
};

struct backend_func {
    backend_instance_t *instance;
    const wasm_name_t *name;
    wasmtime_func_t func;
    backend_func_t *next;
};

struct wasm_around {
    backend_instance_t *i;
    uint64_t thread;
    bool timed;
    bool rung;
    uint64_t until;
    uint64_t fuel;
    uint64_t given;
    const wasm_around_t *payer;
    wasm_around_t *next;
    wasm_around_t *around;
};

struct backend_instance {
    backend_t *b;
    backend_module_t *m;
    wasm_engine_t *engine;
    wasmtime_store_t *store;
    wasmtime_context_t *ctx;
    wasmtime_linker_t *linker;
    wasmtime_instance_t instance;
    int instantiated;
    bool stacked;
    bool lowered;
    wasmtime_global_t stack;
    wasmtime_val_t stack_start;
    uint64_t deadline;
    uint64_t until;
    uint64_t work;
    int64_t memory_limit;
    int64_t element_limit;
    int64_t memories;
    backend_func_t *funcs;
    uint32_t check;
};

typedef struct {
    uint8_t *base;
    size_t size;
    size_t reserve;
    size_t guard;
} wasm_own_t;

typedef struct {
    backend_fn_t fn;
    void *ud;
    uint32_t params;
    uint32_t results;
    uint8_t param_kind[16];
    uint8_t result_kind[4];
} wasm_offered_t;

void wasm_drop(wasmtime_error_t *error);

int wasm_fail(backend_err_t *err, const char *what, wasmtime_error_t *error,
    wasm_trap_t *trap);
wasmtime_error_t *wasm_define_fail(backend_instance_t *i);
int wasm_tell_check(backend_instance_t *i, backend_err_t *err);

int wasm_instantiate(backend_instance_t *i, backend_err_t *err);
void wasm_arm(backend_instance_t *i, wasm_around_t *a);
void wasm_disarm(backend_instance_t *i, const wasm_around_t *a);
void wasm_take_fuel(backend_instance_t *i, wasm_around_t *a);
void wasm_give_fuel(backend_instance_t *i, const wasm_around_t *a);
void wasm_set_deadline(backend_instance_t *i, uint64_t until);
void wasm_arm_deadline(backend_instance_t *i, const wasm_around_t *a);
wasmtime_error_t *wasm_on_epoch(wasmtime_context_t *ctx, void *data,
    uint64_t *delta, wasmtime_update_deadline_kind_t *kind);
void wasm_keep_stack(backend_instance_t *i);
void wasm_save_stack(backend_instance_t *i);
void wasm_mend_stack(backend_instance_t *i);

int wasm_read_settings(wasm_settings_t *s, const backend_setting_t *settings,
    uint32_t count, backend_err_t *err);

wasmtime_error_t *wasm_make_own(const backend_t *b, size_t minimum,
    wasmtime_linear_memory_t *ret);

wasmtime_error_t *wasm_adopt_into(backend_instance_t *i, backend_memory_t *mem,
    wasmtime_extern_t *item, wasm_trap_t **trap);

void wasm_watch(void *arg);
void wasm_pick_watch(backend_t *b, uint64_t thread);

int wasm_start_watch(backend_t *b, backend_err_t *err);

wasm_engine_t *wasm_get_engine(backend_t *b, enum wasm_engine kind);

wasm_offered_t *wasm_make_offered(const backend_entry_t *entry);

void wasm_make_types(wasm_valtype_vec_t *vec, const enum backend_type *kinds,
    uint32_t count);

wasm_trap_t *wasm_call_offered(void *env, wasmtime_caller_t *caller,
    wasmtime_val_raw_t *raw, size_t count);

void wasm_set_limits(backend_instance_t *i);

bool wasm_takes_memories(const backend_module_t *m,
    const backend_memory_import_t *memories, uint32_t count,
    backend_err_t *err);

BACKEND_EXPORT void instance_set_work_limit(backend_instance_t *i,
    uint64_t units);

void wasm_find_func(backend_instance_t *i, backend_func_t *f);

#endif

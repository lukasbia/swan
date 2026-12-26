#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
#define SWAN_NORETURN [[noreturn]]
extern "C" {
#else
#define SWAN_NORETURN _Noreturn
#endif

typedef struct eMemoryStats {
    uint64_t live_bytes;
    uint64_t live_objects;
    uint64_t peak_bytes;
    uint64_t peak_objects;
    uint64_t allocation_failures;
    uint64_t invalid_reference_operations;
    uint64_t reference_overflows;
} eMemoryStats;

void __e_memory_stats(eMemoryStats* output);
void __e_memory_stats_reset_peak(void);
uint64_t __e_monotonic_time_ns(void);

void* __e_allocate(uint64_t size, void (*destroy)(void*));
void __e_retain(void* object);
void __e_release(void* object);
void __e_destroy(void* object);
void* __e_enum_new(uint64_t tag, uint64_t payload_count,
                       const uint64_t* payload, const uint8_t* managed);
uint32_t __e_enum_tag(void* value);
int __e_enum_equal(void* left, void* right);
void* __e_task_new(const void* result, uint64_t result_size,
                      void (*retain)(void*), void (*release)(void*));
void __e_task_get(void* task, void* output, uint64_t result_size);
void __e_print(const char* value);
void __e_log(const char* value);
void __e_panic(const char* message);
void __e_panic_at(const char* message, uint32_t line, uint32_t column);
char* __e_string_concat(const char* left, const char* right);
int __e_string_compare(const char* left, const char* right);
uint64_t __e_string_length(const char* value);

#ifdef __cplusplus
void* __e_array_new(uint64_t count, uint64_t element_size,
                       void (*retain)(void*) = nullptr,
                       void (*release)(void*) = nullptr);
#else
void* __e_array_new(uint64_t count, uint64_t element_size,
                       void (*retain)(void*), void (*release)(void*));
#endif
void* __e_array_element_ptr(void* array, uint64_t index);
void __e_array_set(void* array, uint64_t index, const void* value);
void __e_array_get(void* array, uint64_t index, void* output);
uint64_t __e_array_length(void* array);

void* __e_iterator_begin(void* array);
int __e_iterator_has_next(void* iterator);
void __e_iterator_next(void* iterator, void* output);


/* Runtime contexts provide per-execution limits and deterministic teardown. */
typedef struct eRuntimeContext eRuntimeContext;
typedef struct eRuntimeChannel eRuntimeChannel;
typedef void (*eRuntimeCleanup)(void* user_data);
typedef void (*eRuntimeCallback)(void* user_data);
typedef void (*eRuntimeLogHandler)(void* user_data, int32_t level,
                                      const char* message, uint64_t run_id,
                                      uint64_t trace_id, uint64_t span_id,
                                      const char* file_name, uint32_t line, uint32_t column);
typedef uint64_t (*eRuntimeClock)(void* user_data);

typedef enum eRuntimeErrorKind {
    SWAN_RUNTIME_ERROR_NONE = 0,
    SWAN_RUNTIME_ERROR_CANCELLED = 1,
    SWAN_RUNTIME_ERROR_TIMEOUT = 2,
    SWAN_RUNTIME_ERROR_STEP_LIMIT = 3,
    SWAN_RUNTIME_ERROR_MEMORY_LIMIT = 4,
    SWAN_RUNTIME_ERROR_STACK_LIMIT = 5,
    SWAN_RUNTIME_ERROR_CAPABILITY = 6,
    SWAN_RUNTIME_ERROR_QUEUE_FULL = 7,
    SWAN_RUNTIME_ERROR_HOST = 8,
    SWAN_RUNTIME_ERROR_PANIC = 9
} eRuntimeErrorKind;

typedef enum eRuntimeCapability {
    SWAN_CAPABILITY_FILESYSTEM = UINT64_C(1) << 0,
    SWAN_CAPABILITY_NETWORK = UINT64_C(1) << 1,
    SWAN_CAPABILITY_ENVIRONMENT = UINT64_C(1) << 2,
    SWAN_CAPABILITY_PROCESS = UINT64_C(1) << 3,
    SWAN_CAPABILITY_UI = UINT64_C(1) << 4
} eRuntimeCapability;

typedef struct eRuntimeConfig {
    uint64_t run_id;
    uint64_t trace_id;
    uint64_t span_id;
    uint64_t max_logs_per_run;    /* 0 means unlimited */
    uint64_t max_heap_bytes;       /* 0 unlimited; managed allocators charge fixed headers */
    uint64_t max_steps;            /* 0 means unlimited */
    uint64_t max_stack_depth;      /* 0 means unlimited */
    uint64_t timeout_ns;           /* 0 means no deadline */
    uint64_t max_pending_callbacks;/* 0 selects the default bound (1024) */
    uint64_t capabilities;         /* default-deny; zero grants nothing */
    uint64_t random_seed;          /* zero selects a fixed deterministic seed */
    eRuntimeClock clock;
    void* clock_user_data;
} eRuntimeConfig;

typedef struct eRuntimeFrame {
    char function_name[96];
    char file_name[160];
    uint32_t line;
    uint32_t column;
} eRuntimeFrame;
typedef void (*eRuntimeDebugHook)(void* user_data, const eRuntimeFrame* frame);

typedef struct eRuntimeError {
    int32_t kind;
    uint32_t line;
    uint32_t column;
    char message[256];
    uint32_t frame_count;
    eRuntimeFrame frames[32];
} eRuntimeError;

typedef struct eRuntimeMetrics {
    uint64_t run_id;
    uint64_t steps_consumed;
    uint64_t reserved_heap_bytes;      /* Includes fixed headers for runtime-managed allocations. */
    uint64_t peak_reserved_heap_bytes; /* Peak of the same quota-accounted total. */
    uint64_t callbacks_pending;
    uint64_t callbacks_rejected;
    uint64_t callbacks_executed;
    uint64_t errors;
    uint64_t started_at_ns;
    uint64_t elapsed_ns;
    uint64_t frame_count;
    uint64_t last_frame_ns;
    uint64_t peak_frame_ns;
    uint64_t logs_emitted;
    uint64_t logs_dropped;
} eRuntimeMetrics;

eRuntimeContext* e_runtime_create(const eRuntimeConfig* config);
/* Destroy from outside the context's active tasks, callbacks, and safepoint hooks.
 * Duplicate calls are rejected by the runtime registry while the handle is
 * still unregistered. The pointer is invalid after destroy and must not be
 * reused; all other API calls must stop or register before teardown begins. */
void e_runtime_destroy(eRuntimeContext* context);
/* Thread-local binding for generated code and host adapters. The caller must
 * unbind before destroying a context and restore nested bindings as needed. */
eRuntimeContext* e_runtime_set_current(eRuntimeContext* context);
eRuntimeContext* e_runtime_current(void);
/* Compiler-generated execution helpers. A null context is an unbounded no-op. */
int32_t e_runtime_generated_enter(eRuntimeContext* context,
                                    const char* function_name, const char* file_name,
                                    uint32_t line, uint32_t column);
void e_runtime_generated_leave(eRuntimeContext* context);
int32_t e_runtime_generated_safepoint(eRuntimeContext* context);
int32_t e_runtime_generated_consume_steps(eRuntimeContext* context, uint64_t steps);
/* Main-entry helpers create/destroy a default context only when none is bound. */
eRuntimeContext* e_runtime_generated_main_enter(void);
eRuntimeContext* e_runtime_generated_main_enter_with_capabilities(uint64_t capabilities);
void e_runtime_generated_main_leave(eRuntimeContext* context);
int32_t e_runtime_add_cleanup(eRuntimeContext* context,
                                 eRuntimeCleanup cleanup, void* user_data);
void e_runtime_cancel(eRuntimeContext* context);
/* Register long-running host/task work so destroy can cancel and drain it.
 * Pair enter/leave on the same thread; self-destruction is rejected. */
int32_t e_runtime_task_enter(eRuntimeContext* context);
void e_runtime_task_leave(eRuntimeContext* context);
void e_runtime_request_pause(eRuntimeContext* context);
void e_runtime_resume(eRuntimeContext* context);
/* Safepoints register their own active lifetime. Bracket broader host task
 * execution with task_enter/task_leave so teardown drains the full task. */
int32_t e_runtime_safepoint(eRuntimeContext* context);
void e_runtime_set_debugger_hook(eRuntimeContext* context,
                                    eRuntimeDebugHook hook, void* user_data);
void e_runtime_record_frame(eRuntimeContext* context, uint64_t frame_duration_ns);
int32_t e_runtime_is_cancelled(eRuntimeContext* context);
int32_t e_runtime_check(eRuntimeContext* context);
int32_t e_runtime_consume_steps(eRuntimeContext* context, uint64_t steps);
int32_t e_runtime_enter_frame(eRuntimeContext* context,
                                 const char* function_name, const char* file_name,
                                 uint32_t line, uint32_t column);
/* Update the top frame from generated code while its task is registered.
 * A zero/zero source span preserves the last known line and column. */
int32_t e_runtime_update_frame_location(eRuntimeContext* context,
                                           const char* file_name,
                                           uint32_t line, uint32_t column);
int32_t e_runtime_generated_update_frame_location(
    eRuntimeContext* context, const char* file_name,
    uint32_t line, uint32_t column);
void e_runtime_leave_frame(eRuntimeContext* context);
void e_runtime_set_error(eRuntimeContext* context, int32_t kind,
                            const char* message, uint32_t line, uint32_t column);
int32_t e_runtime_get_error(eRuntimeContext* context, eRuntimeError* output);
void e_runtime_clear_error(eRuntimeContext* context);
void* e_runtime_alloc(eRuntimeContext* context, uint64_t bytes);
void e_runtime_free(eRuntimeContext* context, void* allocation);
int32_t e_runtime_reserve_memory(eRuntimeContext* context, uint64_t bytes);
void e_runtime_release_memory(eRuntimeContext* context, uint64_t bytes);
int32_t e_runtime_has_capability(eRuntimeContext* context, uint64_t capability);
int32_t e_runtime_require_capability(eRuntimeContext* context, uint64_t capability);
int32_t e_runtime_enqueue(eRuntimeContext* context,
                             eRuntimeCallback callback, void* user_data);
/* Only the thread that created the context may drain its UI/host callback queue. */
uint64_t e_runtime_drain(eRuntimeContext* context, uint64_t max_callbacks);
void e_runtime_set_log_handler(eRuntimeContext* context,
                                  eRuntimeLogHandler handler, void* user_data);
void e_runtime_set_trace_context(eRuntimeContext* context,
                                    uint64_t trace_id, uint64_t span_id);
void e_runtime_log(eRuntimeContext* context, int32_t level, const char* message);
void e_runtime_log_at(eRuntimeContext* context, int32_t level, const char* message,
                         const char* file_name, uint32_t line, uint32_t column);
uint64_t e_runtime_now_ns(eRuntimeContext* context);
uint64_t e_runtime_random_u64(eRuntimeContext* context);
void e_runtime_get_metrics(eRuntimeContext* context, eRuntimeMetrics* output);

/* Bounded multi-producer/multi-consumer pointer channel. Payload ownership
 * remains with the caller; close wakes all blocked senders and receivers. */
eRuntimeChannel* e_runtime_channel_create(uint64_t capacity);
void e_runtime_channel_close(eRuntimeChannel* channel);
void e_runtime_channel_destroy(eRuntimeChannel* channel);
int32_t e_runtime_channel_send(eRuntimeContext* context,
                                  eRuntimeChannel* channel, void* message,
                                  uint64_t timeout_ns);
int32_t e_runtime_channel_receive(eRuntimeContext* context,
                                     eRuntimeChannel* channel, void** message,
                                     uint64_t timeout_ns);
uint64_t e_runtime_channel_size(eRuntimeChannel* channel);


#ifdef __cplusplus
}
#endif
#undef SWAN_NORETURN

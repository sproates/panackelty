#include "platform.h"
#include "scoped_control.h"
#include "scoped_run.h"

#include "buffer.h"
#include "builtins.h"
#include "console_write.h"
#include "console_read.h"
#include "host.h"
#include "host_capabilities.h"
#include "host_types.h"
#include "typed_native.h"
#include "crawl_registry.h"
#include "http_transport.h"
#include "http_runtime.h"
#include "filesystem_stage.h"
#include "gzip_stream.h"
#include "digest.h"
#include "http_state.h"
#include "numeric.h"
#include "program.h"
#include "process_async.h"
#include "render.h"
#include "root_read.h"
#include "tcp.h"
#include "tcp_server.h"
#include "utf8.h"
#include "value.h"
#include "state.h"
#include "verify.h"
#include "vm.h"
#include "schema.h"
#include "crawl_run.h"

#include <stdlib.h>
#include <time.h>
#include <string.h>
#ifndef __wasi__
#include <signal.h>
#endif

/* Stack-machine execution. Frames own stack slots and local references. */

/* Optional test-build observation. Normal and packaged VMs have no observer. */
#ifdef PANACK_VM_TEST_OBSERVER
#include PANACK_VM_TEST_OBSERVER
#endif

typedef struct {
    char *name;
    Value *value;
} Local;

enum { INLINE_CALL_ARGUMENTS = 8 };
enum { INLINE_CONSTRUCTOR_VALUES = 8 };

typedef struct {
    Function *function;
    VMSchemaCall *schema_call;
#ifdef PANACK_VM_TEST_OBSERVER
    VM_TEST_FRAME_FIELDS
#endif
    size_t coverage_function, coverage_pending_pc;
    bool coverage_pending;
    size_t pc, stack_count, stack_capacity, local_count, local_capacity;
    size_t failure_pc;
    bool failure_pc_valid;
    Value **stack;
    Local *locals;
    Value **local_slots;
    bool indexed_locals;
} Frame;

enum { REUSABLE_LOCAL_COUNTS = 8 };

struct VMExecution {
    VM *vm;
    Frame *frames;
    Value **spare_slots[REUSABLE_LOCAL_COUNTS];
    Value **constants;
    size_t constant_count;
    size_t frame_count, frame_capacity;
    Function *failure_function;
    size_t failure_pc, failure_depth;
    VMExecutionStatus status;
    Value *result;
    size_t exit_status;
    bool running, embedded, crawl_enabled;
    VMCrawlRun *crawl;
    VMScopedRequest scoped_request;
    bool scoped_pending, unsupported_service;
    struct VMScopedRun *scoped_run;
    VMHostCall host_call;
    VMServiceWait print_wait, read_wait;
    bool waiting_read, fake_fail, network_enabled, server_read_enabled;
    VMWorkerOperation worker_operation;
    VMSchemaHandle *worker_result;
    VMSchemaHandle *tcp_result;
    int host_result_operation;
    int http_result_operation;
    VMWorkerWait worker_wait;
    void *worker_context;
    VMTcpExchange *tcp;
    VMHttpTransport *http;
    VMHttpStreamRead *http_read;
    VMTcpServer *server;
    VMRootRead *root_read;
    VMConsoleWrite *console_write;
    VMConsoleRead *console_read;
    bool input_enabled;
    VMProcess *process;
    VMProcessOwner **process_owner;
    VMIOOwner **io_owner;
    bool process_enabled;
    uint64_t sleep_deadline;
    bool sleeping;
    bool console_enabled, yield_requested;
    Value *http_waiting;
    Value *state_waiting, *state_transform;
    StateReservation state_reservation;
    size_t state_return_depth;
#ifndef __wasi__
    bool owns_stop_signals;
    struct sigaction previous_interrupt, previous_terminate;
#endif
    bool filesystem_enabled;
    bool server_enabled;
    void *host_context;
};

/* Indexed frames with locals keep their operand stack immediately after
 * the local slots. Growing the stack can move both pointer arrays. */
enum { INITIAL_STACK = 16 };

/* Consumes the reference, including on allocation failure. */
static bool stack_push(Frame *frame, Value *v)
{
    if (frame->stack_count == frame->stack_capacity) {
        size_t locals = frame->indexed_locals ? frame->local_count : 0;
        size_t cap = frame->stack_capacity ? frame->stack_capacity * 2 : INITIAL_STACK;
        if (cap < frame->stack_capacity || cap > SIZE_MAX / sizeof(Value *) - locals) {
            release(v);
            return false;
        }
        Value **next = realloc(locals ? frame->local_slots : frame->stack,
                               (locals + cap) * sizeof(Value *));
        if (!next) {
            release(v);
            return false;
        }
        if (locals) frame->local_slots = next;
        frame->stack = next + locals;
        frame->stack_capacity = cap;
    }
    frame->stack[frame->stack_count++] = v;
    return true;
}

/* Transfers the stack reference to the caller, or records an underflow trap. */
static Value *stack_pop(Frame *frame, VM *vm)
{
    if (!frame->stack_count) {
        vm->error = "VM trap: operand stack underflow";
        return NULL;
    }
    return frame->stack[--frame->stack_count];
}

/* Local lookup borrows the reference; callers retain it before pushing. */
static Value *local_get(Frame *frame, const char *name, size_t slot)
{
    if (frame->indexed_locals) {
        return slot < frame->local_count ? frame->local_slots[slot] : NULL;
    }
    for (size_t i = frame->local_count; i-- > 0;) {
        if (!strcmp(frame->locals[i].name, name)) {
            return frame->locals[i].value;
        }
    }
    return NULL;
}

/* Replacing a local releases its old reference. Consumes value even on failure. */
static bool local_put(Frame *frame, const char *name, size_t slot, Value *value)
{
    if (frame->indexed_locals) {
        if (slot >= frame->local_count) {
            release(value);
            return false;
        }
        release(frame->local_slots[slot]);
        frame->local_slots[slot] = value;
        return true;
    }
    for (size_t i = 0; i < frame->local_count; i++) {
        if (!strcmp(frame->locals[i].name, name)) {
            release(frame->locals[i].value);
            frame->locals[i].value = value;
            return true;
        }
    }
    if (frame->local_count == frame->local_capacity) {
        size_t cap = frame->local_capacity ? frame->local_capacity * 2 : 16;
        Local *next = realloc(frame->locals, cap * sizeof(Local));
        if (!next) {
            release(value);
            return false;
        }
        frame->locals = next;
        frame->local_capacity = cap;
    }
    frame->locals[frame->local_count].name = copy_text(name);
    if (!frame->locals[frame->local_count].name) {
        release(value);
        return false;
    }
    frame->locals[frame->local_count++].value = value;
    return true;
}

/* Keep at most one initial allocation per small local count until this
 * advance ends. No slot owns a reference after the frame is released. */
static void discard_spare_slots(VMExecution *execution)
{
    for (size_t i = 0; i < REUSABLE_LOCAL_COUNTS; i++) {
        if (!execution->spare_slots[i]) continue;
        free(execution->spare_slots[i]);
        execution->spare_slots[i] = NULL;
    }
}

static void frame_free(Frame *frame, VMExecution *returning)
{
#ifdef PANACK_VM_TEST_OBSERVER
    VM_TEST_FRAME_FREE(frame);
#endif
    for (size_t i = 0; i < frame->stack_count; i++) {
        release(frame->stack[i]);
    }
    if (frame->indexed_locals) {
        for (size_t i = 0; i < frame->local_count; i++) release(frame->local_slots[i]);
        if (returning && frame->local_count && frame->local_count <= REUSABLE_LOCAL_COUNTS &&
            frame->stack_capacity == INITIAL_STACK && !returning->spare_slots[frame->local_count - 1]) {
            returning->spare_slots[frame->local_count - 1] = frame->local_slots;
        } else {
            free(frame->local_slots ? frame->local_slots : frame->stack);
        }
    } else {
        free(frame->stack);
        for (size_t i = 0; i < frame->local_count; i++) {
            free(frame->locals[i].name);
            release(frame->locals[i].value);
        }
        free(frame->locals);
    }
    if (frame->schema_call) {
        if (returning) vm_schema_call_finish(frame->schema_call);
        else vm_schema_call_release(frame->schema_call);
    }
}

static Value *constant_value(const Constant *c)
{
    if (c->tag == 0) {
        return value_big(V_NAT, &c->number);
    }
    if (c->tag == 1) {
        return value_big(V_INT, &c->number);
    }
    if (c->tag == 2) {
        PnBigInt n;
        if (!pn_big_copy(&n, &c->number)) {
            return NULL;
        }
        Value *v = value_decimal(&n, c->exponent);
        pn_big_free(&n);
        if (v && c->boolean && pn_big_is_zero(&v->as.decimal.coefficient)) {
            v->as.decimal.negative_zero = true;
        }
        return v;
    }
    if (c->tag == 3) {
        return value_data(V_STR, (uint8_t *)c->text, c->text_length);
    }
    if (c->tag == 4) {
        return value_bool(c->boolean);
    }
    return value_void();
}

/* Cache owns one reference; each execution of the instruction gets another.
 * Unverified native programs retain the uncached path. */
static Value *execution_constant(VMExecution *execution, const Instruction *instruction)
{
    Program *program = execution->vm->program;
    if (!program || !program->resolved_constants || instruction->constant.tag > 3) {
        return constant_value(&instruction->constant);
    }
    if (!execution->constants) {
        execution->constants = calloc(program->constant_count, sizeof(Value *));
        if (!execution->constants) return NULL;
        execution->constant_count = program->constant_count;
    }
    size_t slot = instruction->constant_slot;
    if (slot >= execution->constant_count) return NULL;
    if (!execution->constants[slot]) {
        execution->constants[slot] = constant_value(&instruction->constant);
    }
    return retain(execution->constants[slot]);
}

static void constants_clear(VMExecution *execution)
{
    for (size_t i = 0; i < execution->constant_count; i++) release(execution->constants[i]);
    free(execution->constants);
    execution->constants = NULL;
    execution->constant_count = 0;
}

/* Borrow arguments; each successfully installed local owns a retained reference.
 * Register partial frames before initialization so every failure is destroyable.
 */
static bool frame_push_raw(VMExecution *execution, Function *function, Value **arguments, VMSchemaCall *call)
{
    /* All invocation routes converge here. Native embedding may bypass verify;
     * metadata alone must not authorize a frame before typed value checks exist. */
    if (execution->vm->program && execution->vm->program->schema_owner && !call) {
        execution->vm->error = "VM trap: typed artifact execution is not implemented";
        return false;
    }
    if (!function || (function->param_count && !arguments)) {
        execution->vm->error = "VM trap: invalid function invocation";
        return false;
    }
    if (execution->frame_count == execution->frame_capacity) {
        size_t capacity = execution->frame_capacity ? execution->frame_capacity * 2 : 8;
        if (capacity < execution->frame_capacity || capacity > SIZE_MAX / sizeof(Frame)) {
            execution->vm->error = "native VM out of memory";
            return false;
        }
        Frame *frames = realloc(execution->frames, capacity * sizeof(Frame));
        if (!frames) {
            execution->vm->error = "native VM out of memory";
            return false;
        }
        execution->frames = frames;
        execution->frame_capacity = capacity;
    }
    Frame *frame = &execution->frames[execution->frame_count++];
    *frame = (Frame){.function = function};
    if (call) {
        if (!vm_schema_call_retain(call)) { execution->vm->error = "VM trap: typed call reference limit"; return false; }
        frame->schema_call = call;
    }
#ifdef PANACK_VM_TEST_OBSERVER
    VM_TEST_FRAME_ENTER(frame, function, arguments);
#endif
    if (execution->vm->program && execution->vm->program->resolved_locals) {
        frame->indexed_locals = true;
        if (function->local_count) {
            size_t count = function->local_count;
            if (count <= REUSABLE_LOCAL_COUNTS && execution->spare_slots[count - 1]) {
                frame->local_slots = execution->spare_slots[count - 1];
                execution->spare_slots[count - 1] = NULL;
                /* Stack entries are write-before-read. Locals start unbound. */
                memset(frame->local_slots, 0, count * sizeof(Value *));
            } else if (count <= SIZE_MAX / sizeof(Value *) - INITIAL_STACK) {
                frame->local_slots = calloc(count + INITIAL_STACK, sizeof(Value *));
            }
            if (!frame->local_slots) {
                execution->vm->error = "native VM out of memory";
                return false;
            }
            frame->stack = frame->local_slots + function->local_count;
            frame->stack_capacity = INITIAL_STACK;
        }
        frame->local_count = function->local_count;
    }
    for (size_t i = 0; i < function->param_count; i++) {
        if (!arguments[i]) {
            execution->vm->error = "VM trap: invalid function argument";
            return false;
        }
        /* Parameters occupy distinct, initially empty indexed slots. */
        if (frame->indexed_locals && i < frame->local_count) {
            frame->local_slots[i] = retain(arguments[i]);
        } else if (!local_put(frame, function->params[i], i, retain(arguments[i]))) {
            execution->vm->error = "native VM out of memory";
            return false;
        }
    }
    if (execution->vm->coverage) {
        frame->coverage_function = vm_coverage_function(execution->vm->coverage, function);
        vm_coverage_enter(execution->vm->coverage, frame->coverage_function);
    }
    return true;
}

static bool frame_push_closed(VMExecution *execution, Function *function, Value **arguments,
                               VMSchemaCall *call)
{
    Program *program = execution->vm->program;
    const VMSchemaFunction *contract = vm_schema_call_function(call);
    if (!program || !program->verified_typed || !contract || contract->function >= program->count ||
        &program->functions[contract->function] != function ||
        vm_schema_function(program->schema_owner, contract->function) != contract) {
        execution->vm->error = "VM trap: invalid typed closure environment";
        return false;
    }
    for (size_t i = 0; i < function->param_count; i++) {
        bool matches = false;
        if (!arguments || !arguments[i] || arguments[i]->kind==V_VOID || vm_schema_runtime_check(vm_schema_call_parameter(call, i), arguments[i],
                                                  &matches) != SCHEMA_OK || !matches) {
            execution->vm->error = "VM trap: typed argument mismatch";
            return false;
        }
    }
    return frame_push_raw(execution, function, arguments, call);
}

static bool frame_push_typed_indexed(VMExecution *execution, Function *function, Value **arguments,
                                    VMSchemaHandle *const *types, size_t type_count, size_t index)
{
    Program *program = execution->vm->program;
    if (!program || !program_typed_version(program->typed_version) || !program->schema_owner || !program->verified_typed) {
        execution->vm->error = "VM trap: typed artifact execution is not implemented";
        return false;
    }
    if (!program->functions || index >= program->count || &program->functions[index] != function) {
        execution->vm->error = "VM trap: invalid typed call environment";
        return false;
    }
    if (function->param_count && !arguments) {
        execution->vm->error = "VM trap: typed artifact execution is not implemented";
        return false;
    }
    VMSchemaCall *call = NULL;
    VMSchemaStatus status = vm_schema_call_create(program->schema_owner, (uint32_t)index,
                                                 types, type_count, &call);
    if (status != SCHEMA_OK) {
        execution->vm->error = status == SCHEMA_NO_MEMORY ? "native VM out of memory" : "VM trap: invalid typed call environment";
        return false;
    }
    bool result = frame_push_closed(execution, function, arguments, call);
    vm_schema_call_release(call);
    return result;
}

static bool frame_push_typed(VMExecution *execution, Function *function, Value **arguments,
                             VMSchemaHandle *const *types, size_t type_count)
{
    Program *program = execution->vm->program;
    if (!type_count && (!program || (!program->schema_owner && !program->typed_version && !program->verified_typed)))
        return frame_push_raw(execution, function, arguments, NULL);
    if (!program || !program_typed_version(program->typed_version) || !program->schema_owner || !program->verified_typed ||
        !function || (function->param_count && !arguments)) {
        execution->vm->error = "VM trap: typed artifact execution is not implemented";
        return false;
    }
    size_t index = 0;
    while (index < program->count && &program->functions[index] != function) index++;
    return frame_push_typed_indexed(execution, function, arguments, types, type_count, index);
}

static bool frame_push(VMExecution *execution, Function *function, Value **arguments)
{
    return frame_push_typed(execution, function, arguments, NULL, 0);
}

/* A generated closure body receives captures before its explicit parameters.
 * frame_push retains each value; this temporary vector only borrows them. */
static bool frame_push_captured(VMExecution *execution, Function *function, Value **arguments,
                                Value **captures, size_t capture_count, VMSchemaCall *call)
{
    Value *inline_values[INLINE_CALL_ARGUMENTS];
    if (function->param_count > SIZE_MAX / sizeof(Value *)) {
        execution->vm->error = "native VM out of memory";
        return false;
    }
    Value **values = function->param_count <= INLINE_CALL_ARGUMENTS ? inline_values
        : malloc(function->param_count * sizeof(Value *));
    if (!values) {
        execution->vm->error = "native VM out of memory";
        return false;
    }
    for (size_t i = 0; i < function->param_count; i++) {
        values[i] = i < capture_count ? captures[i] : arguments[i - capture_count];
    }
    bool result = call ? frame_push_closed(execution, function, values, call)
                       : frame_push(execution, function, values);
    if (values != inline_values) free(values);
    return result;
}

static void coverage_complete_pending(VMExecution *execution)
{
    if (!execution->vm->coverage || !execution->frame_count) return;
    Frame *frame = &execution->frames[execution->frame_count - 1];
    if (frame->coverage_pending) {
        vm_coverage_finish(execution->vm->coverage, frame->coverage_function,
                           frame->coverage_pending_pc, false);
        frame->coverage_pending = false;
    }
}

static bool tcp_complete_push(VMExecution *execution, Value *result);

static bool failure_append(VMExecution *execution, Function *function, size_t pc)
{
    VMFailure *failure = execution->vm->failure;
    Program *program = execution->vm->program;
    if (!program || !function || pc >= function->ins_count) return false;
    for (size_t i = 0; i < program->count; i++) {
        if (&program->functions[i] != function) continue;
        if (failure->count == VM_FAILURE_FRAMES) failure->truncated = true;
        else failure->frames[failure->count++] = (VMFailureFrame){i, pc};
        return true;
    }
    return false;
}

static void failure_capture(VMExecution *execution)
{
    VMFailure *failure = execution->vm->failure;
    if (!failure || failure->captured || !execution->vm->error) return;
    failure->captured = true;
    /* The dispatch origin survives a popped return frame or a partially pushed
     * callee. Neither case can be reconstructed by subtracting one from pc. */
    if (execution->failure_function)
        failure->origin_available = failure_append(execution, execution->failure_function, execution->failure_pc);
    size_t depth = execution->failure_depth;
    if (depth > execution->frame_count) depth = execution->frame_count + 1;
    size_t visited = 1;
    while (depth > 1) {
        if (visited++ == VM_FAILURE_FRAMES) { failure->truncated = true; break; }
        Frame *frame = &execution->frames[--depth - 1];
        if (frame->failure_pc_valid) failure_append(execution, frame->function, frame->failure_pc);
    }
}

static void frames_clear(VMExecution *execution)
{
    vm_scoped_request_clear(&execution->scoped_request); execution->scoped_pending=false;
    vm_scoped_run_destroy(execution->scoped_run); execution->scoped_run=NULL;
    failure_capture(execution);
    execution->failure_function = NULL;
    execution->failure_depth = 0;
    vm_schema_handle_release(execution->tcp_result);
    execution->tcp_result = NULL;
    execution->http_result_operation = 0;
    execution->host_result_operation = 0;
    vm_schema_handle_release(execution->worker_result);
    execution->worker_result = NULL;
    state_abort(&execution->state_reservation);
    release(execution->state_waiting);
    release(execution->state_transform);
    execution->state_waiting = execution->state_transform = NULL;
    execution->state_return_depth = 0;
    while (execution->frame_count) {
        frame_free(&execution->frames[--execution->frame_count], NULL);
    }
}

#ifndef __wasi__
static volatile sig_atomic_t service_stop_requested;
static bool service_signal_owner;

static void request_service_stop(int signal_number)
{
    (void)signal_number;
    service_stop_requested = 1;
}

static bool install_stop_signals(VMExecution *execution)
{
    if (service_signal_owner) {
        return false;
    }
    struct sigaction action = {0};
    action.sa_handler = request_service_stop;
    sigemptyset(&action.sa_mask);
    service_stop_requested = 0;
    if (sigaction(SIGINT, &action, &execution->previous_interrupt)) {
        return false;
    }
    if (sigaction(SIGTERM, &action, &execution->previous_terminate)) {
        sigaction(SIGINT, &execution->previous_interrupt, NULL);
        return false;
    }
    service_signal_owner = true;
    execution->owns_stop_signals = true;
    return true;
}
#endif

static void restore_stop_signals(VMExecution *execution)
{
#ifndef __wasi__
    if (execution->owns_stop_signals) {
        sigaction(SIGINT, &execution->previous_interrupt, NULL);
        sigaction(SIGTERM, &execution->previous_terminate, NULL);
        execution->owns_stop_signals = false;
        service_signal_owner = false;
        service_stop_requested = 0;
    }
#else
    (void)execution;
#endif
}

bool vm_callable_valid(const VM *vm, VMCallable callable, size_t arity)
{
    if (!vm || !vm->program || !callable.function) return false;
    if (program_function(vm->program, callable.function->name) != callable.function ||
        builtin(callable.function->name)) return false;
    if (program_typed_version(vm->program->typed_version)) {
        Value *value = callable.closure;
        if (!vm->program->verified_typed || !value || value->kind != V_CLOSURE ||
            !value_schema(value) || !value->as.named.name ||
            strcmp(value->as.named.name, callable.function->name) ||
            vm_schema_handle_owner(value_schema(value)) != vm->program->schema_owner ||
            value->as.named.count > callable.function->param_count ||
            arity != callable.function->param_count - value->as.named.count) return false;
        VMSchemaCall *call = value->as.named.schema_call;
        if (call) {
            if (vm_schema_call_function(call) != vm_schema_function(vm->program->schema_owner,
                    (uint32_t)(callable.function - vm->program->functions)) ||
                !vm_schema_closure_contract(value_schema(value), call, value->as.named.count)) return false;
            size_t work = 0;
            for (size_t i = 0; i < value->as.named.count; i++) {
                bool matches = false;
                if (!value->as.named.values[i] || value->as.named.values[i]->kind==V_VOID || vm_schema_runtime_check_work(vm_schema_call_parameter(call, i), value->as.named.values[i],
                                                 &matches, &work) != SCHEMA_OK || !matches) return false;
            }
            return true;
        }
        if (value->as.named.count) return false;
        return vm_schema_callable_contract(value_schema(value),
            (uint32_t)(callable.function - vm->program->functions));
    }
    size_t count = 0;
    if (callable.closure) {
        if (callable.closure->kind != V_CLOSURE ||
            strcmp(callable.closure->as.named.name, callable.function->name)) return false;
        count = callable.closure->as.named.count;
    }
    return count <= callable.function->param_count && arity == callable.function->param_count - count;
}

VMCallable vm_resolve_callable(const VM *vm, Value *value, size_t arity)
{
    VMCallable result = {0};
    if (!vm || !vm->program || !value || (value->kind != V_STR && value->kind != V_CLOSURE)) return result;
    if (program_typed_version(vm->program->typed_version) && value->kind != V_CLOSURE) return result;
    if (value->kind == V_CLOSURE) {
        if (!value->as.named.name) return result;
        result = (VMCallable){program_function(vm->program, value->as.named.name), value};
        return vm_callable_valid(vm, result, arity) ? result : (VMCallable){0};
    }
    const char *name = (const char *)value->as.bytes.data;
    size_t length = value->as.bytes.length;
    for (size_t i = 0; i < vm->program->count; i++) {
        Function *candidate = &vm->program->functions[i];
        if (strlen(candidate->name) == length && !memcmp(candidate->name, name, length)) {
            result = (VMCallable){candidate, NULL};
            return vm_callable_valid(vm, result, arity) ? result : (VMCallable){0};
        }
    }
    return result;
}

static Value *service_call(VMExecution *execution, Value **arguments)
{
    VM *vm = execution->vm;
    if (execution->embedded && !execution->server_enabled) {
        execution->unsupported_service=true; vm->error = "VM trap: TCP service is unavailable in this execution";
        return NULL;
    }
    Value *record = arguments[4];
    const char *fields[] = {"concurrency", "request_limit", "response_limit", "client_timeout_ms",
                            "drain_ms"};
    size_t values[5], port;
    if (arguments[0]->kind != V_STR || arguments[1]->kind != V_NAT ||
        !value_index(arguments[1], &port) || record->kind != V_RECORD ||
        strcmp(record->as.named.name, "TcpServiceLimits") || record->as.named.count != 5) {
        vm->error = "VM trap: invalid TCP service arguments";
        return NULL;
    }
    for (size_t i = 0; i < 5; i++) {
        Value *value = record->as.named.values[i];
        if (strcmp(record->as.named.names[i], fields[i]) || value->kind != V_NAT ||
            !value_index(value, &values[i])) {
            vm->error = "VM trap: invalid TCP service limits";
            return NULL;
        }
    }
    VMCallable handler = vm_resolve_callable(vm, arguments[2], 1);
    VMCallable ready = vm_resolve_callable(vm, arguments[5], 1);
    if (!ready.function || !ready.function->is_async || ready.function->pure) {
        vm->error = "VM trap: invalid service readiness callback";
        return NULL;
    }
    VMTcpServiceLimits limits = {values[0], values[1], values[2], values[3], values[4]};
    execution->server =
        tcp_server_start_service(vm, handler, arguments[3], arguments[0], port, limits,
                                 !execution->embedded || execution->network_enabled);
    if (!execution->server) {
        vm->error = "native VM out of memory";
        return NULL;
    }
    if (!execution->embedded || execution->filesystem_enabled) {
        tcp_server_enable_filesystem(execution->server);
    }
    if (!execution->embedded || execution->console_enabled) {
        tcp_server_enable_console(execution->server);
    }
    if (!execution->embedded || execution->process_enabled) tcp_server_enable_process(execution->server);
    if (!tcp_server_done(execution->server)) {
        char *names[] = {"address", "port"};
        Value *fields[] = {arguments[0], arguments[1]};
        Value *context = NULL;
        if (vm->program->verified_typed) {
            VMSchemaStatus status = ready.closure ? vm_schema_record_create(
                vm_schema_handle_argument(value_schema(ready.closure), 0), fields, 2, &context) : SCHEMA_INVALID;
            if (status != SCHEMA_OK) vm->error = status == SCHEMA_NO_MEMORY
                ? "native VM out of memory" : "VM trap: invalid typed readiness context";
        } else context = named_value(V_RECORD, "TcpServiceReady", names, fields, 2);
        bool configured = context && tcp_server_set_ready_handler(execution->server, ready, context,
                                                                  !execution->embedded ||
                                                                      execution->console_enabled);
        release(context);
#ifndef __wasi__
        if (configured && !execution->embedded) {
            configured = install_stop_signals(execution);
        }
#endif
        if (!configured) {
            tcp_server_destroy(execution->server);
            execution->server = NULL;
            if (!vm->error) vm->error = context ? "VM trap: service readiness setup failed" : "native VM out of memory";
            return NULL;
        }
    }
    execution->status = VM_WAITING;
    return NULL;
}

/* Source types do not survive in v9; check the full limits schema and resolve
 * the actual named handler against this execution's verified program. */
static Value *server_call_mode(VMExecution *execution, Value **arguments, bool streaming)
{
    VM *vm = execution->vm;
    if (execution->embedded && !execution->server_enabled) {
        execution->unsupported_service=true; vm->error = "VM trap: TCP server is unavailable in this execution";
        return NULL;
    }
    const char *fields[] = {"clients",        "concurrency",       "request_limit",
                            "response_limit", "client_timeout_ms", "admission_timeout_ms",
                            "drain_ms"};
    size_t record_index = streaming ? 4 : 3;
    Value *record = arguments[record_index];
    size_t values[7], port;
    if (arguments[0]->kind != V_STR || arguments[1]->kind != V_NAT ||
        !value_index(arguments[1], &port) || record->kind != V_RECORD ||
        strcmp(record->as.named.name, "TcpServerLimits") || record->as.named.count != 7) {
        vm->error = "VM trap: invalid TCP server arguments";
        return NULL;
    }
    for (size_t i = 0; i < 7; i++) {
        Value *value = record->as.named.values[i];
        if (strcmp(record->as.named.names[i], fields[i]) || value->kind != V_NAT ||
            !value_index(value, &values[i])) {
            vm->error = "VM trap: invalid TCP server limits";
            return NULL;
        }
    }
    VMCallable handler = vm_resolve_callable(vm, arguments[2], 1);
    VMTcpServerLimits limits = {values[0], values[1], values[2], values[3],
                                values[4], values[5], values[6]};
    execution->server = streaming
                            ? tcp_server_start_stream(vm, handler, arguments[3], arguments[0], port,
                                                      limits,
                                                      !execution->embedded || execution->network_enabled)
                            : tcp_server_start(vm, handler, arguments[0], port, limits,
                                               !execution->embedded || execution->network_enabled);
    if (execution->server && (!execution->embedded || execution->filesystem_enabled)) {
        tcp_server_enable_filesystem(execution->server);
    }
    if (execution->server && (!execution->embedded || execution->console_enabled)) {
        tcp_server_enable_console(execution->server);
    }
    if (execution->server && (!execution->embedded || execution->process_enabled)) tcp_server_enable_process(execution->server);
    if (!execution->server) {
        vm->error = "native VM out of memory";
    } else {
        execution->status = VM_WAITING;
    }
    return NULL;
}

static Value *server_call(VMExecution *execution, Value **arguments)
{
    return server_call_mode(execution, arguments, false);
}

static Value *http_unit_result(void)
{
    Value *unit = value_unit();
    if (!unit) return NULL;
    Value *result = named_value(V_VARIANT, "Ok", NULL, &unit, 1);
    release(unit);
    return result;
}

static void state_error(VM *vm, StateStatus status)
{
    vm->error = status == STATE_OUT_OF_MEMORY ? "native VM out of memory"
        : "VM trap: State requires immutable data without cells, callables or resources";
}

/* Start the transform on this execution's normal budgeted frame stack. Retrying
 * a reservation never runs the callback; only its successful owner invokes it. */
static Value *execution_state(VMExecution *execution, Value *cell, Value *transform)
{
    VM *vm = execution->vm;
    if (!cell || cell->kind != V_STATE || !cell->as.state.payload) {
        vm->error = "VM trap: State read/update requires a State cell";
        return NULL;
    }
    bool typed = vm->program && vm->program->verified_typed;
    if (typed && (!value_schema(cell) || vm_schema_handle_kind(value_schema(cell)) != SCHEMA_STATE ||
        vm_schema_handle_owner(value_schema(cell)) != vm->program->schema_owner)) {
        vm->error = "VM trap: invalid typed State cell";
        return NULL;
    }
    StateStatus status;
    if (!transform) {
        Value *result = state_read(cell, &status);
        if (status == STATE_OK) return result;
    } else {
        VMCallable callback = vm_resolve_callable(vm, transform, 1);
        if (!callback.function || !callback.function->pure || callback.function->is_async) {
            vm->error = "VM trap: State update requires a pure one-argument callback";
            return NULL;
        }
        if (typed) {
            VMSchemaHandle *type = value_schema(transform);
            VMSchemaHandle *payload = vm_schema_handle_argument(value_schema(cell), 0);
            bool input = false, output = false;
            if (!type || vm_schema_handle_kind(type) != SCHEMA_CALLABLE ||
                vm_schema_handle_target(type) != SCHEMA_PURE || vm_schema_handle_arity(type) != 2 ||
                vm_schema_handle_equal(payload, vm_schema_handle_argument(type, 0), &input) != SCHEMA_OK || !input ||
                vm_schema_handle_equal(payload, vm_schema_handle_argument(type, 1), &output) != SCHEMA_OK || !output) {
                vm->error = "VM trap: State update requires its exact pure payload contract";
                return NULL;
            }
        }
        status = state_reserve(cell, &execution->state_reservation);
        if (status == STATE_OK) {
            Value *snapshot = state_reserved_read(&execution->state_reservation);
            if (!snapshot) { state_error(vm, STATE_INVALID); return NULL; }
            execution->state_return_depth = execution->frame_count;
            if (callback.closure) frame_push_captured(execution, callback.function, &snapshot,
                callback.closure->as.named.values, callback.closure->as.named.count, callback.closure->as.named.schema_call);
            else frame_push(execution, callback.function, &snapshot);
            release(snapshot);
            return NULL;
        }
    }
    if (status == STATE_BUSY) {
        execution->state_waiting = retain(cell);
        execution->state_transform = retain(transform);
        execution->status = VM_WAITING;
    } else state_error(vm, status);
    return NULL;
}

/* Expose only numeric tables to the synchronous legacy adapters. In
 * particular a guessed slot cannot publish or close an opaque stage. */
static VM numeric_resources(VM *vm)
{
    return (VM){.filesystem_stages = vm->numeric_stages, .gzip_streams = vm->numeric_gzip,
                .digests = vm->numeric_digests};
}

void vm_numeric_resources_destroy(VM *vm)
{
    VM numeric = numeric_resources(vm);
    filesystem_stage_destroy(&numeric);
    gzip_stream_destroy(&numeric);
    digest_destroy(&numeric);
    vm->numeric_stages = NULL;
    vm->numeric_gzip = NULL;
    vm->numeric_digests = NULL;
}

static bool execution_io_prepare(VMExecution *e)
{
    if(!e->io_owner || *e->io_owner) return true;
    *e->io_owner=io_owner_create();
    if(!*e->io_owner) { e->vm->error="native VM out of memory"; return false; }
    return true;
}
static VMIOOwner *execution_io_owner(VMExecution *e)
{ return e->io_owner?*e->io_owner:NULL; }
static Value *execution_builtin(VMExecution *execution, const Builtin *entry, Value **arguments,
                                bool *called_function, VMSchemaHandle *await_result)
{
    if(execution->vm->program->verified_typed)for(size_t i=0;i<entry->arity;i++)
        if(!arguments||!arguments[i]||arguments[i]->kind==V_VOID){execution->vm->error="VM trap: Void is not a native argument";return NULL;}
    int http_operation=execution->vm->program->verified_typed ? typed_http_native(entry->name) : -1;
    if(http_operation>=25 && http_operation<=33) {
        if(execution->embedded&&!execution->network_enabled) {
            execution->unsupported_service=true; execution->vm->error="VM trap: HTTP transport is unavailable in this execution";return NULL;
        }
        if(http_operation==25||http_operation==28||http_operation==31)
            return http_stream_open_checked(execution->vm,arguments,http_operation!=25,await_result);
        if(http_operation<=30)return entry->call(execution->vm,entry->name,arguments);
    }
    if (execution->vm->program->verified_typed && !strcmp(entry->name,"http_state_create")) {
        Value *value=NULL;
        VMSchemaStatus status=vm_schema_host_create(await_result,&value);
        if (status==SCHEMA_OK) {
            value->as.http_state=http_state_create(arguments[0],arguments[1],arguments[2]);
            if (!value->as.http_state) status=SCHEMA_NO_MEMORY;
            else if (!http_value_bind(value)) status=SCHEMA_LIMIT;
        }
        if (status!=SCHEMA_OK) {
            release(value);
            execution->vm->error=status==SCHEMA_NO_MEMORY ? "native VM out of memory" : "VM trap: invalid typed HTTP creation";
            return NULL;
        }
        return value;
    }
    *called_function = false;
    if (entry->dispatch == BUILTIN_STATE_CREATE) {
        if (execution->vm->program && execution->vm->program->verified_typed) {
            Value *result = NULL;
            VMSchemaStatus status = vm_schema_state_create(await_result, arguments[0], &result);
            if (status != SCHEMA_OK) execution->vm->error = status == SCHEMA_NO_MEMORY
                ? "native VM out of memory" : "VM trap: invalid typed State creation";
            return result;
        }
        StateStatus status;
        Value *result = state_create(arguments[0], &status);
        if (!result) state_error(execution->vm, status);
        return result;
    }
    if (entry->dispatch == BUILTIN_STATE_READ || entry->dispatch == BUILTIN_STATE_UPDATE) {
        *called_function = entry->dispatch == BUILTIN_STATE_UPDATE;
        return execution_state(execution, arguments[0], *called_function ? arguments[1] : NULL);
    }
    if (entry->dispatch == BUILTIN_HTTP_CONNECTION_CONTINUE) {
        if (tcp_server_http_continue(execution->vm, arguments[0])) {
            execution->waiting_read = true;
            execution->status = VM_WAITING;
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_HTTP_LISTEN_ORDINARY || entry->dispatch == BUILTIN_HTTP_LISTEN_CONTEXTUAL) {
        VM *vm = execution->vm;
        VMCallable worker = vm_resolve_callable(vm, arguments[1], 1);
        if (!worker.function || !worker.function->is_async || worker.function->pure) { vm->error = "VM trap: invalid HTTP worker"; return NULL; }
        if (execution->embedded && !execution->server_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: listener capability is unavailable";
            return NULL;
        }
        Value *result = http_runtime_listen(vm, arguments[0], worker,
            entry->dispatch == BUILTIN_HTTP_LISTEN_CONTEXTUAL,
            !execution->embedded || execution->network_enabled,
            !execution->embedded || execution->filesystem_enabled,
            !execution->embedded || execution->console_enabled,
            !execution->embedded || execution->process_enabled);
#ifndef __wasi__
        if (http_runtime_active(vm->http_runtime) && !vm->http_runtime->owner->owns_stop_signals &&
            !install_stop_signals(vm->http_runtime->owner)) {
            release(result);
            vm->error = "HTTP signal setup failed";
            return NULL;
        }
#endif
        execution->yield_requested = true;
        return result;
    }
    if (entry->dispatch == BUILTIN_HTTP_CLOSE || entry->dispatch == BUILTIN_HTTP_DESTROY) {
        VM *vm = execution->vm;
        if (arguments[0]->kind != V_HTTP_STATE || !arguments[0]->as.http_state || !typed_http_owner(vm,arguments[0]) ||
            !http_runtime_request_close(vm->http_runtime, arguments[0], entry->dispatch == BUILTIN_HTTP_DESTROY)) {
            vm->error = "VM trap: invalid HTTP shutdown handle";
            return NULL;
        }
        if (!arguments[0]->as.http_state->resource) return http_unit_result();
        execution->http_waiting = retain(arguments[0]);
        execution->status = VM_WAITING;
        return NULL;
    }
    if (entry->dispatch == BUILTIN_HTTP_CONNECTION_INVOKE) {
        Value *call_arguments[3];
        VMCallable handler = {0};
        Function *target = http_connection_handler(execution->vm, arguments, call_arguments, &handler);
        if (target) {
            *called_function = true;
            if (handler.closure) frame_push_captured(execution, target, call_arguments,
                handler.closure->as.named.values, handler.closure->as.named.count, handler.closure->as.named.schema_call);
            else frame_push(execution, target, call_arguments);
        }
        return NULL;
    }
    VM *vm = execution->vm;
    if (vm->coverage && !vm->coverage_run && (entry->dispatch == BUILTIN_HTTP_TRANSPORT_EXCHANGE ||
        entry->dispatch == BUILTIN_TCP_SERVE || entry->dispatch == BUILTIN_TCP_SERVICE ||
        entry->dispatch == BUILTIN_TCP_SERVE_STREAM || entry->dispatch == BUILTIN_PROCESS_RUN ||
        entry->dispatch == BUILTIN_RUN_BYTECODE || entry->dispatch == BUILTIN_RUN_BYTECODE_ARGS)) {
        vm_coverage_gap(vm->coverage);
    }
    if (entry->dispatch == BUILTIN_TCP_SERVICE) {
        return service_call(execution, arguments);
    }
    if (entry->dispatch == BUILTIN_PROCESS_RUN_ASYNC) {
        if (execution->embedded && !execution->process_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: subprocess service is unavailable in this execution";
        } else {
            if(execution->process_owner && !*execution->process_owner) {
                *execution->process_owner=process_owner_create();
                if(!*execution->process_owner) { vm->error="native VM out of memory"; return NULL; }
            }
            execution->process = process_async_start_owned(vm, arguments,
                !strcmp(entry->name, "process_run_isolated_async"), execution->process_owner?*execution->process_owner:NULL);
            if (execution->process) execution->status = VM_WAITING;
            else if (!vm->error) vm->error = "native VM out of memory";
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_HOST_SLEEP_ASYNC) {
        Value *result = NULL;
        execution->sleeping = host_sleep_start(vm, arguments[0], &execution->sleep_deadline, &result);
        if (execution->sleeping) execution->status = VM_WAITING;
        return result;
    }
    if (entry->dispatch == BUILTIN_CPU_RESOURCE_ASYNC) {
        Value *result = !strncmp(entry->name, "sha256_", 7)
            ? digest_resource_checked(vm, entry->name, arguments, await_result)
            : gzip_resource_checked(vm, entry->name, arguments, await_result);
        execution->yield_requested = true;
        return result;
    }
    if (entry->dispatch == BUILTIN_CRAWL_PACING_ASYNC) {
        return !strcmp(entry->name, "crawl_pace_until_async")
            ? vm_crawl_pacing_until(vm, arguments, await_result)
            : vm_crawl_pacing_call(vm, arguments, await_result);
    }
    if (entry->dispatch == BUILTIN_INSTANT_NOW_ASYNC) {
        return host_type_call(vm, "instant_now", NULL);
    }
    if (entry->dispatch == BUILTIN_ENVIRONMENT_LOOKUP_ASYNC) {
        return host_call(vm, "environment_lookup_async", arguments);
    }
    if (entry->dispatch == BUILTIN_HOST_ARGUMENTS_ASYNC) {
        if (execution->embedded && !execution->console_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: invocation service is unavailable in this execution";
            return NULL;
        }
        return host_call(vm, "command_args", NULL);
    }
    if (entry->dispatch == BUILTIN_HOST_EXIT_ASYNC) {
        if (arguments[0]->kind != V_NAT || !value_index(arguments[0], &execution->exit_status) ||
            execution->exit_status > 255) {
            vm->error = "VM trap: invalid process status";
        } else if (execution->embedded || http_runtime_active(vm->http_runtime)) {
            execution->status = VM_EXITED;
        } else {
            return host_call(vm, "process_exit", arguments);
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_CONSOLE_INPUT_ASYNC) {
        if (execution->embedded && !execution->input_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: console input is unavailable in this execution";
        } else {
            if(!execution_io_prepare(execution)) return NULL;
            execution->console_read = console_read_start_owned(vm, arguments[0],execution_io_owner(execution));
            if (!execution->console_read && !vm->error) vm->error = "native VM out of memory";
            if (execution->console_read) execution->status = VM_WAITING;
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_HOST_STDOUT_ASYNC || entry->dispatch == BUILTIN_HOST_STDERR_ASYNC ||
        entry->dispatch == BUILTIN_CONSOLE_OUTPUT_ASYNC) {
        if (execution->embedded && !execution->console_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: console service is unavailable in this execution";
        } else {
            if(!execution_io_prepare(execution)) return NULL;
            if (entry->dispatch == BUILTIN_CONSOLE_OUTPUT_ASYNC) {
                if (arguments[1]->kind != V_BOOL || arguments[2]->kind != V_BOOL) {
                    vm->error = "VM trap: console output flags require Bool";
                    return NULL;
                }
                execution->console_write = console_write_start_owned(vm, arguments[0],
                    arguments[1]->as.boolean, arguments[2]->as.boolean, false,execution_io_owner(execution));
            } else {
                execution->console_write =
                    console_write_start_owned(vm, arguments[0], entry->dispatch == BUILTIN_HOST_STDERR_ASYNC,true,true,execution_io_owner(execution));
            }
            if (!execution->console_write && !vm->error) {
                vm->error = "native VM out of memory";
            }
            if (execution->console_write) {
                execution->status = VM_WAITING;
            }
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_FS_READ_BENEATH_ASYNC ||
        entry->dispatch == BUILTIN_FS_ROOT_IDENTITY_ASYNC || entry->dispatch == BUILTIN_FILESYSTEM_ASYNC) {
        if (execution->embedded && !execution->filesystem_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: filesystem service is unavailable in this execution";
        } else {
            if(!execution_io_prepare(execution)) return NULL;
            if (entry->dispatch == BUILTIN_FILESYSTEM_ASYNC) {
                char operation[64];
                size_t length = strlen(entry->name) - strlen("_async");
                if (length >= sizeof(operation)) {
                    vm->error = "VM trap: invalid asynchronous filesystem dispatch";
                    return NULL;
                }
                memcpy(operation, entry->name, length);
                operation[length] = 0;
                execution->root_read = filesystem_async_start_owned(vm, operation, arguments,execution_io_owner(execution));
            } else {
                execution->root_read =
                    filesystem_async_start_owned(vm,entry->dispatch == BUILTIN_FS_ROOT_IDENTITY_ASYNC?"fs_root_identity":"fs_read_beneath",arguments,execution_io_owner(execution));
            }
            if (!execution->root_read && !vm->error) {
                vm->error = "native VM out of memory";
            }
            if (execution->root_read) {
                execution->status = VM_WAITING;
            }
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_TCP_SERVE) {
        return server_call(execution, arguments);
    }
    if (entry->dispatch == BUILTIN_TCP_SERVE_STREAM) {
        return server_call_mode(execution, arguments, true);
    }
    if (entry->dispatch == BUILTIN_TCP_SERVER_READ_CHUNK) {
        size_t limit;
        if (arguments[0]->kind != V_NAT || !value_index(arguments[0], &limit) || !limit ||
            limit > 16384 || !execution->embedded || !execution->read_wait ||
            !execution->server_read_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: TCP server read is unavailable in this execution";
        } else if (execution->read_wait(execution->host_context, arguments[0], &vm->error)) {
            execution->waiting_read = true;
            execution->status = VM_WAITING;
        } else if (!vm->error) {
            vm->error = "VM trap: TCP server read registration failed";
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_TCP_EXCHANGE) {
        if (execution->embedded && !execution->network_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: TCP service is unavailable in this execution";
        } else {
            execution->tcp = tcp_exchange_start(arguments);
            if (!execution->tcp) vm->error = "native VM out of memory";
            else {
                execution->waiting_read = true;
                execution->status = VM_WAITING;
            }
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_HTTP_STREAM_OPEN || entry->dispatch == BUILTIN_HTTP_STREAM_READ ||
        entry->dispatch == BUILTIN_HTTP_STREAM_CLOSE) {
        if (execution->embedded && !execution->network_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: HTTP transport is unavailable in this execution";
            return NULL;
        }
        if (entry->dispatch == BUILTIN_HTTP_STREAM_OPEN) return http_stream_open_typed(vm, arguments);
        if (entry->dispatch == BUILTIN_HTTP_STREAM_CLOSE) return http_stream_close_typed(vm, arguments[0]);
        Value *error = NULL;
        execution->http_read = http_stream_read_start(vm, arguments[0], &error);
        if (!execution->http_read) {
            if (!error) vm->error = "native VM out of memory";
            return error;
        }
        execution->waiting_read = true;
        execution->status = VM_WAITING;
        return NULL;
    }
    if (entry->dispatch == BUILTIN_HTTP_TRANSPORT_EXCHANGE) {
        if (execution->embedded && !execution->network_enabled) {
            execution->unsupported_service=true; vm->error = "VM trap: HTTP transport is unavailable in this execution";
        } else {
            execution->http = http_transport_start(arguments);
            if (!execution->http) vm->error = "native VM out of memory";
            else {
                execution->waiting_read = true;
                execution->status = VM_WAITING;
            }
        }
        return NULL;
    }
    int registry_op=typed_crawl_registry_operation(entry->name);
    if (registry_op>=0 && registry_op!=3) {
        if (!await_result || (registry_op==0 && execution->embedded && !execution->crawl_enabled)) {
            execution->unsupported_service=true; vm->error="VM trap: crawl service is unavailable"; return NULL;
        }
        return vm_crawl_registry_call(vm,registry_op,arguments,await_result);
    }
    if (entry->dispatch == BUILTIN_CRAWL_RUN || entry->dispatch == BUILTIN_CRAWL_BATCH || entry->dispatch == BUILTIN_CRAWL_SCHEDULE || entry->dispatch == BUILTIN_CRAWL_ROUTES) {
        if (!await_result || (execution->embedded && !execution->crawl_enabled)) {
            execution->unsupported_service=true; vm->error = "VM trap: crawl service is unavailable";
            return NULL;
        }
        const char *error = NULL;
        execution->crawl = (entry->dispatch == BUILTIN_CRAWL_ROUTES ? vm_crawl_routes_create : entry->dispatch == BUILTIN_CRAWL_SCHEDULE ? vm_crawl_schedule_create : entry->dispatch == BUILTIN_CRAWL_BATCH ? vm_crawl_batch_create : vm_crawl_run_create)(vm, arguments, await_result,
            !execution->embedded || execution->network_enabled,
            !execution->embedded || execution->filesystem_enabled,
            !execution->embedded || execution->console_enabled, &error);
        if (!execution->crawl) {
            Value *problem = value_data(V_STR, (const uint8_t *)error, strlen(error)), *result = NULL;
            if (!problem || vm_schema_variant_create(await_result, 1, &problem, 1, &result) != SCHEMA_OK)
                vm->error = "native VM out of memory";
            release(problem);
            return result;
        }
        execution->status = VM_WAITING;
        return NULL;
    }
    if (entry->dispatch == BUILTIN_WORKER_SEND || entry->dispatch == BUILTIN_WORKER_RECEIVE) {
        bool send = entry->dispatch == BUILTIN_WORKER_SEND;
        VMWorkerOperation operation = send ? VM_WORKER_SEND : VM_WORKER_RECEIVE;
        bool typed = vm->program && vm->program->verified_typed;
        if (!typed && (!strcmp(entry->name, "worker_send_value_async") ||
                       !strcmp(entry->name, "worker_receive_value_async"))) {
            vm->error = "VM trap: composite worker operations require typed bytecode";
            return NULL;
        }
        /* The instruction handle is borrowed here; a registered wait retains it.
         * Legacy typed AWAIT_CALL continues to use its enclosing result. */
        VMSchemaHandle *result_type = await_result;
        if (!result_type && typed && execution->frame_count)
            result_type = vm_schema_call_result(execution->frames[execution->frame_count - 1].schema_call);
        if (arguments[0]->kind != V_WORKER_ENDPOINT ||
            (typed ? !typed_worker_result_contract(result_type, value_schema(arguments[0]), send)
                   : value_schema(arguments[0]) || (send && arguments[1]->kind != V_BYTES))) {
            vm->error = "VM trap: invalid worker operation arguments";
        } else if (!execution->worker_wait) {
            execution->unsupported_service=true; vm->error = "VM trap: worker service is unavailable";
        } else if (typed && !vm_schema_handle_retain(result_type)) {
            vm->error = "VM trap: typed worker result reference limit";
        } else if (execution->worker_wait(execution->worker_context, operation, arguments[0],
                                          send ? arguments[1] : NULL, &vm->error)) {
            execution->worker_result = typed ? result_type : NULL;
            execution->worker_operation = operation;
            execution->status = VM_WAITING;
        } else {
            if (typed) vm_schema_handle_release(result_type);
            if (!vm->error) vm->error = "VM trap: worker registration failed";
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_ASYNC_FAKE_READ) {
        if (arguments[0]->kind != V_BOOL) {
            vm->error = "VM trap: fake read requires Bool";
        } else if (!execution->embedded ||
                   (execution->read_wait &&
                    execution->read_wait(execution->host_context, arguments[0], &vm->error))) {
            execution->waiting_read = true;
            execution->fake_fail = arguments[0]->as.boolean;
            execution->status = VM_WAITING;
        } else if (!vm->error) {
            execution->unsupported_service=true; vm->error = "VM trap: async service is unavailable";
        }
        return NULL;
    }
    if (entry->dispatch == BUILTIN_PROCESS_EXIT &&
        (execution->embedded || http_runtime_active(vm->http_runtime))) {
        if (arguments[0]->kind != V_NAT || !value_index(arguments[0], &execution->exit_status)) {
            vm->error = "VM trap: invalid process status";
        } else {
            execution->status = VM_EXITED;
        }
        return NULL;
    }
    if (!execution->embedded || entry->pure || builtin_is_local_state(entry)) {
        int cpu=await_result?typed_host_native(entry->name):-1;
        if (typed_host_numeric(cpu)) {
            VM numeric = numeric_resources(vm);
            Value *result = entry->call(&numeric, entry->name, arguments);
            vm->numeric_stages = numeric.filesystem_stages;
            vm->numeric_gzip = numeric.gzip_streams;
            vm->numeric_digests = numeric.digests;
            if (numeric.error) vm->error = numeric.error;
            return result;
        }
        if(await_result&&cpu>=38&&cpu<52)return cpu<46?digest_resource_checked(vm,entry->name,arguments,await_result):gzip_resource_checked(vm,entry->name,arguments,await_result);
        if(await_result&&cpu>=52&&cpu<66)return filesystem_stage_resource_checked(vm,entry->name,arguments);
        return entry->call(vm, entry->name, arguments);
    }
    if (entry->dispatch == BUILTIN_RUN_BYTECODE || entry->dispatch == BUILTIN_RUN_BYTECODE_ARGS) {
        execution->unsupported_service=true; vm->error = "VM trap: nested execution is unavailable in resumable mode";
        return NULL;
    }
    if (execution->print_wait && entry->dispatch == BUILTIN_PRINT) {
        if (execution->print_wait(execution->host_context, arguments[0], &vm->error)) {
            execution->status = VM_WAITING;
        } else if (!vm->error) {
            vm->error = "VM trap: pending print registration failed";
        }
        return NULL;
    }
    if (!execution->host_call) {
        execution->unsupported_service=true; vm->error = "VM trap: host service is unavailable in resumable mode";
        return NULL;
    }
    return execution->host_call(execution->host_context, entry->name, arguments, entry->arity,
                                &vm->error);
}

VMExecutionStatus vm_execution_advance(VMExecution *execution, size_t budget)
{
    if (execution->running) {
        return VM_BUSY;
    }
    if (execution->status == VM_WAITING && execution->http_waiting &&
        !execution->http_waiting->as.http_state->resource) {
        Value *result = http_unit_result();
        bool pushed = tcp_complete_push(execution, result);
        release(result);
        if (!pushed) {
            execution->status = VM_TRAPPED;
            vm_coverage_terminal(execution->vm->coverage, 2);
            frames_clear(execution);
        } else {
            execution->status = VM_YIELDED;
            coverage_complete_pending(execution);
        }
        release(execution->http_waiting);
        execution->http_waiting = NULL;
    }
    if (execution->status != VM_YIELDED) {
        return execution->status;
    }
    execution->running = true;
    VM *vm = execution->vm;
    VMSchemaOwner *scope = vm->program && vm->program->verified_typed ? vm->program->schema_owner : NULL;
    if (scope && !vm_schema_calls_begin(scope)) scope = NULL;
    /* One unit is one dispatched instruction, including calls and returns.
     * Frame pointers are reacquired after any push that may grow the array.
     */
    while (budget && !vm->error && execution->status == VM_YIELDED) {
        Frame *frame = &execution->frames[execution->frame_count - 1];
        Function *function = frame->function;
        if (frame->pc >= function->ins_count) {
            execution->failure_function = NULL;
            execution->failure_depth = execution->frame_count;
            vm->error = "VM trap: function did not return";
            break;
        }
        budget--;
        size_t coverage_pc = frame->pc, coverage_function = frame->coverage_function;
        size_t coverage_depth = execution->frame_count;
        bool coverage_branched = false;
        if (vm->coverage) vm_coverage_attempt(vm->coverage, coverage_function, coverage_pc);
        Instruction *instruction = &function->ins[frame->pc++];
        if (vm->failure) {
            frame->failure_pc = coverage_pc;
            frame->failure_pc_valid = true;
            execution->failure_function = function;
            execution->failure_pc = coverage_pc;
            execution->failure_depth = execution->frame_count;
        }
        Value *a = NULL, *b = NULL, *v = NULL;
        size_t index, start, end;
        switch (instruction->op) {
        case OP_CONST:
            v = execution_constant(execution, instruction);
            if (!v || !stack_push(frame, v)) {
                goto oom;
            }
            break;
        case OP_LOAD:
            v = local_get(frame, instruction->name, instruction->local_slot);
            if (!v) {
                vm->error = "VM trap: uninitialized local";
                break;
            }
            if (!stack_push(frame, retain(v))) {
                goto oom;
            }
            break;
        case OP_STORE:
            v = stack_pop(frame, vm);
            if (v && !local_put(frame, instruction->name, instruction->local_slot, v)) {
                goto oom;
            }
            break;
        case OP_POP:
            v = stack_pop(frame, vm);
            release(v);
            break;
        case OP_UNARY:
            a = stack_pop(frame, vm);
            if (!a) {
                break;
            }
            if (instruction->code == 1) {
                if (a->kind != V_BOOL) {
                    vm->error = "VM trap: ! requires Bool";
                } else {
                    v = value_bool(!a->as.boolean);
                }
            } else if (a->kind == V_DEC) {
                PnBigInt n;
                if (pn_big_copy(&n, &a->as.decimal.coefficient)) {
                    n.sign = -n.sign;
                    v = value_decimal(&n, a->as.decimal.exponent);
                    pn_big_free(&n);
                }
            } else if (a->kind == V_RAT) {
                PnBigInt n = a->as.rational.numerator;
                n.sign = -n.sign;
                v = value_rat(&n, &a->as.rational.denominator, &vm->error);
            } else if (a->kind == V_NAT || a->kind == V_INT) {
                PnBigInt n;
                if (pn_big_copy(&n, &a->as.integer)) {
                    n.sign = -n.sign;
                    v = value_big(V_INT, &n);
                    pn_big_free(&n);
                }
            } else {
                vm->error = "VM trap: unary - requires numeric value";
            }
            release(a);
            if ((!v && !vm->error) || (v && !stack_push(frame, v))) {
                goto oom;
            }
            break;
        case OP_BINARY:
            b = stack_pop(frame, vm);
            a = stack_pop(frame, vm);
            if (!a || !b) {
                release(a);
                release(b);
                break;
            }
            v = binary_value_classified(instruction->code, a, b, &vm->error, &vm->fault_kind);
            release(a);
            release(b);
            if ((!v && !vm->error) || (v && !stack_push(frame, v))) {
                goto oom;
            }
            break;
        case OP_MAKE_RANGE:
            b = stack_pop(frame, vm);
            a = stack_pop(frame, vm);
            if (!a || !b) {
                release(a);
                release(b);
                break;
            }
            if (a->kind != V_NAT || b->kind != V_NAT) {
                vm->error = "VM trap: range bounds require Nat";
                release(a);
                release(b);
                break;
            }
            v = value_new(V_RANGE);
            if (!v || !pn_big_copy(&v->as.range.start, &a->as.integer) ||
                !pn_big_copy(&v->as.range.end, &b->as.integer)) {
                release(a);
                release(b);
                release(v);
                goto oom;
            }
            release(a);
            release(b);
            if (!stack_push(frame, v)) {
                goto oom;
            }
            break;
        case OP_MAKE_ARRAY: {
            if (!instruction->count) {
                /* Keep a distinct value for snapshot accounting, with no slots. */
                v = value_new(V_ARRAY);
                if (!v || !stack_push(frame, v)) {
                    goto oom;
                }
                break;
            }
            Value **items = calloc(instruction->count, sizeof(Value *));
            if (!items) {
                goto oom;
            }
            for (size_t i = instruction->count; i-- > 0;) {
                items[i] = stack_pop(frame, vm);
                if(vm->program->verified_typed&&items[i]&&items[i]->kind==V_VOID)vm->error="VM trap: Void is not an array element";
            }
            if (vm->error) {
                for (size_t i = 0; i < instruction->count; i++) {
                    release(items[i]);
                }
                free(items);
                break;
            }
            v = value_sequence(V_ARRAY, items, instruction->count);
            for (size_t i = 0; i < instruction->count; i++) {
                release(items[i]);
            }
            free(items);
            if (!v || !stack_push(frame, v)) {
                goto oom;
            }
            break;
        }
        case OP_INDEX_GET:
            b = stack_pop(frame, vm);
            a = stack_pop(frame, vm);
            if (!a || !b) {
                release(a);
                release(b);
                break;
            }
            if (!value_index(b, &index)) {
                vm->error = "VM trap: invalid index";
                if (b->kind == V_NAT) {
                    vm->fault_kind = VM_FAULT_REQUEST;
                }
            } else if (a->kind == V_ARRAY) {
                if (index >= a->as.sequence.count) {
                    vm->error = "VM trap: index is out of bounds";
                    vm->fault_kind = VM_FAULT_REQUEST;
                } else {
                    v = retain(a->as.sequence.items[index]);
                }
            } else if (a->kind == V_BYTES) {
                if (index >= a->as.bytes.length) {
                    vm->error = "VM trap: index is out of bounds";
                    vm->fault_kind = VM_FAULT_REQUEST;
                } else {
                    v = value_size(a->as.bytes.data[index]);
                }
            } else if (a->kind == V_STR) {
                if (!utf8_offset(a, index, &start, &end)) {
                    vm->error = "VM trap: index is out of bounds";
                    vm->fault_kind = VM_FAULT_REQUEST;
                } else {
                    v = value_data(V_STR, a->as.bytes.data + start, end - start);
                }
            } else {
                vm->error = "VM trap: value is not indexable";
            }
            release(a);
            release(b);
            if ((!v && !vm->error) || (v && !stack_push(frame, v))) {
                goto oom;
            }
            break;
        case OP_INTERPOLATE: {
            size_t count = instruction->count ? instruction->count - 1 : 0;
            Value **values = calloc(count, sizeof(Value *));
            if (count && !values) {
                goto oom;
            }
            for (size_t i = count; i-- > 0;) {
                values[i] = stack_pop(frame, vm);
            }
            Buffer out = {0};
            bool rendered = true;
            for (size_t i = 0; i < instruction->count && !vm->error; i++) {
                if (!buffer_text(&out, instruction->items[i])) {
                    rendered = false;
                    break;
                }
                if (i < count && !render(&out, values[i], false)) {
                    rendered = false;
                    break;
                }
            }
            for (size_t i = 0; i < count; i++) {
                release(values[i]);
            }
            free(values);
            if (!rendered) {
                free(out.data);
                goto oom;
            }
            v = value_data(V_STR, (uint8_t *)(out.data ? out.data : ""), out.length);
            free(out.data);
            if (!v || !stack_push(frame, v)) {
                goto oom;
            }
            break;
        }
        case OP_ITER_INIT:
            a = stack_pop(frame, vm);
            if (!a) {
                break;
            }
            v = value_new(V_ITER);
            if (!v) {
                release(a);
                goto oom;
            }
            v->as.iterator.iterable = a;
            pn_big_init(&v->as.iterator.cursor);
            if (a->kind == V_RANGE && !pn_big_copy(&v->as.iterator.cursor, &a->as.range.start)) {
                release(v);
                goto oom;
            }
            if (!local_put(frame, instruction->name, instruction->local_slot, v)) {
                goto oom;
            }
            break;
        case OP_ITER_NEXT:
            v = local_get(frame, instruction->name, instruction->local_slot);
            if (!v || v->kind != V_ITER) {
                vm->error = "VM trap: invalid iterator";
                break;
            }
            a = v->as.iterator.iterable;
            if (a->kind == V_RANGE) {
                if (pn_big_compare(&v->as.iterator.cursor, &a->as.range.end) >= 0) {
                    coverage_branched = true;
                    frame->pc = instruction->target;
                    break;
                }
                b = value_big(V_NAT, &v->as.iterator.cursor);
                if (!pn_big_add_small(&v->as.iterator.cursor, 1)) {
                    release(b);
                    goto oom;
                }
            } else if (a->kind == V_ARRAY) {
                if (v->as.iterator.index >= a->as.sequence.count) {
                    coverage_branched = true;
                    frame->pc = instruction->target;
                    break;
                }
                b = retain(a->as.sequence.items[v->as.iterator.index++]);
            } else if (a->kind == V_BYTES) {
                if (v->as.iterator.index >= a->as.bytes.length) {
                    coverage_branched = true;
                    frame->pc = instruction->target;
                    break;
                }
                b = value_size(a->as.bytes.data[v->as.iterator.index++]);
            } else {
                vm->error = "VM trap: value is not iterable";
                break;
            }
            if (!b || !local_put(frame, instruction->name2, instruction->local_slot2, b)) {
                goto oom;
            }
            break;
        case OP_TYPED_CONVERT: {
            if (!frame->schema_call || !vm->program->verified_typed || instruction->count > UINT32_MAX) {
                vm->error = "VM trap: invalid typed conversion"; break;
            }
            a = stack_pop(frame, vm);
            if (!a) break;
            VMSchemaHandle *source = NULL, *target = NULL;
            VMSchemaStatus status = vm_schema_call_resolve(frame->schema_call, instruction->target, &source);
            if (status == SCHEMA_OK) status = vm_schema_call_resolve(frame->schema_call, (uint32_t)instruction->count, &target);
            if (status == SCHEMA_OK) status = vm_schema_convert(source, target, a, &v);
            vm_schema_handle_release(source); vm_schema_handle_release(target); release(a);
            if (status != SCHEMA_OK) {
                vm->error = status == SCHEMA_NO_MEMORY ? "native VM out of memory" : "VM trap: invalid typed conversion";
                break;
            }
            if (!v || !stack_push(frame, v)) goto oom;
            break;
        }
        case OP_TYPED_VARIANT:
        case OP_TYPED_RECORD:
        case OP_MAKE_VARIANT:
        case OP_MAKE_RECORD: {
            Value *inline_values[INLINE_CONSTRUCTOR_VALUES];
            Value **values = instruction->count <= INLINE_CONSTRUCTOR_VALUES ? inline_values :
                calloc(instruction->count, sizeof(Value *));
            if (instruction->count && !values) {
                goto oom;
            }
            for (size_t i = instruction->count; i-- > 0;) {
                values[i] = stack_pop(frame, vm);
            }
            if (instruction->op == OP_TYPED_RECORD || instruction->op == OP_TYPED_VARIANT) {
                VMSchemaHandle *type = NULL;
                VMSchemaStatus status = frame->schema_call ? vm_schema_call_resolve(frame->schema_call,
                    instruction->target, &type) : SCHEMA_INVALID;
                if (status == SCHEMA_OK && !vm->error)
                    status = instruction->op == OP_TYPED_VARIANT ?
                        vm_schema_variant_create(type, instruction->arity, values, instruction->count, &v) :
                        vm_schema_record_create(type, values, instruction->count, &v);
                vm_schema_handle_release(type);
                if (status != SCHEMA_OK) vm->error = status == SCHEMA_NO_MEMORY ?
                    "native VM out of memory" : (instruction->op == OP_TYPED_VARIANT ?
                    "VM trap: invalid typed variant construction" : "VM trap: invalid typed record construction");
            } else if (instruction->op == OP_MAKE_VARIANT) {
                v = named_value(V_VARIANT, instruction->name2, NULL, values, instruction->count);
            } else {
                v = named_value(V_RECORD, instruction->name, instruction->items, values, instruction->count);
            }
            for (size_t i = 0; i < instruction->count; i++) {
                release(values[i]);
            }
            if (values != inline_values) {
                free(values);
            }
            /* Legacy variants retain their construction/push failure precedence after underflow. */
            if (vm->error && instruction->op != OP_MAKE_VARIANT) {
                release(v);
                break;
            }
            if (!v || !stack_push(frame, v)) {
                goto oom;
            }
            break;
        }
        case OP_FIELD_GET:
            a = stack_pop(frame, vm);
            if (!a) {
                break;
            }
            if (a->kind != V_RECORD || (frame->schema_call && !value_schema(a))) {
                vm->error = "VM trap: field access requires a record";
            } else {
                for (size_t i = 0; i < a->as.named.count; i++) {
                    if (!strcmp(a->as.named.names[i], instruction->name)) {
                        v = retain(a->as.named.values[i]);
                        break;
                    }
                }
            }
            if (!v && !vm->error) {
                vm->error = "VM trap: record has no field";
            }
            release(a);
            if ((!v && !vm->error) || (v && !stack_push(frame, v))) {
                goto oom;
            }
            break;
        case OP_TYPED_MATCH:
        case OP_MATCH_VARIANT:
            a = stack_pop(frame, vm);
            if (!a) {
                break;
            }
            if (instruction->op == OP_TYPED_MATCH) {
                bool matches = false;
                VMSchemaStatus status = instruction->count <= UINT32_MAX ?
                    vm_schema_call_variant_match(frame->schema_call, (uint32_t)instruction->count,
                                                 instruction->arity, a, &matches) : SCHEMA_INVALID;
                if (status != SCHEMA_OK) vm->error = status == SCHEMA_NO_MEMORY ?
                    "native VM out of memory" : "VM trap: invalid typed variant match";
                else if (!matches) { coverage_branched = true; frame->pc = instruction->target; }
                else {
                    for (size_t i = 0; i < a->as.named.count; i++) {
                        if (!stack_push(frame, retain(a->as.named.values[i]))) { release(a); goto oom; }
                    }
                }
            } else if (a->kind != V_VARIANT) {
                vm->error = "VM trap: match subject is not an enum";
            } else if (strcmp(a->as.named.name, instruction->name)) {
                coverage_branched = true;
                frame->pc = instruction->target;
            } else {
                for (size_t i = 0; i < a->as.named.count; i++) {
                    if (!stack_push(frame, retain(a->as.named.values[i]))) {
                        release(a);
                        goto oom;
                    }
                }
            }
            release(a);
            break;
        case OP_MATCH_FAIL:
            vm->error = "VM trap: enum match was not exhaustive";
            break;
        case OP_TYPED_CLOSURE: {
            if (!frame->schema_call || !vm->program->verified_typed ||
                instruction->arity > VM_SCHEMA_MAX_ARITY || instruction->count > VM_SCHEMA_MAX_ARITY ||
                (instruction->count && !instruction->type_arguments)) {
                vm->error = "VM trap: invalid typed closure environment";
                break;
            }
            Value *captures[VM_SCHEMA_MAX_ARITY] = {0};
            VMSchemaHandle *generics[VM_SCHEMA_MAX_ARITY] = {0}, *type = NULL;
            VMSchemaCall *call = NULL;
            for (size_t i = instruction->arity; i-- > 0;) captures[i] = stack_pop(frame, vm);
            Function *target = instruction->name && !builtin(instruction->name)
                ? program_function(vm->program, instruction->name) : NULL;
            VMSchemaStatus status = !vm->error && target ? SCHEMA_OK : SCHEMA_INVALID;
            for (size_t i = 0; status == SCHEMA_OK && i < instruction->count; i++)
                status = vm_schema_call_resolve(frame->schema_call, instruction->type_arguments[i], &generics[i]);
            if (status == SCHEMA_OK)
                status = vm_schema_call_create(vm->program->schema_owner, (uint32_t)(target - vm->program->functions),
                                               generics, instruction->count, &call);
            if (status == SCHEMA_OK) status = vm_schema_call_resolve(frame->schema_call, instruction->target, &type);
            if (status == SCHEMA_OK)
                status = vm_schema_closure_create(type, call, target->name, captures, instruction->arity, &v);
            vm_schema_handle_release(type); vm_schema_call_release(call);
            for (size_t i = 0; i < VM_SCHEMA_MAX_ARITY; i++) {
                vm_schema_handle_release(generics[i]); release(captures[i]);
            }
            if (status != SCHEMA_OK) vm->error = status == SCHEMA_NO_MEMORY
                ? "native VM out of memory" : "VM trap: invalid typed closure";
            else if (!stack_push(frame, v)) goto oom;
            break;
        }
        case OP_TYPED_FUNCTION: {
            Function *target = instruction->name && !builtin(instruction->name)
                ? program_function(vm->program, instruction->name) : NULL;
            VMSchemaHandle *type = NULL;
            VMSchemaStatus status = frame->schema_call && vm->program->verified_typed && target &&
                vm_schema_callable_expression(vm->program->schema_owner, instruction->target,
                    (uint32_t)(target - vm->program->functions))
                ? vm_schema_call_resolve(frame->schema_call, instruction->target, &type) : SCHEMA_INVALID;
            if (status == SCHEMA_OK)
                status = vm_schema_callable_create(type, (uint32_t)(target - vm->program->functions), target->name, &v);
            vm_schema_handle_release(type);
            if (status != SCHEMA_OK) vm->error = status == SCHEMA_NO_MEMORY
                ? "native VM out of memory" : "VM trap: invalid typed function reference";
            else if (!stack_push(frame, v)) goto oom;
            break;
        }
        case OP_SCOPED_CALL: {
            if(execution->embedded && !execution->worker_wait) {
                execution->unsupported_service=true;
                vm->error="VM trap: scoped workers require an invocation owner";
                break;
            }
            VMScopedRequest request={.operation=(VMScopedOperation)typed_scoped_native(instruction->name),.count=instruction->count};
            VMSchemaStatus status=SCHEMA_OK;
            for(size_t i=request.count;i-->0;) request.arguments[i]=stack_pop(frame,vm);
            if(vm->error || execution->scoped_pending) status=SCHEMA_INVALID;
            for(size_t i=0;status==SCHEMA_OK && i<request.count;i++) {
                status=vm_schema_call_resolve(frame->schema_call,instruction->type_arguments[i],&request.types[i]);
                bool matches=false;
                if(status==SCHEMA_OK) status=vm_schema_runtime_check(request.types[i],request.arguments[i],&matches);
                if(status==SCHEMA_OK && !matches) status=SCHEMA_INVALID;
            }
            if(status==SCHEMA_OK) status=vm_schema_call_resolve(frame->schema_call,instruction->target,&request.result);
            if(status==SCHEMA_OK && !typed_scoped_contract(request.operation,request.types,request.count,request.result)) status=SCHEMA_INVALID;
            if(status!=SCHEMA_OK) {
                vm_scoped_request_clear(&request);
                vm->error=status==SCHEMA_NO_MEMORY?"native VM out of memory":"VM trap: invalid scoped operation contract";
            } else {
                execution->scoped_request=request; execution->scoped_pending=true; execution->status=VM_WAITING;
            }
            break;
        }
        case OP_TYPED_STATE_CREATE:
        case OP_TYPED_HOST_CALL:
        case OP_TYPED_HTTP_CALL:
        case OP_TYPED_TCP_AWAIT:
        case OP_TYPED_NATIVE_AWAIT:
        case OP_AWAIT_CALL:
        case OP_TYPED_AWAIT_CALL:
        case OP_TYPED_CALL:
        case OP_CALL: {
            if ((instruction->op == OP_TYPED_CALL || instruction->op == OP_TYPED_AWAIT_CALL ||
                 instruction->op == OP_TYPED_NATIVE_AWAIT || instruction->op == OP_TYPED_TCP_AWAIT || instruction->op == OP_TYPED_HOST_CALL || instruction->op == OP_TYPED_HTTP_CALL || instruction->op == OP_TYPED_STATE_CREATE) &&
                (!frame->schema_call || !vm->program || !vm->program->verified_typed ||
                 !program_typed_version(vm->program->typed_version))) {
                vm->error = "VM trap: invalid typed call environment";
                break;
            }
            bool called_function = false;
            /* Every used slot is filled below before invocation or cleanup.
             * Callees retain values needed after this temporary array is released. */
            Value *inline_args[INLINE_CALL_ARGUMENTS];
            Value **args = instruction->arity <= INLINE_CALL_ARGUMENTS ? inline_args
                                                  : calloc(instruction->arity, sizeof(Value *));
            if (instruction->arity && !args) {
                goto oom;
            }
            for (size_t i = instruction->arity; i-- > 0;) {
                args[i] = stack_pop(frame, vm);
            }
            if (vm->error) {
                for (size_t i = 0; i < instruction->arity; i++) {
                    release(args[i]);
                }
                if (args != inline_args) free(args);
                break;
            }
            const Builtin *built = vm->program->resolved_calls
                ? instruction->resolved_builtin : builtin(instruction->op == OP_TYPED_TCP_AWAIT ? typed_tcp_backend(instruction->name) : instruction->op == OP_TYPED_HTTP_CALL ? typed_http_backend(instruction->name) : instruction->name);
            Function *called = vm->program->resolved_calls
                ? instruction->resolved_function
                : (built ? NULL : program_function(vm->program, instruction->name));
            bool indexed_call = !built && vm->program->resolved_calls && vm->program->verified_typed &&
                (instruction->op == OP_CALL || instruction->op == OP_AWAIT_CALL ||
                 instruction->op == OP_TYPED_CALL || instruction->op == OP_TYPED_AWAIT_CALL);
            Value *temporary_result = NULL;
            VMConsoleRead *synchronous_input = NULL;
            Value *cpu_resource = NULL;
            /* Check the cached member before reading its signature or effects. */
            if (indexed_call && (!vm->program->functions || instruction->target >= vm->program->count ||
                &vm->program->functions[instruction->target] != called)) {
                vm->error = "VM trap: invalid typed call environment";
            } else if ((instruction->op == OP_TYPED_HOST_CALL && (!built || typed_host_native(instruction->name) < 0)) ||
                (instruction->op == OP_TYPED_HTTP_CALL && (!built || typed_http_native(instruction->name) < 0)) ||
                (instruction->op == OP_TYPED_TCP_AWAIT && (!built || typed_tcp_native(instruction->name) < 0)) ||
                (instruction->op == OP_TYPED_STATE_CREATE && (!built || !typed_state_creator(instruction->name))) ||
                (instruction->op == OP_TYPED_NATIVE_AWAIT && (!built || !typed_worker_native(instruction->name))) ||
                ((instruction->op == OP_TYPED_CALL || instruction->op == OP_TYPED_AWAIT_CALL) && built) || (!built && !called) ||
                instruction->arity != (built ? built->arity : called->param_count) ||
                !verify_call_edge(function, called, built && built->pure,
                                  builtin_is_async(built), builtin_is_local_state(built),
                                  (instruction->op == OP_AWAIT_CALL || instruction->op == OP_TYPED_AWAIT_CALL ||
                                   instruction->op == OP_TYPED_NATIVE_AWAIT || instruction->op == OP_TYPED_TCP_AWAIT ||
                                   ((instruction->op == OP_TYPED_STATE_CREATE || instruction->op == OP_TYPED_HTTP_CALL || instruction->op == OP_TYPED_HOST_CALL) && builtin_is_async(built))))) {
                vm->error = "VM trap: invalid async call effect or signature";
            } else if (built) {
                VMSchemaHandle *await_result = NULL;
                VMSchemaStatus result_status = instruction->op == OP_TYPED_NATIVE_AWAIT || instruction->op == OP_TYPED_TCP_AWAIT || instruction->op == OP_TYPED_HOST_CALL || instruction->op == OP_TYPED_HTTP_CALL || instruction->op == OP_TYPED_STATE_CREATE
                    ? vm_schema_call_resolve(frame->schema_call, instruction->target, &await_result) : SCHEMA_OK;
                if (result_status == SCHEMA_OK && (instruction->op == OP_TYPED_TCP_AWAIT || instruction->op == OP_TYPED_HTTP_CALL || instruction->op == OP_TYPED_HOST_CALL)) {
                    VMSchemaHandle *types[VM_SCHEMA_MAX_ARITY] = {0};
                    if (instruction->count != instruction->arity || (instruction->count && !instruction->type_arguments) || execution->tcp_result)
                        result_status = SCHEMA_INVALID;
                    for (size_t i = 0; result_status == SCHEMA_OK && i < instruction->arity; i++)
                        result_status = vm_schema_call_resolve(frame->schema_call, instruction->type_arguments[i], &types[i]);
                    if (result_status == SCHEMA_OK && !(instruction->op == OP_TYPED_HOST_CALL
                        ? typed_host_contract(typed_host_native(instruction->name), types, instruction->arity, await_result)
                        : instruction->op == OP_TYPED_HTTP_CALL
                        ? typed_http_contract(typed_http_native(instruction->name), types, instruction->arity, await_result)
                        : typed_tcp_contract(typed_tcp_native(instruction->name), types, instruction->arity, await_result))) result_status = SCHEMA_INVALID;
                    size_t work = 0;
                    for (size_t i = 0; result_status == SCHEMA_OK && i < instruction->arity; i++) {
                        bool matches = false;
                        result_status = vm_schema_runtime_check_work(types[i], args[i], &matches, &work);
                        if (result_status == SCHEMA_OK && !matches) result_status = SCHEMA_INVALID;
                    }
                    if (result_status == SCHEMA_OK) {
                        if (!vm_schema_handle_retain(await_result)) result_status = SCHEMA_LIMIT;
                        else {
                            execution->tcp_result = await_result;
                            execution->host_result_operation = instruction->op == OP_TYPED_HOST_CALL ? typed_host_native(instruction->name) + 1 : 0;
                            execution->http_result_operation = instruction->op == OP_TYPED_HTTP_CALL ? typed_http_native(instruction->name) + 1 : 0;
                        }
                    }
                    for (size_t i = 0; i < VM_SCHEMA_MAX_ARITY; i++) vm_schema_handle_release(types[i]);
                }
                if(result_status==SCHEMA_OK && instruction->op==OP_TYPED_HOST_CALL &&
                   typed_host_filesystem(typed_host_native(instruction->name)) &&
                   (!execution->embedded || execution->filesystem_enabled) && !execution_io_prepare(execution)) result_status=SCHEMA_NO_MEMORY;
                if (result_status == SCHEMA_OK && instruction->op == OP_TYPED_HOST_CALL && typed_host_filesystem(typed_host_native(instruction->name)) && execution->embedded && !execution->filesystem_enabled) {
                    execution->unsupported_service=true; vm->error = "VM trap: filesystem service is unavailable in this execution";
                } else if (result_status == SCHEMA_OK && instruction->op == OP_TYPED_HOST_CALL &&
                           typed_host_native(instruction->name) == 30 && !execution->embedded) {
                    /* Legacy input accepts before returning. Typed input retains
                     * the read until checked reconstruction and stack publication. */
                    synchronous_input = console_read_start(vm, args[0]);
                    if (synchronous_input) { console_read_wait(synchronous_input); v = console_read_result(synchronous_input); }
                    if (!v && !vm->error) vm->error = "native VM out of memory";
                } else if (result_status == SCHEMA_OK)
                    v = execution_builtin(execution, built, args, &called_function, await_result);
                else vm->error = result_status == SCHEMA_NO_MEMORY
                    ? "native VM out of memory" : "VM trap: invalid typed native await result";
                if(v&&instruction->op==OP_TYPED_HOST_CALL&&v->kind==V_VARIANT&&v->as.named.count==1&&!strcmp(v->as.named.name,"Ok")) {
                    int cpu=typed_host_native(instruction->name);
                    if(cpu==38||cpu==39||cpu==46||cpu==47||cpu==52)cpu_resource=retain(v->as.named.values[0]);
                    else if(cpu==40||cpu==41||cpu==48||cpu==49)cpu_resource=retain(args[0]);
                }
                if (v && instruction->op == OP_TYPED_HOST_CALL &&
                    (typed_host_native(instruction->name) == 26 || typed_host_native(instruction->name) == 28)) temporary_result = retain(v);
                if ((instruction->op == OP_TYPED_TCP_AWAIT || instruction->op == OP_TYPED_HTTP_CALL || instruction->op == OP_TYPED_HOST_CALL) && execution->status != VM_WAITING) {
                    if (v && !vm->error) {
                        Value *checked = NULL;
                        VMSchemaStatus status = execution->host_result_operation
                            ? (execution->host_result_operation==53?filesystem_stage_result(vm,execution->tcp_result,v,&checked):typed_host_result(execution->tcp_result, v, &checked)) : execution->http_result_operation
                            ? typed_http_result(execution->http_result_operation - 1, execution->tcp_result, v, &checked)
                            : typed_tcp_result(execution->tcp_result, v, &checked);
                        release(v); v = checked;
                        if (status != SCHEMA_OK) vm->error = status == SCHEMA_NO_MEMORY
                            ? "native VM out of memory" : "VM trap: invalid typed native result";
                    }
                    vm_schema_handle_release(execution->tcp_result);
                    execution->tcp_result = NULL;
                    execution->http_result_operation = 0;
                    execution->host_result_operation = 0;
                }
                if (await_result) vm_schema_handle_release(await_result);
                int native_result = vm->program->verified_typed ? typed_native_result_id(instruction->name) : -1;
                if (v && !vm->error && native_result >= 0) {
                    Value *typed = NULL;
                    VMSchemaStatus status = typed_native_result(vm->program->schema_owner, native_result,
                                                               instruction->target, v, &typed);
                    release(v); v = typed;
                    if (status != SCHEMA_OK) vm->error = status == SCHEMA_NO_MEMORY ?
                        "native VM out of memory" : "VM trap: invalid typed native result";
                }
            } else if (instruction->op == OP_TYPED_CALL || instruction->op == OP_TYPED_AWAIT_CALL) {
                VMSchemaHandle *types[VM_SCHEMA_MAX_ARITY];
                /* Resolution publishes only on success; cleanup owns this prefix. */
                size_t resolved = 0;
                VMSchemaStatus status = frame->schema_call && instruction->count <= VM_SCHEMA_MAX_ARITY &&
                    (!instruction->count || instruction->type_arguments) ? SCHEMA_OK : SCHEMA_INVALID;
                while (status == SCHEMA_OK && resolved < instruction->count) {
                    status = vm_schema_call_resolve(frame->schema_call,
                        instruction->type_arguments[resolved], &types[resolved]);
                    if (status == SCHEMA_OK) resolved++;
                }
                if (status == SCHEMA_OK) {
                    if (indexed_call)
                        frame_push_typed_indexed(execution, called, args, types, instruction->count, instruction->target);
                    else frame_push_typed(execution, called, args, types, instruction->count);
                }
                else vm->error = status == SCHEMA_NO_MEMORY ? "native VM out of memory" : "VM trap: invalid typed call environment";
                for (size_t i = 0; i < resolved; i++) vm_schema_handle_release(types[i]);
            } else {
                if (indexed_call) frame_push_typed_indexed(execution, called, args, NULL, 0, instruction->target);
                else frame_push(execution, called, args);
            }
            for (size_t i = 0; i < instruction->arity; i++) {
                release(args[i]);
            }
            if (args != inline_args) free(args);
            if (built && !called_function && execution->status == VM_YIELDED &&
                ((!v && !vm->error) || (v && !stack_push(frame, v)))) {
                host_temporary_discard(instruction->name, temporary_result);
                release(temporary_result);
                console_read_destroy(synchronous_input);
                digest_invalidate(vm,cpu_resource);gzip_invalidate(vm,cpu_resource);filesystem_stage_discard_created(vm,cpu_resource);release(cpu_resource);
                goto oom;
            }
            if(vm->error){digest_invalidate(vm,cpu_resource);gzip_invalidate(vm,cpu_resource);filesystem_stage_discard_created(vm,cpu_resource);}
            if (cpu_resource) release(cpu_resource);
            if (synchronous_input) {
                if (!vm->error) console_read_accept(synchronous_input);
                console_read_destroy(synchronous_input);
            }
            if (vm->error) host_temporary_discard(instruction->name, temporary_result);
            if (temporary_result) release(temporary_result);
            break;
        }
        case OP_JUMP_FALSE:
            a = stack_pop(frame, vm);
            if (!a) {
                break;
            }
            if (a->kind != V_BOOL) {
                vm->error = "VM trap: conditional requires Bool";
            } else if (!a->as.boolean) {
                coverage_branched = true;
                frame->pc = instruction->target;
            }
            release(a);
            break;
        case OP_JUMP:
            frame->pc = instruction->target;
            break;
        case OP_RETURN:
            v = stack_pop(frame, vm);
            if (!v) {
                break;
            }
            if (frame->schema_call) {
                bool matches = false;
                if (vm_schema_runtime_check(vm_schema_call_result(frame->schema_call), v, &matches) != SCHEMA_OK || !matches) {
                    release(v);
                    vm->error = "VM trap: typed return mismatch";
                    break;
                }
            }
            if (function->is_async && !strcmp(function->name, "main") && v->kind != V_UNIT) {
                release(v);
                vm->error = "VM trap: async main must return Unit";
                break;
            }
#ifdef PANACK_VM_TEST_OBSERVER
            VM_TEST_FRAME_RETURN(frame, function);
#endif
            frame_free(frame, execution);
            execution->frame_count--;
            if (execution->state_reservation.cell &&
                execution->frame_count == execution->state_return_depth) {
                StateStatus status = state_commit(&execution->state_reservation, v);
                execution->state_return_depth = 0;
                if (status != STATE_OK) {
                    release(v);
                    state_error(vm, status);
                    break;
                }
            }
            if (!execution->frame_count) {
                execution->result = v;
                execution->status = VM_COMPLETED;
            } else if (!stack_push(&execution->frames[execution->frame_count - 1], v)) {
                goto oom;
            }
            coverage_complete_pending(execution);
            break;
        case OP_AWAIT_VALUE:
        case OP_CALL_VALUE: {
            bool called_function = false;
            Value *inline_args[INLINE_CALL_ARGUMENTS];
            Value **args = instruction->arity <= INLINE_CALL_ARGUMENTS ? inline_args
                                                  : calloc(instruction->arity, sizeof(Value *));
            if (instruction->arity && !args) {
                goto oom;
            }
            for (size_t i = instruction->arity; i-- > 0;) {
                args[i] = stack_pop(frame, vm);
            }
            Value *callable = stack_pop(frame, vm);
            if (vm->error) {
                for (size_t i = 0; i < instruction->arity; i++) {
                    release(args[i]);
                }
                if (args != inline_args) free(args);
                release(callable);
                break;
            }
            if (program_typed_version(vm->program->typed_version)) {
                VMCallable resolved = vm_resolve_callable(vm, callable, instruction->arity);
                if (!resolved.function) vm->error = "VM trap: invalid typed callable";
                else {
                    uint32_t effect = vm_schema_handle_target(value_schema(callable));
                    Function declared = {.pure = effect == SCHEMA_PURE, .is_async = effect == SCHEMA_ASYNC};
                    if (!verify_call_edge(function, &declared, false, false, false,
                                          instruction->op == OP_AWAIT_VALUE))
                        vm->error = "VM trap: invalid typed callable effect";
                    else {
                        called_function = true;
                        frame_push_captured(execution, resolved.function, args, callable->as.named.values,
                                            callable->as.named.count, callable->as.named.schema_call);
                    }
                }
            } else if (callable && callable->kind == V_CLOSURE) {
                Function *called = program_function(vm->program, callable->as.named.name);
                size_t captures = callable->as.named.count;
                if (!called || builtin(callable->as.named.name)) {
                    vm->error = "VM trap: closure target was not found";
                } else if (captures > called->param_count ||
                           instruction->arity != called->param_count - captures) {
                    vm->error = "VM trap: indirect call arity mismatch";
                } else if (!verify_call_edge(function, called, false, false, false,
                                             instruction->op == OP_AWAIT_VALUE)) {
                    vm->error = function->pure
                        ? "VM trap: pure function invokes impure callable"
                        : "VM trap: invalid async callable effect";
                } else {
                    called_function = true;
                    frame_push_captured(execution, called, args, callable->as.named.values, captures, NULL);
                }
            } else if (!callable || callable->kind != V_STR) {
                vm->error = "VM trap: indirect call requires a callable";
            } else {
                char *callee = malloc(callable->as.bytes.length + 1);
                if (!callee) {
                    for (size_t i = 0; i < instruction->arity; i++) {
                        release(args[i]);
                    }
                    if (args != inline_args) free(args);
                    release(callable);
                    goto oom;
                }
                memcpy(callee, callable->as.bytes.data, callable->as.bytes.length);
                callee[callable->as.bytes.length] = 0;
                const Builtin *built = builtin(callee);
                Function *called = program_function(vm->program, callee);
                if (!built && !called) {
                    vm->error = "VM trap: indirect call target was not found";
                } else if (instruction->arity != (built ? built->arity : called->param_count)) {
                    vm->error = "VM trap: indirect call arity mismatch";
                } else if (memchr(callable->as.bytes.data, 0, callable->as.bytes.length) ||
                           !verify_call_edge(function, built ? NULL : called, built && built->pure,
                                             builtin_is_async(built), builtin_is_local_state(built),
                                             instruction->op == OP_AWAIT_VALUE)) {
                    vm->error = function->pure
                        ? "VM trap: pure function invokes impure callable"
                        : "VM trap: invalid async callable effect";
                } else {
                    if (built) {
                        v = execution_builtin(execution, built, args, &called_function, NULL);
                    } else {
                        called_function = true;
                        frame_push(execution, called, args);
                    }
                }
                free(callee);
            }
            for (size_t i = 0; i < instruction->arity; i++) {
                release(args[i]);
            }
            if (args != inline_args) free(args);
            release(callable);
            if (!called_function && execution->status == VM_YIELDED &&
                ((!v && !vm->error) || (v && !stack_push(frame, v)))) {
                goto oom;
            }
            break;
        }
        default:
            vm->error = "VM trap: unknown instruction";
            break;
        }
        if (vm->coverage && !vm->error && execution->status != VM_EXITED) {
            if (execution->frame_count > coverage_depth || execution->status == VM_WAITING) {
                Frame *caller = &execution->frames[coverage_depth - 1];
                caller->coverage_pending = true;
                caller->coverage_pending_pc = coverage_pc;
            } else {
                vm_coverage_finish(vm->coverage, coverage_function, coverage_pc, coverage_branched);
            }
        }

        if (execution->yield_requested) { execution->yield_requested = false; break; }
    }
    if (vm->error) {
        execution->status = VM_TRAPPED;
    }
    if (execution->status != VM_YIELDED && execution->status != VM_WAITING) {
        vm_coverage_terminal(vm->coverage, execution->status == VM_COMPLETED ? 1 :
                             execution->status == VM_TRAPPED ? 2 : 3);
        frames_clear(execution);
    }
    discard_spare_slots(execution);
    if (scope) vm_schema_calls_end(scope);
    execution->running = false;
    return execution->status;
oom:
    vm->error = "native VM out of memory";
    execution->status = VM_TRAPPED;
    vm_coverage_terminal(vm->coverage, 2);
    frames_clear(execution);
    discard_spare_slots(execution);
    if (scope) vm_schema_calls_end(scope);
    execution->running = false;
    return VM_TRAPPED;
}

static VMExecution *execution_create_captured(VM *vm, Function *function, Value *closure, Value **arguments,
                                VMHostCall host_call, void *host_context, const char **error,
                                VMSchemaHandle *const *types, size_t type_count)
{
    *error = NULL;
    if (vm->execution) {
        *error = "VM invocation is already active";
        return NULL;
    }
    if (vm->failure) *vm->failure = (VMFailure){0};
    VMExecution *execution = calloc(1, sizeof(VMExecution));
    if (!execution) {
        *error = "native VM out of memory";
        if (vm->failure) vm->failure->captured = true;
        return NULL;
    }
    *execution = (VMExecution){.vm = vm, .embedded = true, .status = VM_YIELDED,
                               .host_call = host_call, .host_context = host_context};
    vm->error = NULL;
    vm->fault_kind = VM_FAULT_FATAL;
    vm->execution = execution;
    vm_coverage_start(vm->coverage, vm->program);
    if (!(closure ? frame_push_captured(execution, function, arguments, closure->as.named.values,
                                       closure->as.named.count, closure->as.named.schema_call)
                  : frame_push_typed(execution, function, arguments, types, type_count))) {
        *error = vm->error;
        vm_coverage_terminal(vm->coverage, 2);
        vm_execution_destroy(execution);
        return NULL;
    }
    return execution;
}

VMExecution *vm_execution_create_pending(VM *vm, Function *function, Value **arguments,
                                         VMServiceWait wait, void *context, const char **error)
{
    VMExecution *execution = vm_execution_create(vm, function, arguments, NULL, context, error);
    if (execution) {
        execution->print_wait = wait;
    }
    return execution;
}

VMExecution *vm_execution_create_typed_pending(VM *vm, Function *function, Value **arguments,
    VMSchemaHandle *const *types, size_t type_count, VMServiceWait wait, void *context, const char **error)
{
    *error = "invalid typed worker entry";
    if (!vm || !vm->program || !vm->program->verified_typed || !program_typed_version(vm->program->typed_version) ||
        !function || function->is_async || (type_count && !types)) return NULL;
    VMExecution *execution = execution_create_captured(vm, function, NULL, arguments,
        NULL, context, error, types, type_count);
    if (execution) execution->print_wait = wait;
    return execution;
}

VMExecution *vm_execution_create_typed_async(VM *vm, Function *function, Value **arguments,
    VMSchemaHandle *const *types, size_t type_count, VMServiceWait wait, void *context, const char **error)
{
    *error = "invalid typed async worker entry";
    if (!vm || !vm->program || !vm->program->verified_typed || !program_typed_version(vm->program->typed_version) ||
        !function || !function->is_async || function->pure || (type_count && !types)) return NULL;
    VMExecution *execution = execution_create_captured(vm, function, NULL, arguments,
        NULL, context, error, types, type_count);
    if (execution) execution->read_wait = wait;
    return execution;
}

bool vm_execution_complete_print(VMExecution *execution, const char *error)
{
    if (execution->running || execution->status != VM_WAITING || execution->waiting_read ||
        execution->worker_operation || execution->server || execution->crawl || execution->http_waiting ||
        execution->console_write || execution->console_read || execution->root_read ||
        execution->process || execution->sleeping || execution->state_waiting) {
        return false;
    }
    VM *vm = execution->vm;
    vm->error = error;
    if (!error) {
        Value *acknowledgement = value_void();
        if (execution->tcp_result) {
            tcp_complete_push(execution, acknowledgement);
            release(acknowledgement);
        } else if (!acknowledgement ||
            !stack_push(&execution->frames[execution->frame_count - 1], acknowledgement)) {
            vm->error = "native VM out of memory";
        }
    }
    execution->status = vm->error ? VM_TRAPPED : VM_YIELDED;
    if (!vm->error) coverage_complete_pending(execution);
    else vm_coverage_terminal(vm->coverage, 2);
    if (vm->error) {
        frames_clear(execution);
    }
    return true;
}

Value *vm_execution_result(const VMExecution *execution)
{
    return execution->result;
}

size_t vm_execution_exit_status(const VMExecution *execution)
{
    return execution->exit_status;
}

bool vm_execution_destroy(VMExecution *execution)
{
    if (!execution) {
        return true;
    }
    if (execution->running) {
        return false;
    }
    vm_crawl_pacing_forget(execution->vm);
    vm_crawl_run_destroy(execution->crawl);
    tcp_exchange_destroy(execution->tcp);
    http_stream_read_cancel(execution->http_read);
    http_transport_destroy(execution->http);
    root_read_destroy(execution->root_read);
    console_write_destroy(execution->console_write);
    console_read_destroy(execution->console_read);
    process_async_destroy(execution->process);
    tcp_server_destroy(execution->server);
    restore_stop_signals(execution);
    if (execution->embedded) filesystem_stage_destroy_deferred_owned(execution->vm,execution_io_owner(execution));
    else filesystem_stage_destroy(execution->vm);
    gzip_stream_destroy(execution->vm);
    http_stream_destroy(execution->vm);
    digest_destroy(execution->vm);
    vm_numeric_resources_destroy(execution->vm);
    vm_crawl_registries_destroy(execution->vm);
    frames_clear(execution);
    free(execution->frames);
    constants_clear(execution);
    release(execution->result);
    release(execution->http_waiting);
    execution->vm->execution = NULL;
    free(execution);
    return true;
}

/* Legacy synchronous adapter: same dispatch loop, no second execution engine.
 * Nested bytecode keeps its existing synchronous CLI behavior.
 */
Value *execute(VM *vm, Function *function, Value **arguments)
{
    if (vm->execution) return NULL;
    if (vm->failure) *vm->failure = (VMFailure){0};
    VMExecution execution = {.vm = vm, .status = VM_YIELDED};
    struct VMHttpRuntime runtime = {.owner = &execution};
    bool owns_runtime = vm->http_runtime == NULL;
    if (owns_runtime) vm->http_runtime = &runtime;
    vm->execution = &execution;
    vm->fault_kind = VM_FAULT_FATAL;
    vm_coverage_start(vm->coverage, vm->program);
    if (frame_push(&execution, function, arguments)) {
        for (;;) {
            if (owns_runtime && http_runtime_active(&runtime)) {
#ifndef __wasi__
                if (execution.owns_stop_signals && service_stop_requested) {
                    runtime.exit_requested = true;
                    runtime.exit_status = 0;
                    http_runtime_stop(&runtime);
                }
#endif
                if (execution.status == VM_EXITED || runtime.exit_requested) http_runtime_stop(&runtime);
                http_runtime_pump(&runtime, 1024, execution.status == VM_YIELDED ? 0 : 1);
                if (runtime.error) {
                    /* A separately executed handler failed, not the last
                     * instruction dispatched by this waiting owner. */
                    execution.failure_function = NULL;
                    execution.failure_depth = 0;
                    vm->error = runtime.error;
                    break;
                }
            }
            bool active = owns_runtime && http_runtime_active(&runtime);
            if (execution.status == VM_COMPLETED || execution.status == VM_EXITED || runtime.exit_requested) {
                if (active) continue;
                break;
            }
            VMExecutionStatus status = vm_execution_advance(&execution, active ? 1024 : SIZE_MAX);
            if (status == VM_YIELDED) continue;
            if ((status == VM_COMPLETED || status == VM_EXITED) && owns_runtime && http_runtime_active(&runtime)) continue;
            if (status == VM_WAITING && execution.scoped_pending) {
#ifndef __wasi__
                uint64_t observed = host_completion_epoch();
#endif
                vm_execution_poll_network(&execution,0);
                if(!active && vm_scoped_run_idle(execution.scoped_run)) {
#ifndef __wasi__
                    (void)host_completion_wait(observed, 1);
#else
                    struct timespec pause={0,1000000}; nanosleep(&pause,NULL);
#endif
                }
                continue;
            }
            if (status == VM_WAITING && execution.crawl) {
                vm_execution_poll_network(&execution, 0);
                if (!active && vm_crawl_run_idle(execution.crawl)) {
                    struct timespec pause = {0, 1000000};
                    nanosleep(&pause, NULL);
                }
                continue;
            }
            if (status == VM_WAITING && execution.http_waiting) continue;
            if (status == VM_WAITING && execution.state_waiting) {
                if (!active) { vm->error = "VM trap: State owner has no active scheduler"; break; }
                vm_execution_poll_network(&execution, 0);
                continue;
            }
            if (status == VM_WAITING && execution.server) {
                vm_execution_pump_server(&execution, 1024, active ? 1 : 10);
                continue;
            }
            if (status == VM_WAITING && execution.process) {
                if (!active) process_async_wait(execution.process);
                vm_execution_poll_network(&execution, 0);
                continue;
            }
            if (status == VM_WAITING && execution.sleeping) {
                if (!active) host_sleep_wait(execution.sleep_deadline);
                vm_execution_poll_network(&execution, 0);
                continue;
            }
            if (status == VM_WAITING && execution.console_read) {
                if (!active) console_read_wait(execution.console_read);
                vm_execution_poll_console_input(&execution);
                continue;
            }
            if (status == VM_WAITING && execution.console_write) {
                if (!active) console_write_wait(execution.console_write);
                vm_execution_poll_console(&execution);
                continue;
            }
            if (status == VM_WAITING && execution.root_read) {
                if (!active) root_read_wait(execution.root_read);
                vm_execution_poll_filesystem(&execution);
                continue;
            }
            if (status != VM_WAITING || !execution.waiting_read) break;
            if (execution.tcp || execution.http || execution.http_read) {
                vm_execution_poll_network(&execution, active ? 1 : 1000);
                continue;
            }
            Value *result = vm_fake_read_result(execution.fake_fail);
            vm_execution_complete_read(&execution, result);
            release(result);
        }
    }
    if (vm->error) vm_coverage_terminal(vm->coverage, 2);
    if (owns_runtime) {
        http_runtime_destroy(&runtime);
        vm->http_runtime = NULL;
    }
    vm_crawl_pacing_forget(vm);
    vm_crawl_run_destroy(execution.crawl);
    tcp_exchange_destroy(execution.tcp);
    http_stream_read_cancel(execution.http_read);
    http_transport_destroy(execution.http);
    root_read_destroy(execution.root_read);
    console_write_destroy(execution.console_write);
    console_read_destroy(execution.console_read);
    process_async_destroy(execution.process);
    tcp_server_destroy(execution.server);
    restore_stop_signals(&execution);
    filesystem_stage_destroy(vm);
    gzip_stream_destroy(vm);
    http_stream_destroy(vm);
    digest_destroy(vm);
    vm_numeric_resources_destroy(vm);
    vm_crawl_registries_destroy(vm);
    frames_clear(&execution);
    free(execution.frames);
    constants_clear(&execution);
    release(execution.http_waiting);
    vm->execution = NULL;
    if (owns_runtime) { filesystem_stage_drain_cleanup(); process_async_drain(); }
    if (owns_runtime && !vm->error && (execution.status == VM_EXITED || runtime.exit_requested)) {
        Value *code = value_size(runtime.exit_requested ? runtime.exit_status : execution.exit_status);
        if (!code) vm->error = "native VM out of memory";
        else { Value *ignored = host_call(vm, "process_exit", &code); release(ignored); release(code); }
    }
    return execution.result;
}

VMExecution *vm_execution_create(VM *vm, Function *function, Value **arguments,
                                VMHostCall host_call, void *context, const char **error)
{
    return execution_create_captured(vm, function, NULL, arguments, host_call, context, error, NULL, 0);
}

VMExecution *vm_execution_create_callable_async(VM *vm, VMCallable callable, Value **arguments,
    size_t arity, VMServiceWait wait, void *context, const char **error)
{
    if (!vm_callable_valid(vm, callable, arity) || !callable.function->is_async || callable.function->pure) {
        *error = "VM trap: invalid async callable";
        return NULL;
    }
    VMExecution *execution = execution_create_captured(vm, callable.function, callable.closure,
                                                       arguments, NULL, context, error, NULL, 0);
    if (execution) execution->read_wait = wait;
    return execution;
}

VMExecution *vm_execution_create_async(VM *vm, Function *fn, Value **arguments,
                                       VMServiceWait wait, void *context, const char **error)
{
    VMExecution *execution = vm_execution_create(vm, fn, arguments, NULL, context, error);
    if (execution) {
        execution->read_wait = wait;
    }
    return execution;
}

bool vm_execution_enable_server_reads(VMExecution *execution)
{
    if (!execution || execution->running || execution->status != VM_YIELDED ||
        !execution->embedded || !execution->read_wait) {
        return false;
    }
    execution->server_read_enabled = true;
    return true;
}

bool vm_fake_read_result_valid(const Value *result)
{
    if (!result || result->kind != V_VARIANT || result->as.named.count != 1 ||
        !result->as.named.values[0]) {
        return false;
    }
    const Value *payload = result->as.named.values[0];
    return (!strcmp(result->as.named.name, "Ok") && payload->kind == V_BYTES) ||
           (!strcmp(result->as.named.name, "Error") && payload->kind == V_STR);
}

Value *vm_fake_read_result(bool fail)
{
    const char *text = fail ? "fake I/O error" : "fake bytes";
    Value *payload = value_data(fail ? V_STR : V_BYTES, (const uint8_t *)text, strlen(text));
    if (!payload) {
        return NULL;
    }
    Value *result = named_value(V_VARIANT, fail ? "Error" : "Ok", NULL, &payload, 1);
    release(payload);
    return result;
}

/* All TCP completion routes share the retained call-site result contract.
 * Only adapter-owned fresh wrappers are reconstructed; caller values never
 * acquire nominal authority by matching a display name. */
static bool tcp_complete_push(VMExecution *execution, Value *result)
{
    Value *checked = NULL;
    VMSchemaStatus status = SCHEMA_OK;
    if (execution->tcp_result) status = execution->host_result_operation
        ? (execution->host_result_operation==54?filesystem_stage_result(execution->vm,execution->tcp_result,result,&checked):typed_host_result(execution->tcp_result, result, &checked)) : execution->http_result_operation
        ? typed_http_result(execution->http_result_operation - 1, execution->tcp_result, result, &checked)
        : typed_tcp_result(execution->tcp_result, result, &checked);
    else checked = retain(result);
    vm_schema_handle_release(execution->tcp_result);
    execution->tcp_result = NULL;
    execution->http_result_operation = 0;
    execution->host_result_operation = 0;
    if (status != SCHEMA_OK || !checked) {
        execution->vm->error = status == SCHEMA_NO_MEMORY || !result ? "native VM out of memory"
            : "VM trap: invalid typed native completion";
        release(checked);
        return false;
    }
    if (!stack_push(&execution->frames[execution->frame_count - 1], checked)) {
        execution->vm->error = "native VM out of memory";
        return false;
    }
    return true;
}

bool vm_execution_complete_read(VMExecution *execution, Value *result)
{
    if (execution->running || execution->status != VM_WAITING || !execution->waiting_read ||
        execution->tcp || execution->http || execution->http_read) {
        return false;
    }
    execution->waiting_read = false;
    if (!vm_fake_read_result_valid(result)) {
        execution->vm->error = result ? "VM trap: invalid async completion type" : "native VM out of memory";
    } else {
        tcp_complete_push(execution, result);
    }
    execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
    if (!execution->vm->error) coverage_complete_pending(execution);
    else vm_coverage_terminal(execution->vm->coverage, 2);
    if (execution->vm->error) {
        frames_clear(execution);
    }
    return true;
}

const VMScopedRequest *vm_execution_scoped_request(const VMExecution *e)
{ return e && !e->running && e->status==VM_WAITING && e->scoped_pending ? &e->scoped_request : NULL; }
bool vm_execution_complete_scoped(VMExecution *e,Value *result,const char *error)
{
    if(!vm_execution_scoped_request(e)) return false;
    bool matches=false;
    if(!error && (!result || vm_schema_runtime_check(e->scoped_request.result,result,&matches)!=SCHEMA_OK || !matches))
        error=result?"VM trap: invalid scoped completion":"native VM out of memory";
    if(!error && !stack_push(&e->frames[e->frame_count-1],retain(result))) error="native VM out of memory";
    vm_scoped_request_clear(&e->scoped_request); e->scoped_pending=false;
    e->vm->error=error; e->status=error?VM_TRAPPED:VM_YIELDED;
    if(error) { vm_coverage_terminal(e->vm->coverage,2); frames_clear(e); }
    else coverage_complete_pending(e);
    return true;
}

bool vm_execution_enable_worker(VMExecution *execution, VMWorkerWait wait, void *context)
{
    if (!execution || execution->running || execution->status != VM_YIELDED ||
        !execution->embedded) {
        return false;
    }
    execution->worker_wait = wait;
    execution->worker_context = context;
    return true;
}

bool vm_execution_complete_worker(VMExecution *execution, VMWorkerOperation operation,
                                  Value *result)
{
    if (!execution || execution->running || execution->status != VM_WAITING ||
        operation == VM_WORKER_NONE || execution->worker_operation != operation) {
        return false;
    }
    execution->worker_operation = VM_WORKER_NONE;
    Value *checked = NULL;
    bool typed = execution->worker_result != NULL;
    VMSchemaStatus checked_status = typed && result
        ? typed_worker_result(execution->worker_result, result, &checked) : SCHEMA_INVALID;
    bool valid = typed ? checked_status == SCHEMA_OK :
        result && result->kind == V_VARIANT && result->as.named.count == 1 && result->as.named.values[0];
    if (valid && !typed) {
        Value *payload = result->as.named.values[0];
        valid = (!strcmp(result->as.named.name, "Error") && payload->kind == V_STR) ||
                (!strcmp(result->as.named.name, "Ok") &&
                 payload->kind == (operation == VM_WORKER_SEND ? V_UNIT : V_BYTES));
    }
    if (!valid) {
        execution->vm->error =
            !result || (typed && checked_status == SCHEMA_NO_MEMORY) ? "native VM out of memory" : "VM trap: invalid worker completion type";
    } else if (!stack_push(&execution->frames[execution->frame_count - 1], retain(typed ? checked : result))) {
        execution->vm->error = "native VM out of memory";
    }
    release(checked);
    vm_schema_handle_release(execution->worker_result);
    execution->worker_result = NULL;
    execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
    if (execution->vm->error) {
        vm_coverage_terminal(execution->vm->coverage, 2);
        frames_clear(execution);
    } else {
        coverage_complete_pending(execution);
    }
    return true;
}

/* Opt-in network capability for native embedders. The CLI enables this through
 * its synchronous adapter. Existing embedded/fake-task sessions stay isolated. */
bool vm_execution_enable_tcp(VMExecution *execution)
{
    if (execution->running || execution->status != VM_YIELDED) return false;
    execution->network_enabled = true;
    return true;
}

bool vm_execution_poll_tcp(VMExecution *execution, unsigned max_wait_ms)
{
    if (execution->running || execution->status != VM_WAITING || !execution->tcp) return false;
    if (tcp_exchange_poll(execution->tcp, max_wait_ms)) {
        VMTcpExchange *tcp = execution->tcp;
        execution->tcp = NULL;
        vm_execution_complete_read(execution, tcp_exchange_result(tcp));
        tcp_exchange_destroy(tcp);
    }
    return true;
}

bool vm_execution_poll_http(VMExecution *execution, unsigned max_wait_ms)
{
    if (execution->running || execution->status != VM_WAITING || !execution->http) return false;
    if (http_transport_poll(execution->http, max_wait_ms)) {
        VMHttpTransport *http = execution->http;
        execution->http = NULL;
        vm_execution_complete_read(execution, http_transport_result(http));
        http_transport_destroy(http);
    }
    return true;
}

bool vm_execution_enable_process(VMExecution *execution)
{
    if (execution->running || execution->status != VM_YIELDED) return false;
    execution->process_enabled = true;
    return true;
}

bool vm_execution_enable_owned_process(VMExecution *execution, VMProcessOwner **owner)
{
    if(!owner || !vm_execution_enable_process(execution)) return false;
    execution->process_owner=owner;
    return true;
}
bool vm_execution_process_grant(const VMExecution *execution)
{
#ifdef __wasi__
    (void)execution; return false;
#else
    return execution && (!execution->embedded || execution->process_enabled);
#endif
}
bool vm_execution_host_wait(const VMExecution *execution)
{ return execution && execution->status==VM_WAITING && (execution->process || execution->sleeping || execution->root_read || execution->console_write || execution->console_read); }

unsigned vm_execution_io_grants(const VMExecution *e)
{
    if(!e) return 0;
    unsigned grants=(!e->embedded || e->console_enabled)?VM_IO_OUTPUT:0;
#ifndef __wasi__
    if(!e->embedded || e->filesystem_enabled) grants|=VM_IO_FILESYSTEM;
    if(!e->embedded || e->input_enabled) grants|=VM_IO_INPUT;
#endif
    return grants;
}
bool vm_execution_enable_owned_io(VMExecution *e,VMIOOwner **owner,unsigned grants)
{
    if(!owner || !e || e->running || e->status!=VM_YIELDED || grants&~7u) return false;
    e->io_owner=owner;
    e->filesystem_enabled=(grants&VM_IO_FILESYSTEM)!=0;
    e->console_enabled=(grants&VM_IO_OUTPUT)!=0;
    e->input_enabled=(grants&VM_IO_INPUT)!=0;
    return true;
}
bool vm_execution_enable_console_input(VMExecution *execution)
{
    if (execution->running || execution->status != VM_YIELDED) return false;
    execution->input_enabled = true;
    return true;
}

bool vm_execution_poll_console_input(VMExecution *execution)
{
    if (execution->running || execution->status != VM_WAITING || !execution->console_read) return false;
    if (!console_read_poll(execution->console_read)) return true;
    Value *result = console_read_result(execution->console_read);
    if (tcp_complete_push(execution, result)) console_read_accept(execution->console_read);
    release(result);
    console_read_destroy(execution->console_read);
    execution->console_read = NULL;
    execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
    if (execution->vm->error) {
        vm_coverage_terminal(execution->vm->coverage, 2);
        frames_clear(execution);
    } else coverage_complete_pending(execution);
    return true;
}

bool vm_execution_enable_console(VMExecution *execution)
{
    if (execution->running || execution->status != VM_YIELDED) {
        return false;
    }
    execution->console_enabled = true;
    return true;
}

bool vm_execution_poll_console(VMExecution *execution)
{
    if (execution->running || execution->status != VM_WAITING || !execution->console_write) {
        return false;
    }
    if (!console_write_poll(execution->console_write)) {
        return true;
    }
    Value *result = console_write_result(execution->console_write);
    tcp_complete_push(execution, result);
    console_write_destroy(execution->console_write);
    execution->console_write = NULL;
    execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
    if (execution->vm->error) {
        vm_coverage_terminal(execution->vm->coverage, 2);
        frames_clear(execution);
    } else {
        coverage_complete_pending(execution);
    }
    return true;
}

bool vm_execution_enable_filesystem(VMExecution *execution)
{
    if (execution->running || execution->status != VM_YIELDED) {
        return false;
    }
    execution->filesystem_enabled = true;
    return true;
}

bool vm_execution_poll_filesystem(VMExecution *execution)
{
    if (execution->running || execution->status != VM_WAITING || !execution->root_read) {
        return false;
    }
    if (!root_read_poll(execution->root_read)) {
        return true;
    }
    /* The native adapter constructs this typed result. Fake/network completion
     * entry points cannot inject a filesystem result into this wait. */
    Value *result = root_read_result(execution->root_read);
    execution->vm->error = root_read_error(execution->root_read);
    if (!execution->vm->error) tcp_complete_push(execution, result);
    if (!execution->vm->error) root_read_accept(execution->root_read);
    root_read_destroy(execution->root_read);
    execution->root_read = NULL;
    execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
    if (execution->vm->error) {
        vm_coverage_terminal(execution->vm->coverage, 2);
        frames_clear(execution);
    } else {
        coverage_complete_pending(execution);
    }
    return true;
}

bool vm_execution_poll_network(VMExecution *execution, unsigned max_wait_ms)
{
if(execution->scoped_pending) {
    if(execution->running || execution->status!=VM_WAITING) return false;
    /* Embedded tasks hand requests to their scope owner. No recursive pump. */
    if(execution->embedded) return false;
    const char *error=NULL;
    if(!execution->scoped_run) execution->scoped_run=vm_scoped_run_create(execution->vm,&execution->scoped_request,&error);
    if(error) { vm_execution_complete_scoped(execution,NULL,error); return true; }
    if(!vm_scoped_run_poll(execution->scoped_run)) return true;
    Value *result=vm_scoped_run_result(execution->scoped_run,&error);
    struct VMScopedRun *run=execution->scoped_run; execution->scoped_run=NULL;
    vm_execution_complete_scoped(execution,result,error); release(result); vm_scoped_run_destroy(run);
    return true;
}

    if (execution->crawl) {
        if (execution->running || execution->status != VM_WAITING) return false;
        if (!vm_crawl_run_poll(execution->crawl)) return true;
        const char *error = vm_crawl_run_error(execution->crawl);
        Value *result = error ? NULL : retain(vm_crawl_run_result(execution->crawl));
        vm_crawl_run_destroy(execution->crawl);
        execution->crawl = NULL;
        if (error) execution->vm->error = error;
        else if (!result || !stack_push(&execution->frames[execution->frame_count - 1], result))
            execution->vm->error = "native VM out of memory";
        execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
        if (execution->vm->error) { vm_coverage_terminal(execution->vm->coverage, 2); frames_clear(execution); }
        else coverage_complete_pending(execution);
        return true;
    }
    if (execution->state_waiting) {
        if (execution->running || execution->status != VM_WAITING) return false;
        if (execution->state_waiting->as.state.reservation) return true;
        Value *cell = execution->state_waiting, *transform = execution->state_transform;
        execution->state_waiting = execution->state_transform = NULL;
        execution->status = VM_YIELDED;
        Value *result = execution_state(execution, cell, transform);
        if (result && !stack_push(&execution->frames[execution->frame_count - 1], result))
            execution->vm->error = "native VM out of memory";
        release(cell);
        release(transform);
        if (execution->vm->error) {
            execution->status = VM_TRAPPED;
            vm_coverage_terminal(execution->vm->coverage, 2);
            frames_clear(execution);
        } else if (result) coverage_complete_pending(execution);
        return true;
    }
    if (execution->http_read) {
        if (execution->running || execution->status != VM_WAITING) return false;
        if (!http_stream_read_poll(execution->http_read, max_wait_ms)) return true;
        Value *result = http_stream_read_finish(execution->http_read);
        execution->http_read = NULL;
        vm_execution_complete_read(execution, result);
        release(result);
        return true;
    }
    if (execution->process) {
        if (execution->running || execution->status != VM_WAITING) return false;
        if (!process_async_poll(execution->process)) return true;
        Value *result = process_async_result(execution->process);
        execution->vm->error = process_async_error(execution->process);
        if (!execution->vm->error) tcp_complete_push(execution, result);
        process_async_destroy(execution->process);
        execution->process = NULL;
        execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
        if (execution->vm->error) {
            vm_coverage_terminal(execution->vm->coverage, 2);
            frames_clear(execution);
        } else coverage_complete_pending(execution);
        return true;
    }
    if (execution->sleeping) {
        if (execution->running || execution->status != VM_WAITING) return false;
        Value *result = NULL;
        if (!host_sleep_poll(execution->sleep_deadline, &result)) return true;
        execution->sleeping = false;
        if(execution->tcp_result){tcp_complete_push(execution,result);release(result);}
        else if (!result || !stack_push(&execution->frames[execution->frame_count - 1], result)) {
            execution->vm->error = "native VM out of memory";
        }
        execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
        if (execution->vm->error) {
            vm_coverage_terminal(execution->vm->coverage, 2);
            frames_clear(execution);
        } else coverage_complete_pending(execution);
        return true;
    }
    if (execution->console_read) return vm_execution_poll_console_input(execution);
    if (execution->console_write) {
        return vm_execution_poll_console(execution);
    }
    if (execution->root_read) {
        return vm_execution_poll_filesystem(execution);
    }
    if (execution->tcp) return vm_execution_poll_tcp(execution, max_wait_ms);
    if (execution->http) return vm_execution_poll_http(execution, max_wait_ms);
    return false;
}

/* Server pumping is separate from socket-only TCP polling because it dispatches
 * bounded child bytecode. No nested synchronous interpreter is used. */
bool vm_execution_enable_crawl(VMExecution *execution)
{
    if (!execution || execution->running || execution->status != VM_YIELDED) return false;
    execution->crawl_enabled = true;
    return true;
}

bool vm_execution_enable_server(VMExecution *execution)
{
    if (execution->running || execution->status != VM_YIELDED) {
        return false;
    }
    execution->server_enabled = true;
    return true;
}

bool vm_execution_stop_server(VMExecution *execution)
{
    if (execution->running || !execution->server) {
        return false;
    }
    tcp_server_stop(execution->server);
    return true;
}

bool vm_execution_pump_server(VMExecution *execution, size_t budget, unsigned max_wait_ms)
{
    if (execution->running || execution->status != VM_WAITING || !execution->server) {
        return false;
    }
    execution->running = true;
#ifndef __wasi__
    if (execution->owns_stop_signals && service_stop_requested) {
        tcp_server_stop(execution->server);
    }
#endif
    tcp_server_poll(execution->server, max_wait_ms);
    tcp_server_advance(execution->server, budget);
    if (tcp_server_done(execution->server)) {
        execution->vm->error = tcp_server_error(execution->server);
        if (!execution->vm->error) {
            Value *result = tcp_server_result(execution->server);
            tcp_complete_push(execution, result);
        }
        tcp_server_destroy(execution->server);
        execution->server = NULL;
        restore_stop_signals(execution);
        execution->status = execution->vm->error ? VM_TRAPPED : VM_YIELDED;
        if (!execution->vm->error) coverage_complete_pending(execution);
        else vm_coverage_terminal(execution->vm->coverage, 2);
        if (execution->vm->error) {
            frames_clear(execution);
        }
    }
    execution->running = false;
    return true;
}

bool vm_execution_unsupported_service(const VMExecution *e) { return e && e->unsupported_service; }

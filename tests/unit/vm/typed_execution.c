#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "verify.h"
#include "vm.h"
#include "schema.h"
#include "typed_native.h"
#include "typed_filesystem_fixture.h"
#include "typed_console_process_fixture.h"
#include "typed_cpu_resources_fixture.h"
#include "typed_filesystem_staging_fixture.h"
#include "typed_invocation_services_fixture.h"
#include "typed_void_fixture.h"
#include "typed_compiler_helpers_fixture.h"
#include "typed_nested_fixture.h"
#include "filesystem_stage.h"
#include "http_runtime.h"
#include "typed_http_fixture.h"
#include "typed_http_transport_fixture.h"
#include "typed_tcp_fixture.h"
#include "typed_worker_fixture.h"
#include "typed_callable_fixture.h"
#include "typed_closure_fixture.h"
#include "typed_state_fixture.h"
#include "typed_guard_fixture.h"
#include "typed_domain_guard_fixture.h"
#include "typed_arithmetic_guard_fixture.h"
#include "numeric.h"
#include "builtins.h"
#include "snapshot.h"
#include "worker_queue.h"
#include "worker_service.h"
#include "render.h"
#include <assert.h>
#include <limits.h>

#ifndef __wasi__
#include <arpa/inet.h>
#include <pthread.h>
#include <poll.h>
#include <sys/socket.h>
#include <dirent.h>
#include <sys/stat.h>
#include <signal.h>
#include <errno.h>
#include <time.h>
#include "host_capabilities.h"
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


static void collection_callback_entry(Program *program)
{
    const char *error = NULL;
    Function *entry = program_function(program, "main"); assert(entry && !entry->is_async);
    VM vm = {.program = program};
    VMExecution *execution = vm_execution_create(&vm, entry, NULL, NULL, NULL, &error);
    assert(execution && !error);
    VMExecutionStatus state; size_t steps = 0;
    do {
        state = vm_execution_advance(execution, 1);
        assert(++steps <= 1024);
    } while (state == VM_YIELDED);
    assert(state == VM_COMPLETED && !vm.error);
    Value *result = retain(vm_execution_result(execution));
    size_t answer = 0;
    assert(result && result->kind == V_RECORD && value_schema(result) && result->as.named.count == 1 &&
        result->as.named.values[0]->kind == V_NAT && value_index(result->as.named.values[0], &answer) && answer == 1);
    assert(vm_execution_destroy(execution) && !vm.execution);
    /* Cancel at every dispatch boundary, including callback frames and the
     * iterator/accumulator state between callbacks. Fault tests check live counts. */
    for (size_t stop = 0; stop < steps; stop++) {
        execution = vm_execution_create(&vm, entry, NULL, NULL, NULL, &error);
        assert(execution && !error && vm_execution_advance(execution, stop) == VM_YIELDED);
        assert(!vm.error && vm_execution_destroy(execution) && !vm.execution);
    }
    free_program(program);
    bool matches = false;
    assert(vm_schema_runtime_check(value_schema(result), result, &matches) == SCHEMA_OK && matches);
    assert(value_index(result->as.named.values[0], &answer) && answer == 1);
    release(result);
    printf("typed collection callbacks: Answer(1), escaped nominal result and %zu cancellation boundaries passed\n", steps);
}

static void generic_async_entry(Program *program)
{
    const char *error = NULL;
    VM vm = {.program = program};
    Function *entry = program_function(program, "entry"); assert(entry && entry->is_async);
    VMExecution *execution = vm_execution_create_async(&vm, entry, NULL, NULL, NULL, &error);
    assert(execution && !error);
    VMExecutionStatus state; size_t steps = 0;
    do { state = vm_execution_advance(execution, 1); assert(++steps < 1000); } while (state == VM_YIELDED);
    assert(state == VM_COMPLETED);
    Value *result = vm_execution_result(execution);
    assert(result && result->kind == V_RECORD && value_schema(result));
    Value *expected = value_size(7); assert(expected);
    assert(value_equal(result->as.named.values[0], expected) == VALUE_EQUAL); release(expected);
    assert(vm_execution_destroy(execution));
    for (size_t stop = 1; stop < steps; stop++) {
        vm.error = NULL;
        execution = vm_execution_create_async(&vm, entry, NULL, NULL, NULL, &error);
        assert(execution && vm_execution_advance(execution, stop) == VM_YIELDED);
        assert(vm_execution_destroy(execution));
    }
    puts("typed generic async entry: results and destruction at every yield passed");
}

typedef struct {
    VMExecution *execution;
    bool reject;
    size_t calls;
} NativeAwaitWait;

static bool native_await_wait(void *context, VMWorkerOperation operation, Value *endpoint,
                              Value *data, const char **error)
{
    NativeAwaitWait *wait = context;
    assert(operation == VM_WORKER_RECEIVE && endpoint && !data);
    wait->calls++;
    assert(vm_execution_advance(wait->execution, 100) == VM_BUSY);
    assert(!vm_execution_destroy(wait->execution));
    assert(!vm_execution_complete_worker(wait->execution, operation, NULL));
    if (wait->reject) *error = "registration rejected";
    return !wait->reject;
}

static void native_await_contracts(void)
{
    for (size_t mode = 0; mode < 10; mode++) {
        TypedWorkerFixture fixture; assert(typed_worker_fixture_init(&fixture));
        fixture.receive_code[1].op = OP_TYPED_NATIVE_AWAIT;
        fixture.receive_code[1].target = mode == 9 ? 7 : 6;
        const char *error = NULL;
        assert(verify(&fixture.program, &error));
        Value *endpoint = NULL;
        assert(vm_schema_endpoint_create(fixture.endpoint, 1, 1, 0, &endpoint) == SCHEMA_OK);
        Value *text = value_data(V_STR, (const uint8_t *)"closed", 6);
        Value *payload = value_sequence(V_ARRAY, &text, 1);
        Value *raw = mode == 4 ? named_value(V_VARIANT, "Ok", NULL, NULL, 0)
            : named_value(V_VARIANT, mode == 1 || mode == 3 ? "Error" : "Ok", NULL,
                          mode == 1 || mode == 2 ? &text : &payload, 1);
        assert(text && payload && raw);
        if (mode == 5) {
            release(raw); raw = NULL;
            assert(vm_schema_variant_create(fixture.received, 0, &payload, 1, &raw) == SCHEMA_OK);
        }
        size_t baseline = vm_schema_budget_used(fixture.budget);
        VM vm = {.program = &fixture.program};
        VMExecution *execution = vm_execution_create_async(&vm, &fixture.functions[1], &endpoint,
                                                           NULL, NULL, &error);
        assert(execution && !error);
        NativeAwaitWait wait = {execution, mode == 7, 0};
        assert(vm_execution_enable_worker(execution, native_await_wait, &wait));
        assert(vm_execution_advance(execution, 1) == VM_YIELDED);
        VMExecutionStatus status = vm_execution_advance(execution, 1);
        assert(wait.calls == (mode == 9 ? 0 : 1));
        if (mode >= 7 && mode != 8) {
            assert(status == VM_TRAPPED && vm.error);
        } else {
            assert(status == VM_WAITING);
            if (mode != 8) {
                assert(!vm_execution_complete_worker(execution, VM_WORKER_SEND, raw));
                assert(vm_execution_complete_worker(execution, VM_WORKER_RECEIVE, mode == 6 ? NULL : raw));
                assert(!vm_execution_complete_worker(execution, VM_WORKER_RECEIVE, raw));
                status = vm_execution_advance(execution, 1);
                if (mode < 2) {
                    assert(status == VM_COMPLETED && !vm.error);
                    Value *result = vm_execution_result(execution);
                    assert(result && value_schema(result) && !strcmp(result->as.named.name, mode ? "Error" : "Ok"));
                } else assert(status == VM_TRAPPED && vm.error);
            }
        }
        assert(vm_execution_destroy(execution));
        assert(vm_schema_budget_used(fixture.budget) == baseline);
        release(raw); release(payload); release(text); release(endpoint);
        typed_worker_fixture_destroy(&fixture);
    }
}

static void worker_source(Program *program, const uint8_t *wire, size_t length, bool composite)
{
    native_await_contracts();
    const char *error = NULL;
    Function *sender = program_function(program, "produce");
    Function *receiver = program_function(program, "consume");
    assert(sender && receiver && sender->is_async && receiver->is_async);
    const VMSchemaFunction *contract = vm_schema_function(program->schema_owner,
        (size_t)(sender - program->functions));
    uint32_t expression;
    assert(contract && vm_schema_parameter(program->schema_owner, contract->parameter_start, &expression));
    VMSchemaHandle *endpoint_type = NULL;
    assert(vm_schema_resolve(program->schema_owner, expression, VM_SCHEMA_CLOSED, NULL, 0, &endpoint_type) == SCHEMA_OK);
    assert(vm_schema_handle_kind(endpoint_type) == SCHEMA_ENDPOINT);
    VMSchemaHandle *payload = vm_schema_handle_argument(endpoint_type, 0);
    if (composite) assert(vm_schema_handle_kind(payload) == SCHEMA_NOMINAL);
    else assert(vm_schema_handle_kind(payload) == SCHEMA_CORE && vm_schema_handle_target(payload) == SCHEMA_BYTES);
    Program foreign_program = {0};
    assert(decode(wire, length, &foreign_program, &error) && verify(&foreign_program, &error));
    VMSchemaHandle *foreign_type = NULL;
    assert(vm_schema_resolve(foreign_program.schema_owner, expression, VM_SCHEMA_CLOSED, NULL, 0, &foreign_type) == SCHEMA_OK);
    Value *foreign_endpoint = NULL;
    assert(vm_schema_endpoint_create(foreign_type, 1, 1, 0, &foreign_endpoint) == SCHEMA_OK);
    for (size_t mode = 0; mode < 5; mode++) {
        VM vm = {.program = program};
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error); assert(group);
        VMWorkerQueueLimits limits = {1, 1, 1, 4096};
        VMWorkerQueueSchema schema = {payload, 16, 128};
        VMWorkerService *service = vm_worker_service_create_configured(&group, 1, 2, &limits, &schema, 1);
        assert(service);
        VMServiceInvocation send_token, receive_token;
        uint8_t send_grant[] = {mode == 2 ? 0 : VM_SERVICE_SEND}, receive_grant[] = {VM_SERVICE_RECEIVE};
        assert(vm_worker_service_prepare(service, 0, send_grant, 1, &send_token));
        assert(vm_worker_service_prepare(service, 0, receive_grant, 1, &receive_token));
        Value *send_endpoint = vm_worker_service_endpoint_typed(service, send_token, 0, endpoint_type);
        Value *receive_endpoint = vm_worker_service_endpoint_typed(service, receive_token, 0, endpoint_type);
        Value *bytes = composite ? execute(&vm, program_function(program, "payload"), NULL)
            : value_data(V_BYTES, (const uint8_t *)"hello", 5);
        assert(send_endpoint && receive_endpoint && bytes);
        Value *wrapped = execute(&vm, program_function(program, "wrap"), &send_endpoint);
        assert(wrapped && value_schema(wrapped) && !vm.error);
        VMSnapshotBudget *budget = vm_snapshot_budget_create(4096, 16, 128); assert(budget);
        Value *snapshot = NULL;
        assert(vm_snapshot_create(budget, value_schema(wrapped), wrapped, &snapshot) == SNAPSHOT_INVALID && !snapshot);
        assert(!vm_snapshot_budget_used(budget)); vm_snapshot_budget_release(budget);
        VMSchemaHandle *array_type = NULL;
        assert(vm_schema_record_field(value_schema(wrapped), 1, &array_type) == SCHEMA_OK);
        Value *raw_endpoint = value_new(V_WORKER_ENDPOINT);
        Value *raw_array = value_sequence(V_ARRAY, &raw_endpoint, 1); assert(raw_endpoint && raw_array);
        bool matches = true;
        assert(vm_schema_runtime_check(array_type, raw_array, &matches) == SCHEMA_OK && !matches);
        release(raw_array); release(raw_endpoint);
        Value *foreign_array = value_sequence(V_ARRAY, &foreign_endpoint, 1); assert(foreign_array);
        assert(vm_schema_runtime_check(array_type, foreign_array, &matches) == SCHEMA_OK && !matches);
        release(foreign_array); vm_schema_handle_release(array_type); release(wrapped);
        Value *args[] = {send_endpoint, bytes};
        VMTaskId send = vm_worker_group_add(group, sender, args, UINT64_MAX, &error);
        VMTaskId receive = vm_worker_group_add(group, receiver, &receive_endpoint, UINT64_MAX, &error);
        assert(send.slot && receive.slot && vm_worker_service_bind(service, send_token, send));
        assert(vm_worker_service_bind(service, receive_token, receive));
        assert(vm_worker_group_expect_completion(group, send) && vm_worker_group_expect_completion(group, receive));
        release(send_endpoint); release(receive_endpoint); release(bytes);
        if (mode == 1) assert(vm_worker_service_close(service, 0));
        assert(vm_worker_group_start(group));
        if (mode >= 3) {
            assert(vm_worker_group_pump(group, 0, 100));
            assert(vm_worker_group_status(group, send) == TASK_WAITING);
            assert(vm_worker_group_status(group, receive) == TASK_WAITING);
            if (mode == 4) vm_worker_service_source_poll(service);
            vm_worker_group_stop(group);
            vm_worker_service_source_poll(service);
        }
        for (size_t turn = 0; turn < 100 && !vm_worker_group_done(group); turn++) {
            assert(vm_worker_group_pump(group, 0, 3));
            vm_worker_service_source_poll(service);
            if (mode == 2 && vm_worker_group_status(group, send) == TASK_COMPLETED)
                assert(vm_worker_service_close(service, 0));
        }
        assert(vm_worker_group_done(group));
        if (mode >= 3) {
            assert(vm_worker_group_status(group, send) == TASK_CANCELLED);
            assert(vm_worker_group_status(group, receive) == TASK_CANCELLED);
            assert(!vm_worker_group_result(group, send) && !vm_worker_group_result(group, receive));
        }
        if (mode < 3) {
            assert(!vm_worker_group_failed(group));
            Value *sent = vm_worker_group_result(group, send), *received = vm_worker_group_result(group, receive);
            assert(sent && value_schema(sent) && sent->kind == V_VARIANT);
            assert(!strcmp(sent->as.named.name, mode ? "Error" : "Ok"));
            assert(received && received->kind == V_BOOL && received->as.boolean == !mode);
        }
        VMServiceOutcome outcome;
        while (vm_worker_service_next(service, &outcome)) {
            if (outcome.receive && outcome.message.id) assert(vm_worker_service_release(service, 0, outcome.message));
        }
        assert(vm_worker_service_destroy(service));
        vm_worker_group_destroy(group);
    }
    release(foreign_endpoint); vm_schema_handle_release(foreign_type); free_program(&foreign_program);
    vm_schema_handle_release(endpoint_type);
    puts("typed saved worker source: async calls, admission, checked recovery and ownership passed");
}

static void worker_snapshot(Program *program, const uint8_t *bytes, size_t length, bool generic)
{
    VM vm = {.program = program};
    Value *root = execute(&vm, program_function(program, "main"), NULL);
    assert(root && !vm.error && value_schema(root));
    char *params[] = {"input"};
    Instruction ins[] = {{.op = OP_LOAD, .name = "input"},
        {.op = OP_CALL, .name = "print", .arity = 1}, {.op = OP_RETURN}};
    Function bridge = {.name = "bridge", .params = params, .param_count = 1, .ins = ins, .ins_count = 3};
    Program bridge_program = {.functions = &bridge, .count = 1};
    VM bridge_vm = {.program = &bridge_program};
    const char *error = NULL;
    VMWorkerGroup *groups[] = {vm_worker_group_create(&bridge_vm, 2, 1, &error),
                               vm_worker_group_create(&vm, 1, 1, &error)};
    assert(groups[0] && groups[1]);
    Value *input = value_bool(true);
    VMTaskId send = vm_worker_group_add(groups[0], &bridge, &input, UINT64_MAX, &error);
    VMTaskId receive = vm_worker_group_add(groups[0], &bridge, &input, UINT64_MAX, &error);
    assert(send.slot && receive.slot);
    assert(vm_worker_group_expect_completion(groups[0], send));
    assert(vm_worker_group_expect_completion(groups[0], receive));
    assert(vm_worker_group_start(groups[0]) && vm_worker_group_pump(groups[0], 0, 100));
    VMOperationId send_op, receive_op;
    Value *borrowed;
    assert(vm_worker_group_pending(groups[0], send, &send_op, &borrowed));
    assert(vm_worker_group_pending(groups[0], receive, &receive_op, &borrowed));
    VMWorkerQueueLimits limit = {1, 1, 1, 1048576};
    VMWorkerQueueSchema schema = {value_schema(root), 256, 65536};
    VMWorkerService *service = vm_worker_service_create_configured(groups, 2, 2, &limit, &schema, 1);
    assert(service && vm_worker_service_send_value(service, 0, 0, send_op, root));
    assert(vm_worker_service_receive_value(service, 0, 0, receive_op));
    for (size_t i = 0; i < 4; i++) {
        vm_worker_service_poll(service);
        assert(vm_worker_group_pump(groups[0], 0, 100));
    }
    VMServiceOutcome outcome;
    VMQueueTicket message = {0};
    while (vm_worker_service_next(service, &outcome)) if (outcome.receive) message = outcome.message;
    assert(message.id);
    Function *handler = program_function(program, generic ? "snapshot_forward" : "handler");
    assert(handler);
    assert(!vm_worker_service_dispatch_received(service, 0, message, 1,
        program_function(program, "wrong_handler"), UINT64_MAX, &error).slot && error);
    assert(!vm_worker_service_dispatch_received(service, 0, message, 1,
        program_function(program, "main"), UINT64_MAX, &error).slot && error);
    Value *admission_value = NULL;
    assert(vm_worker_service_value(service, 0, message, &admission_value));
    size_t admission_refs = admission_value->refs;
    VMQueueUsage admission_usage = vm_worker_service_usage(service, 0);
    assert(!vm_worker_service_dispatch_received(service, 0, message, 1,
        program_function(program, "snapshot_forward"), UINT64_MAX, &error).slot && error);
    program->verified_typed = false;
    assert(!vm_worker_service_dispatch_received(service, 0, message, 1, handler, UINT64_MAX, &error).slot && error);
    program->verified_typed = true;
    assert(admission_value->refs == admission_refs);
    VMQueueUsage rejected_usage = vm_worker_service_usage(service, 0);
    assert(rejected_usage.bytes == admission_usage.bytes && rejected_usage.messages == admission_usage.messages &&
        rejected_usage.receivers == admission_usage.receivers && rejected_usage.buffered == admission_usage.buffered);
    Program other = {0};
    assert(decode(bytes, length, &other, &error) && verify(&other, &error));
    assert(!vm_worker_service_dispatch_received(service, 0, message, 1,
        program_function(&other, "handler"), UINT64_MAX, &error).slot && error);
    if (generic) {
        VMSchemaCall *foreign_call = NULL;
        size_t index = (size_t)(program_function(&other, "main") - other.functions);
        assert(vm_schema_call_create(other.schema_owner, (uint32_t)index, NULL, 0, &foreign_call) == SCHEMA_OK);
        VMSchemaHandle *foreign_type = vm_schema_call_result(foreign_call);
        assert(!vm_worker_service_dispatch_received_typed(service, 0, message, 1, handler,
            &foreign_type, 1, UINT64_MAX, &error).slot);
        vm_schema_call_release(foreign_call);
    }
    VM other_vm = {.program = &other};
    VMWorkerGroup *foreign_group = vm_worker_group_create(&other_vm, 1, 1, &error);
    assert(foreign_group);
    /* A matching function spelling from a distinct artifact is not queue identity. */
    VMWorkerQueue *foreign_queue = vm_worker_queue_create_typed(1, 1, 1, 1048576, value_schema(root), 256, 65536);
    VMQueueTicket ticket, waiter, lease;
    assert(vm_worker_queue_send_value(foreign_queue, root, &ticket) == QUEUE_COMMITTED);
    assert(!vm_worker_group_add_received(foreign_group, foreign_queue, ticket,
        program_function(&other, "handler"), UINT64_MAX, &error).slot);
    assert(vm_worker_queue_receive(foreign_queue, &waiter) == QUEUE_RECEIVED);
    assert(vm_worker_queue_receive_status(foreign_queue, waiter, &lease) == QUEUE_RECEIVED);
    assert(!vm_worker_group_add_received(foreign_group, foreign_queue, lease,
        program_function(&other, "handler"), UINT64_MAX, &error).slot);
    VMWorkerGroup *phantom_group = vm_worker_group_create(&vm, 1, 1, &error);
    assert(phantom_group);
    VMSchemaCall *phantom_call = NULL;
    size_t phantom_index = (size_t)(program_function(program, "wrong_handler") - program->functions);
    assert(vm_schema_call_create(program->schema_owner, (uint32_t)phantom_index, NULL, 0, &phantom_call) == SCHEMA_OK);
    VMSchemaHandle *phantom_types[] = {value_schema(root), vm_schema_call_parameter(phantom_call, 0)};
    VMTaskId phantom_task = vm_worker_group_add_received_typed(phantom_group, foreign_queue, lease,
        program_function(program, "phantom_handler"), phantom_types, 2, UINT64_MAX, &error);
    assert(phantom_task.slot && !error);
    vm_schema_call_release(phantom_call); /* U is not held by the received payload. */
    phantom_types[0] = phantom_types[1] = NULL;
    assert(vm_worker_group_expect_completion(phantom_group, phantom_task));
    vm_worker_group_destroy(foreign_group); vm_worker_queue_destroy(foreign_queue); free_program(&other);
    assert(vm_worker_group_start(phantom_group));
    for (size_t turn = 0; turn < 100 && !vm_worker_group_done(phantom_group); turn++)
        assert(vm_worker_group_pump(phantom_group, 0, 100));
    assert(vm_worker_group_status(phantom_group, phantom_task) == TASK_COMPLETED);
    assert(value_equal(vm_worker_group_result(phantom_group, phantom_task), root) == VALUE_EQUAL);
    vm_worker_group_destroy(phantom_group);
    /* Empty arrays match either runtime element check, but declared queue types
     * must still be exact. A discarded or released message never admits work. */
    Function *nat_handler = program_function(program, "array_nat");
    Function *str_handler = program_function(program, "array_str");
    size_t nat_index = (size_t)(nat_handler - program->functions);
    VMSchemaCall *nat_call = NULL;
    assert(vm_schema_call_create(program->schema_owner, (uint32_t)nat_index, NULL, 0, &nat_call) == SCHEMA_OK);
    VMWorkerQueue *empty_queue = vm_worker_queue_create_typed(1, 1, 1, 4096,
        vm_schema_call_parameter(nat_call, 0), 16, 128);
    vm_schema_call_release(nat_call);
    Value *empty = value_sequence(V_ARRAY, NULL, 0);
    assert(empty && empty_queue);
    VMWorkerGroup *empty_group = vm_worker_group_create(&vm, 1, 1, &error);
    assert(empty_group);
    assert(vm_worker_queue_send_value(empty_queue, empty, &ticket) == QUEUE_COMMITTED);
    vm_worker_queue_abort(empty_queue);
    assert(vm_worker_queue_discarded(empty_queue, &lease));
    assert(!vm_worker_group_add_received(empty_group, empty_queue, lease, nat_handler, 1, &error).slot);
    vm_worker_queue_destroy(empty_queue);
    assert(vm_schema_call_create(program->schema_owner, (uint32_t)nat_index, NULL, 0, &nat_call) == SCHEMA_OK);
    empty_queue = vm_worker_queue_create_typed(1, 1, 1, 4096, vm_schema_call_parameter(nat_call, 0), 16, 128);
    vm_schema_call_release(nat_call);
    assert(vm_worker_queue_send_value(empty_queue, empty, &ticket) == QUEUE_COMMITTED);
    assert(vm_worker_queue_receive(empty_queue, &waiter) == QUEUE_RECEIVED);
    assert(vm_worker_queue_receive_status(empty_queue, waiter, &lease) == QUEUE_RECEIVED);
    assert(!vm_worker_group_add_received(empty_group, empty_queue, lease, str_handler, 1, &error).slot);
    VMSchemaCall *deadline_call = NULL;
    assert(vm_schema_call_create(program->schema_owner, (uint32_t)nat_index, NULL, 0, &deadline_call) == SCHEMA_OK);
    VMSchemaHandle *deadline_type = vm_schema_call_parameter(deadline_call, 0);
    VMTaskId deadline_task = generic
        ? vm_worker_group_add_received_typed(empty_group, empty_queue, lease,
            program_function(program, "snapshot_forward"), &deadline_type, 1, 1, &error)
        : vm_worker_group_add_received(empty_group, empty_queue, lease, nat_handler, 1, &error);
    vm_schema_call_release(deadline_call);
    assert(deadline_task.slot == 1 && !error);
    assert(vm_worker_queue_finish_receive(empty_queue, waiter));
    assert(vm_worker_queue_finish_send(empty_queue, ticket));
    assert(vm_worker_queue_release(empty_queue, lease));
    assert(!vm_worker_group_add_received(groups[1], empty_queue, lease, nat_handler, 1, &error).slot);
    assert(vm_worker_queue_usage(empty_queue).bytes > 0);
    assert(vm_worker_group_start(empty_group) && vm_worker_group_pump(empty_group, 1, 100));
    assert(vm_worker_group_status(empty_group, deadline_task) == TASK_CANCELLED);
    assert(!vm_worker_queue_usage(empty_queue).bytes);
    vm_worker_group_destroy(empty_group); vm_worker_queue_destroy(empty_queue); release(empty);
    VMSchemaHandle *arguments[] = {value_schema(root), value_schema(root)};
    if (generic) {
        assert(!vm_worker_service_dispatch_received_typed(service, 0, message, 1, handler,
            NULL, 1, UINT64_MAX, &error).slot);
        assert(!vm_worker_service_dispatch_received_typed(service, 0, message, 1, handler,
            arguments, 2, UINT64_MAX, &error).slot);
        VMSchemaCall *wrong_call = NULL;
        size_t index = (size_t)(program_function(program, "wrong_handler") - program->functions);
        assert(vm_schema_call_create(program->schema_owner, (uint32_t)index, NULL, 0, &wrong_call) == SCHEMA_OK);
        VMSchemaHandle *wrong_type = vm_schema_call_parameter(wrong_call, 0);
        assert(!vm_worker_service_dispatch_received_typed(service, 0, message, 1, handler,
            &wrong_type, 1, UINT64_MAX, &error).slot);
        vm_schema_call_release(wrong_call);
        assert(admission_value->refs == admission_refs);
        assert(vm_worker_service_usage(service, 0).bytes == admission_usage.bytes);
    }
    VMTaskId task = generic
        ? vm_worker_service_dispatch_received_typed(service, 0, message, 1, handler, arguments, 1, UINT64_MAX, &error)
        : vm_worker_service_dispatch_received(service, 0, message, 1, handler, UINT64_MAX, &error);
    assert(task.slot == 1 && !error); /* Rejections consumed no worker capacity. */
    assert(vm_worker_group_expect_completion(groups[1], task));
    assert(vm_worker_service_release(service, 0, message));
    assert(vm_worker_service_usage(service, 0).bytes > 0);
    assert(vm_worker_service_destroy(service));
    release(root);
    assert(vm_worker_group_start(groups[1]));
    for (size_t i = 0; i < 100 && !vm_worker_group_done(groups[1]); i++)
        assert(vm_worker_group_pump(groups[1], 0, 100));
    assert(vm_worker_group_status(groups[1], task) == TASK_COMPLETED && !vm_worker_group_failed(groups[1]));
    Value *result = vm_worker_group_result(groups[1], task);
    assert(result && value_snapshot(result) && result->kind == V_RECORD);
    Value *escaped = retain(result->as.named.values[0]);
    Buffer before = {0}, after = {0}; assert(render(&before, escaped, false));
    for (size_t i = 0; i < 2; i++) vm_worker_group_destroy(groups[i]);
    free_program(program);
    assert(render(&after, escaped, false));
    assert(before.length == after.length && !memcmp(before.data, after.data, before.length));
    release(escaped); free(before.data); free(after.data);
    puts("typed saved worker snapshot: ok");
}

static void conversion_contracts(Program *program, const uint8_t *bytes, size_t length)
{
    VM vm = {.program = program};
    Value *root = execute(&vm, program_function(program, "main"), NULL);
    assert(root && !vm.error && root->kind == V_RECORD && root->as.named.count == 4);
    Value *original = root->as.named.values[0], *converted = root->as.named.values[1];
    Value *phantom = root->as.named.values[2], *widened = root->as.named.values[3];
    assert(original != converted && phantom != widened);
    assert(value_equal(original, converted) == VALUE_EQUAL && value_equal(phantom, widened) == VALUE_EQUAL);
    bool same = true;
    assert(vm_schema_handle_equal(value_schema(original), value_schema(converted), &same) == SCHEMA_OK && !same);
    assert(vm_schema_handle_equal(value_schema(phantom), value_schema(widened), &same) == SCHEMA_OK && !same);
    Value *old_child = original->as.named.values[0], *new_child = converted->as.named.values[0];
    assert(old_child != new_child && value_schema(old_child) && value_schema(new_child));
    Value *number = old_child->as.named.values[0];
    assert(number->kind == V_NAT && new_child->as.named.values[0] == number);
    assert(phantom->as.named.values[0] == widened->as.named.values[0]);
    Value *out = NULL;
    assert(vm_schema_convert(value_schema(converted), value_schema(original), converted, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_convert(value_schema(original), value_schema(converted), converted, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_convert(value_schema(original), value_schema(original), original, &out) == SCHEMA_OK && out == original);
    release(out); out = NULL;
    Value *raw = named_value(V_RECORD, original->as.named.name, original->as.named.names, original->as.named.values, 1);
    assert(raw && vm_schema_convert(value_schema(original), value_schema(converted), raw, &out) == SCHEMA_INVALID && !out);
    release(raw);
    Program other = {0}; const char *error = NULL;
    assert(decode(bytes, length, &other, &error) && verify(&other, &error));
    VM other_vm = {.program = &other};
    Value *foreign = execute(&other_vm, program_function(&other, "main"), NULL); assert(foreign);
    assert(vm_schema_convert(value_schema(original), value_schema(foreign->as.named.values[1]), original, &out) == SCHEMA_INVALID && !out);
    release(foreign); free_program(&other);
    Value *integer = value_big(V_INT, &number->as.integer), *int_child = NULL, *int_outer = NULL;
    assert(integer && vm_schema_record_create(value_schema(new_child), &integer, 1, &int_child) == SCHEMA_OK);
    assert(vm_schema_record_create(value_schema(converted), &int_child, 1, &int_outer) == SCHEMA_OK);
    assert(value_equal(converted, int_outer) != VALUE_EQUAL);
    /* Records retain the established uncached lookup path; numeric fields retain
     * their cached hash domain, including Nat/Int representation distinctions. */
    for (size_t numeric = 0; numeric < 2; numeric++) {
        Value *keys[64], *items[128]; keys[0] = numeric ? number : original;
        Value *key = numeric ? new_child->as.named.values[0] : converted;
        for (size_t i = 1; i < 64; i++) { keys[i] = value_size(i + 2); assert(keys[i]); }
        for (size_t i = 0; i < 64; i++) { items[2*i] = keys[i]; items[2*i+1] = number; }
        Value *map = value_sequence(V_MAP, items, 128), *set = value_sequence(V_SET, keys, 64);
        assert(map && set && !map->as.sequence.index && !set->as.sequence.index);
        for (size_t i = 0; i < 9; i++)
            assert(value_collection_find(map, key) == 0 && value_collection_find(set, key) == 0);
        assert(!!map->as.sequence.index == !!numeric && !!set->as.sequence.index == !!numeric);
        if (numeric) assert(value_collection_find(map, integer) == SIZE_MAX && value_collection_find(set, integer) == SIZE_MAX);
        release(map); release(set);
        for (size_t i = 1; i < 64; i++) release(keys[i]);
    }
    release(integer); release(int_child); release(int_outer);
    Buffer before = {0}, after = {0};
    assert(render(&before, original, false) && render(&after, converted, false));
    assert(before.length == after.length && !memcmp(before.data, after.data, before.length));
    free(before.data); free(after.data);
    retain(new_child); free_program(program); release(root);
    assert(value_schema(new_child) && new_child->as.named.values[0]->kind == V_NAT);
    release(new_child);
    puts("typed conversions: aliases, nested identity, numeric representation, lookup and lifetime passed");
}

static void array_contracts(Program *program)
{
    VM vm = {.program = program};
    Value *root = execute(&vm, program_function(program, "main"), NULL);
    assert(root && !vm.error && root->kind == V_RECORD && root->as.named.count == 3);
    Value *original = root->as.named.values[0], *converted = root->as.named.values[1];
    Value *child = root->as.named.values[2];
    assert(original->kind == V_ARRAY && converted->kind == V_ARRAY && original != converted);
    assert(original->as.sequence.count == 2 && converted->as.sequence.count == 2);
    assert(value_equal(original, converted) == VALUE_EQUAL);
    Value *old = original->as.sequence.items[0], *next = converted->as.sequence.items[0];
    bool same = true;
    assert(vm_schema_handle_equal(value_schema(old), value_schema(next), &same) == SCHEMA_OK && !same);
    assert(vm_schema_handle_equal(value_schema(child), value_schema(next), &same) == SCHEMA_OK && same);
    assert(old->as.named.values[0] == next->as.named.values[0] && next->as.named.values[0]->kind == V_NAT);
    retain(child); free_program(program); release(root);
    assert(vm_schema_runtime_check(value_schema(child), child, &same) == SCHEMA_OK && same);
    release(child);
    puts("typed arrays: aliases, conversion, extraction and retained identity passed");
}

static void map_set_contracts(Program *program)
{
    VM vm = {.program = program};
    Value *root = execute(&vm, program_function(program, "main"), NULL);
    assert(root && !vm.error && root->kind == V_RECORD && root->as.named.count == 8);
    Value **v = root->as.named.values;
    assert(v[0]->kind == V_MAP && v[1]->kind == V_MAP && v[2]->kind == V_MAP);
    assert(v[3]->kind == V_SET && v[4]->kind == V_SET);
    assert(v[0]->as.sequence.count == 2 && v[1]->as.sequence.count == 2 && v[2]->as.sequence.count == 2);
    assert(v[3]->as.sequence.count == 1 && v[4]->as.sequence.count == 1);
    assert(value_equal(v[0], v[1]) == VALUE_EQUAL && value_equal(v[3], v[4]) == VALUE_EQUAL);
    assert(value_equal(v[1], v[2]) == VALUE_UNEQUAL);
    Value *old_key = v[0]->as.sequence.items[0], *new_key = v[1]->as.sequence.items[0];
    bool equal = true;
    assert(vm_schema_handle_equal(value_schema(old_key), value_schema(new_key), &equal) == SCHEMA_OK && !equal);
    assert(old_key->as.named.values[0] == new_key->as.named.values[0]);
    assert(v[5] == v[2]->as.sequence.items[1] && value_schema(v[5]));
    assert(vm_schema_handle_equal(value_schema(new_key), value_schema(v[5]), &equal) == SCHEMA_OK && equal);
    Value *three = value_size(3); assert(three);
    assert(value_equal(v[5]->as.named.values[0], three) == VALUE_EQUAL); release(three);
    assert(v[6]->kind == V_BOOL && v[6]->as.boolean && v[7]->kind == V_BOOL && !v[7]->as.boolean);
    Value *child = retain(v[5]); free_program(program); release(root);
    assert(vm_schema_runtime_check(value_schema(child), child, &equal) == SCHEMA_OK && equal);
    release(child);
    puts("typed map/set: retained aliases, replacement, lookup, identity and lifetime passed");
}

static void variant_contracts(Program *program)
{
    VM vm = {.program = program};
    Value *root = execute(&vm, program_function(program, "main"), NULL);
    assert(root && !vm.error && root->kind == V_RECORD && root->as.named.count == 4);
    Value *original = root->as.named.values[0], *widened = root->as.named.values[1];
    Value *child = root->as.named.values[2], *empty = root->as.named.values[3];
    assert(original->kind == V_VARIANT && widened->kind == V_VARIANT && empty->kind == V_VARIANT);
    assert(original != widened && original->as.named.count == 1 && widened->as.named.count == 1);
    assert(!strcmp(original->as.named.name, "Item") && !strcmp(empty->as.named.name, "Empty") && !empty->as.named.count);
    assert(value_equal(original, widened) == VALUE_EQUAL);
    bool equal = true;
    assert(vm_schema_handle_equal(value_schema(original), value_schema(widened), &equal) == SCHEMA_OK && !equal);
    assert(child == widened->as.named.values[0] && value_schema(child));
    Value *old_child = original->as.named.values[0];
    assert(old_child != child && old_child->as.named.values[0] == child->as.named.values[0]);
    assert(child->as.named.values[0]->kind == V_NAT);
    assert(vm_schema_variant_match(value_schema(widened), 1, widened, &equal) == SCHEMA_OK && equal);
    assert(vm_schema_variant_match(value_schema(widened), 0, widened, &equal) == SCHEMA_OK && !equal);
    assert(vm_schema_variant_match(value_schema(original), 1, widened, &equal) == SCHEMA_INVALID && !equal);
    Value *raw = named_value(V_VARIANT, "Item", NULL, &child, 1), *out = NULL; assert(raw);
    assert(vm_schema_runtime_check(value_schema(widened), raw, &equal) == SCHEMA_OK && !equal);
    assert(vm_schema_variant_match(value_schema(widened), 1, raw, &equal) == SCHEMA_INVALID && !equal);
    assert(vm_schema_convert(value_schema(widened), value_schema(original), widened, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_variant_create(value_schema(widened), 1, &old_child, 1, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_variant_create(value_schema(widened), 9, NULL, 0, &out) == SCHEMA_INVALID && !out);
    release(raw);
    retain(child); retain(empty); free_program(program); release(root);
    assert(vm_schema_runtime_check(value_schema(child), child, &equal) == SCHEMA_OK && equal);
    assert(vm_schema_variant_match(value_schema(empty), 0, empty, &equal) == SCHEMA_OK && equal);
    release(child); release(empty);
    puts("typed variants: generic identity, nested conversion, matching and lifetime passed");
}

static void core_enum_contracts(Program *program, const uint8_t *bytes, size_t length, bool nominal_error, bool branch_value)
{
    VM vm = {.program = program};
    Value *root = execute(&vm, program_function(program, "main"), NULL);
    assert(root && !vm.error && root->kind == V_RECORD && root->as.named.count == 6);
    Value **values = root->as.named.values;
    const char *names[] = {"Some", "Some", "Ok", "Error", "None"};
    for (size_t i = 0; i < 5; i++) {
        assert(values[i]->kind == V_VARIANT && value_schema(values[i]));
        assert(!strcmp(values[i]->as.named.name, names[i]));
        VMSchemaHandle *type = value_schema(values[i]);
        const VMSchemaRecord *declaration = vm_schema_record(vm_schema_handle_owner(type), vm_schema_handle_target(type));
        assert(declaration && declaration->package == SCHEMA_TOOLCHAIN);
        assert(!strcmp(declaration->module, "core.panack"));
        assert(!strcmp(declaration->name, i == 2 || i == 3 ? "Result" : "Option"));
    }
    assert(!values[4]->as.named.count);
    Value *problem = values[3]->as.named.values[0];
    if (nominal_error) {
        bool same = false;
        assert(problem->kind == V_RECORD && value_schema(problem));
        assert(vm_schema_handle_equal(value_schema(problem), value_schema(values[5]), &same) == SCHEMA_OK && same);
        assert(problem->as.named.values[0]->kind == V_NAT);
    } else assert(problem->kind == V_STR);
    assert(values[0] != values[1] && value_equal(values[0], values[1]) == VALUE_EQUAL);
    bool equal = true;
    assert(vm_schema_handle_equal(value_schema(values[0]), value_schema(values[1]), &equal) == SCHEMA_OK && !equal);
    Value *widened_child = values[1]->as.named.values[0];
    if (branch_value) {
        assert(values[5] != widened_child);
        assert(value_equal(values[5], widened_child) == VALUE_EQUAL);
        assert(vm_schema_handle_equal(value_schema(values[5]), value_schema(widened_child), &equal) == SCHEMA_OK && equal);
    } else {
        assert(values[5] == widened_child);
        assert(values[0]->as.named.values[0]->as.named.values[0] == values[5]->as.named.values[0]);
    }
    assert(values[5]->as.named.values[0]->kind == V_NAT);
    assert(vm_schema_runtime_check(value_schema(values[1]), values[2], &equal) == SCHEMA_OK && !equal);
    Program other = {0}; const char *error = NULL;
    assert(decode(bytes, length, &other, &error) && verify(&other, &error));
    VM other_vm = {.program = &other};
    Value *foreign = execute(&other_vm, program_function(&other, "main"), NULL); assert(foreign && !other_vm.error);
    assert(vm_schema_runtime_check(value_schema(values[0]), foreign->as.named.values[0], &equal) == SCHEMA_OK && !equal);
    release(foreign); free_program(&other);
    Value *child = retain(values[5]), *empty = retain(values[4]);
    free_program(program); release(root);
    assert(vm_schema_runtime_check(value_schema(child), child, &equal) == SCHEMA_OK && equal);
    assert(vm_schema_variant_match(value_schema(empty), 0, empty, &equal) == SCHEMA_OK && equal);
    release(child); release(empty);
    puts("typed core enums: canonical metadata, aliases, universe isolation and lifetime passed");
}

static void callable_maximum_arity(void)
{
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 0, 65}};
    uint32_t arguments[65] = {0}, parameters[128] = {0}, binders[] = {0, 0, 0};
    VMSchemaInput input = {NULL, 0, types, 2, arguments, 65, NULL, 0, binders, 3};
    VMSchemaFunction contracts[] = {{0, 0, 0, 64, 0, SCHEMA_PURE},
        {1, 1, 64, 0, 1, SCHEMA_PURE}, {2, 2, 64, 64, 0, SCHEMA_PURE}};
    VMSchemaFunctions signatures = {contracts, 3, parameters, 128};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &signatures, &status);
    assert(owner && status == SCHEMA_OK);
    VMSchemaHandle *type = NULL;
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &type) == SCHEMA_OK);
    assert(vm_schema_handle_arity(type) == 65 && vm_schema_handle_argument(type, 64));
    char parameter_names[64][16], *names[64];
    Instruction entry_code[67] = {{.op = OP_TYPED_FUNCTION, .name = "target", .target = 1}};
    for (size_t i = 0; i < 64; i++) {
        snprintf(parameter_names[i], sizeof(parameter_names[i]), "argument%zu", i);
        names[i] = parameter_names[i];
        entry_code[i + 1] = (Instruction){.op = OP_LOAD, .name = names[i]};
    }
    entry_code[65] = (Instruction){.op = OP_CALL_VALUE, .arity = 64};
    entry_code[66] = (Instruction){.op = OP_RETURN};
    Instruction main_code[] = {{.op = OP_TYPED_FUNCTION, .name = "target", .target = 1}, {.op = OP_RETURN}};
    Instruction target_code[] = {{.op = OP_LOAD, .name = names[63]}, {.op = OP_RETURN}};
    Function functions[] = {
        {.name = "entry", .pure = true, .param_count = 64, .params = names, .ins = entry_code, .ins_count = 67},
        {.name = "main", .pure = true, .ins = main_code, .ins_count = 2},
        {.name = "target", .pure = true, .param_count = 64, .params = names, .ins = target_code, .ins_count = 2}};
    Program program = {.functions = functions, .count = 3, .schema_owner = owner, .typed_version = 10};
    const char *error = NULL; assert(verify(&program, &error));
    VM vm = {.program = &program};
    Value *reference = execute(&vm, &functions[1], NULL);
    assert(reference && !vm.error && vm_resolve_callable(&vm, reference, 64).function == &functions[2]);
    assert(!vm_resolve_callable(&vm, reference, 65).function);
    Value *values[64];
    for (size_t i = 0; i < 64; i++) { values[i] = value_size(i); assert(values[i]); }
    Value *result = execute(&vm, &functions[0], values);
    assert(result && !vm.error && value_equal(result, values[63]) == VALUE_EQUAL);
    for (size_t i = 0; i < 64; i++) release(values[i]);
    release(result); release(reference); vm_schema_handle_release(type);
    vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void callable_contracts(void)
{
    callable_maximum_arity();
    TypedCallableFixture f, foreign;
    assert(typed_callable_fixture_init(&f) && typed_callable_fixture_init(&foreign));
    size_t initial_charge = vm_schema_budget_used(f.budget);
    TypedCallableFixture limited; assert(typed_callable_fixture_init_limit(&limited, initial_charge));
    Value *limited_value = NULL;
    assert(vm_schema_callable_create(limited.pure, 3, "pure_fn", &limited_value) == SCHEMA_LIMIT && !limited_value);
    assert(vm_schema_budget_used(limited.budget) == initial_charge);
    typed_callable_fixture_destroy(&limited);
    VM vm = {.program = &f.program}, other = {.program = &foreign.program};
    Value *function = execute(&vm, &f.functions[1], NULL);
    Value *foreign_function = execute(&other, &foreign.functions[1], NULL);
    assert(function && function->kind == V_CLOSURE && value_schema(function) && function->key_forbidden);
    assert(foreign_function && !vm.error && !other.error);
    bool matches = false;
    assert(vm_schema_runtime_check(f.pure, function, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.pure, foreign_function, &matches) == SCHEMA_OK && !matches);
    assert(vm_resolve_callable(&vm, function, 1).function == &f.functions[3]);
    assert(!vm_resolve_callable(&vm, function, 0).function);
    assert(!vm_resolve_callable(&vm, foreign_function, 1).function);
    assert(!vm_callable_valid(&vm, (VMCallable){&f.functions[3], NULL}, 1));
    CaptureCheck capture;
    Value *raw = value_closure("pure_fn", NULL, 0, &capture);
    Value *text = value_data(V_STR, (const uint8_t *)"pure_fn", 7);
    assert(raw && text && !vm_resolve_callable(&vm, raw, 1).function && !vm_resolve_callable(&vm, text, 1).function);
    assert(vm_schema_runtime_check(f.pure, raw, &matches) == SCHEMA_OK && !matches);
    Value *rejected = NULL;
    assert(vm_schema_callable_create(f.wrong, 3, "pure_fn", &rejected) == SCHEMA_INVALID && !rejected);
    assert(vm_schema_callable_create(f.pure, 2, "ordinary", &rejected) == SCHEMA_INVALID && !rejected);
    assert(vm_schema_callable_create(f.pure, 0, "async_fn", &rejected) == SCHEMA_INVALID && !rejected);
    Value *widened = NULL;
    assert(vm_schema_convert(f.pure, f.ordinary, function, &widened) == SCHEMA_OK && widened != function);
    assert(vm_schema_runtime_check(f.ordinary, widened, &matches) == SCHEMA_OK && matches);
    assert(vm_resolve_callable(&vm, widened, 1).function == &f.functions[3]);
    assert(vm_schema_convert(f.ordinary, f.pure, widened, &rejected) == SCHEMA_INVALID && !rejected);
    assert(vm_schema_convert(f.pure, f.wrong, function, &rejected) == SCHEMA_INVALID && !rejected);
    assert(vm_schema_convert(f.pure, f.async, function, &rejected) == SCHEMA_INVALID && !rejected);
    Value *array = value_sequence(V_ARRAY, &function, 1), *empty = value_sequence(V_ARRAY, NULL, 0), *none = NULL;
    assert(array && empty && vm_schema_variant_create(f.option, 0, NULL, 0, &none) == SCHEMA_OK);
    assert(vm_schema_runtime_check(f.array, array, &matches) == SCHEMA_OK && matches);
    Value *set = value_sequence(V_SET, NULL, 0), *map = value_sequence(V_MAP, NULL, 0);
    Value *key_args[] = {set, function, text};
    assert(set && map && !builtin_call(&vm, "set_add", key_args) && vm.error);
    vm.error = NULL; key_args[0] = map; key_args[1] = array;
    assert(!builtin_call(&vm, "map_put", key_args) && vm.error);
    vm.error = NULL; release(set); release(map);
    VMSnapshotBudget *snapshots = vm_snapshot_budget_create(65536, 16, 128); assert(snapshots);
    Value *copy = NULL;
    assert(vm_snapshot_create(snapshots, f.pure, function, &copy) == SNAPSHOT_INVALID && !copy);
    assert(vm_snapshot_create(snapshots, f.array, array, &copy) == SNAPSHOT_INVALID && !copy);
    assert(vm_snapshot_create(snapshots, f.array, empty, &copy) == SNAPSHOT_INVALID && !copy);
    assert(vm_snapshot_create(snapshots, f.option, none, &copy) == SNAPSHOT_INVALID && !copy);
    Value *endpoint_none = NULL;
    assert(vm_schema_variant_create(f.endpoint_option, 0, NULL, 0, &endpoint_none) == SCHEMA_OK);
    assert(vm_snapshot_create(snapshots, f.endpoint_array, empty, &copy) == SNAPSHOT_INVALID && !copy);
    assert(vm_snapshot_create(snapshots, f.endpoint_option, endpoint_none, &copy) == SNAPSHOT_INVALID && !copy);
    release(endpoint_none);
    VMSchemaHandle *fixed_types[] = {f.fixed_callable, f.fixed_endpoint};
    for (size_t i = 0; i < 2; i++) {
        Value *unused = NULL;
        assert(vm_schema_variant_create(fixed_types[i], 0, NULL, 0, &unused) == SCHEMA_OK);
        assert(vm_snapshot_create(snapshots, fixed_types[i], unused, &copy) == SNAPSHOT_INVALID && !copy);
        release(unused);
    }
    assert(!vm_snapshot_budget_used(snapshots)); vm_snapshot_budget_release(snapshots);
    VMWorkerQueue *queue = vm_worker_queue_create_typed(1, 1, 1, 65536, f.array, 16, 128);
    assert(queue); VMQueueTicket ticket;
    assert(vm_worker_queue_send_value(queue, empty, &ticket) == QUEUE_INVALID);
    assert(!vm_worker_queue_usage(queue).bytes); vm_worker_queue_destroy(queue);
    Value *async = NULL, *number = value_size(7);
    assert(number && vm_schema_callable_create(f.async, 0, "async_fn", &async) == SCHEMA_OK);
    Value *args[] = {async, number};
    const char *error = NULL;
    size_t baseline = vm_schema_budget_used(f.budget);
    for (size_t stop = 0; stop <= 6; stop++) {
        VMExecution *execution = vm_execution_create_async(&vm, &f.functions[4], args, NULL, NULL, &error);
        assert(execution && !error);
        VMExecutionStatus state = vm_execution_advance(execution, stop);
        if (stop < 6) assert(state == VM_YIELDED);
        else assert(state == VM_COMPLETED && vm_execution_result(execution)->kind == V_NAT);
        assert(vm_execution_destroy(execution));
        assert(vm_schema_budget_used(f.budget) == baseline);
    }
    VMCallable resolved = vm_resolve_callable(&vm, async, 1);
    VMExecution *execution = vm_execution_create_callable_async(&vm, resolved, &number, 1, NULL, NULL, &error);
    assert(execution && vm_execution_advance(execution, 2) == VM_COMPLETED);
    assert(vm_execution_destroy(execution));
    assert(!vm_execution_create_callable_async(&vm, resolved, &text, 1, NULL, NULL, &error) && error);
    assert(!vm_execution_create_callable_async(&vm, (VMCallable){&f.functions[0], raw}, &number, 1, NULL, NULL, &error));
    assert(vm_schema_budget_used(f.budget) == baseline);
    vm_schema_budget_close(f.budget);
    assert(vm_schema_callable_create(f.pure, 3, "pure_fn", &rejected) == SCHEMA_CLOSED && !rejected);
    release(async); release(number); release(array); release(empty); release(none);
    release(raw); release(text); release(widened); release(foreign_function);
    typed_callable_fixture_destroy(&foreign); typed_callable_fixture_destroy(&f);
    /* The surviving callable owns its name and schema universe after teardown. */
    assert(!strcmp(function->as.named.name, "pure_fn") && vm_schema_handle_kind(value_schema(function)) == SCHEMA_CALLABLE);
    release(function);
    puts("typed callable native authority, lifetimes and snapshot exclusions passed");
}

static void direct_call_generic_cleanup(void)
{
    for (unsigned async = 0; async < 2; async++) {
        VMSchemaType types[] = {
            {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
            {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1}};
        uint32_t arguments[] = {0}, binders[] = {0, 0, 2, 0};
        VMSchemaInput input = {NULL, 0, types, 2, arguments, 1, NULL, 0, binders, 4};
        VMSchemaFunction contracts[] = {
            {0, 0, 0, 0, 0, async ? SCHEMA_ASYNC : SCHEMA_PURE},
            {1, 1, 0, 0, 0, SCHEMA_PURE},
            {2, 2, 0, 0, 0, async ? SCHEMA_ASYNC : SCHEMA_PURE},
            {3, 3, 0, 0, 0, async ? SCHEMA_ASYNC : SCHEMA_PURE}};
        VMSchemaFunctions signatures = {contracts, 4, NULL, 0};
        VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
        VMSchemaStatus status;
        VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &signatures, &status);
        assert(owner && status == SCHEMA_OK);
        uint32_t generics[] = {1, 0};
        Instruction entry_code[] = {
            {.op = async ? OP_TYPED_AWAIT_CALL : OP_TYPED_CALL, .name = "target",
             .count = 2, .type_arguments = generics}, {.op = OP_RETURN}};
        Instruction main_code[] = {{.op = OP_CONST}, {.op = OP_RETURN}};
        Instruction target_code[] = {{.op = OP_CONST}, {.op = OP_RETURN}};
        Instruction zero_code[] = {{.op = OP_CONST}, {.op = OP_RETURN}};
        Function functions[] = {
            {.name = "entry", .pure = !async, .is_async = async, .ins = entry_code, .ins_count = 2},
            {.name = "main", .pure = true, .ins = main_code, .ins_count = 2},
            {.name = "target", .pure = !async, .is_async = async, .ins = target_code, .ins_count = 2},
            {.name = "zero", .pure = !async, .is_async = async, .ins = zero_code, .ins_count = 2}};
        Program program = {.functions = functions, .count = 4, .schema_owner = owner, .typed_version = 10};
        const char *error = NULL; assert(verify(&program, &error));
        size_t baseline = vm_schema_budget_used(budget);
        /* The first expression allocates a handle: leaking its successful
         * resolution cannot hide behind an already retained fixture handle. */
        VMSchemaHandle *probe = NULL;
        assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &probe) == SCHEMA_OK);
        assert(vm_schema_budget_used(budget) > baseline);
        vm_schema_handle_release(probe);
        assert(vm_schema_budget_used(budget) == baseline);
        VM vm = {.program = &program};
        for (unsigned mode = 0; mode < 3; mode++) {
            /* Mutate only after verification to exercise runtime defence and
             * cleanup rather than rejection by the bytecode verifier. */
            generics[1] = mode == 0 ? UINT32_MAX : 0;
            entry_code[0].count = mode == 1 ? VM_SCHEMA_MAX_ARITY + 1 : 2;
            entry_code[0].type_arguments = mode == 2 ? NULL : generics;
            VMExecution *execution = async
                ? vm_execution_create_async(&vm, &functions[0], NULL, NULL, NULL, &error)
                : vm_execution_create(&vm, &functions[0], NULL, NULL, NULL, &error);
            assert(execution && !error);
            assert(vm_execution_advance(execution, 1) == VM_TRAPPED);
            assert(vm.error && strstr(vm.error, "typed call environment"));
            assert(vm_schema_budget_used(budget) == baseline);
            assert(vm_execution_destroy(execution));
            assert(vm_schema_budget_used(budget) == baseline);
            generics[1] = 0; entry_code[0].count = 2; entry_code[0].type_arguments = generics;
            execution = async
                ? vm_execution_create_async(&vm, &functions[0], NULL, NULL, NULL, &error)
                : vm_execution_create(&vm, &functions[0], NULL, NULL, NULL, &error);
            assert(execution && !error);
            assert(vm_execution_advance(execution, 4) == VM_COMPLETED && !vm.error);
            size_t result = SIZE_MAX;
            assert(value_index(vm_execution_result(execution), &result) && result == 0);
            assert(vm_execution_destroy(execution));
            assert(vm_schema_budget_used(budget) == baseline);
        }
        entry_code[0].name = "zero"; entry_code[0].count = 0; entry_code[0].type_arguments = NULL;
        error = NULL; assert(verify(&program, &error));
        VMExecution *execution = async
            ? vm_execution_create_async(&vm, &functions[0], NULL, NULL, NULL, &error)
            : vm_execution_create(&vm, &functions[0], NULL, NULL, NULL, &error);
        /* Stop after the callee returns. No idle reference may outlive
         * this advance, even when the pending caller is then cancelled. */
        assert(execution && !error);
        size_t entered = vm_schema_budget_used(budget);
        assert(vm_execution_advance(execution, 3) == VM_YIELDED);
        assert(vm_schema_budget_used(budget) == entered);
        assert(vm_schema_calls_begin(owner));
        vm_schema_calls_end(owner);
        assert(vm_execution_destroy(execution) && vm_schema_budget_used(budget) == baseline);
        execution = async
            ? vm_execution_create_async(&vm, &functions[0], NULL, NULL, NULL, &error)
            : vm_execution_create(&vm, &functions[0], NULL, NULL, NULL, &error);
        assert(execution && !error && vm_execution_advance(execution, 4) == VM_COMPLETED && !vm.error);
        assert(vm_execution_result(execution)->kind == V_NAT);
        assert(vm_execution_destroy(execution) && vm_schema_budget_used(budget) == baseline);
        vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(budget));
        vm_schema_budget_release(budget);
    }
}

static void closure_maximum_arity(void)
{
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 0, 1}};
    uint32_t arguments[] = {0}, parameters[64] = {0}, binders[] = {0, 0, 64};
    VMSchemaInput input = {NULL, 0, types, 2, arguments, 1, NULL, 0, binders, 3};
    VMSchemaFunction contracts[] = {{0, 0, 0, 0, 0, SCHEMA_PURE},
        {1, 1, 0, 0, 1, SCHEMA_PURE}, {2, 2, 0, 64, 0, SCHEMA_PURE}};
    VMSchemaFunctions signatures = {contracts, 3, parameters, 64};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_with_functions(budget, &input, &signatures, &status);
    assert(owner && status == SCHEMA_OK);
    char parameter_names[64][16], *names[64]; uint32_t generics[64] = {0};
    Instruction main_code[66] = {0};
    for (size_t i = 0; i < 64; i++) {
        snprintf(parameter_names[i], sizeof(parameter_names[i]), "captured%zu", i); names[i] = parameter_names[i];
        main_code[i] = (Instruction){.op = OP_CONST};
    }
    main_code[64] = (Instruction){.op = OP_TYPED_CLOSURE, .name = "target", .arity = 64,
        .count = 64, .type_arguments = generics, .target = 1};
    main_code[65] = (Instruction){.op = OP_RETURN};
    Instruction entry_code[] = {{.op = OP_CALL, .name = "main"}, {.op = OP_CALL_VALUE}, {.op = OP_RETURN}};
    Instruction target_code[] = {{.op = OP_LOAD, .name = names[63]}, {.op = OP_RETURN}};
    Function functions[] = {
        {.name = "entry", .pure = true, .ins = entry_code, .ins_count = 3},
        {.name = "main", .pure = true, .ins = main_code, .ins_count = 66},
        {.name = "target", .pure = true, .param_count = 64, .params = names, .ins = target_code, .ins_count = 2}};
    Program program = {.functions = functions, .count = 3, .schema_owner = owner, .typed_version = 10};
    const char *error = NULL; assert(verify(&program, &error));
    VM vm = {.program = &program};
    Value *closure = execute(&vm, &functions[1], NULL);
    assert(closure && !vm.error && closure->as.named.count == 64 && closure->as.named.schema_call);
    assert(vm_schema_call_generic(closure->as.named.schema_call, 63));
    assert(!vm_schema_call_generic(closure->as.named.schema_call, 64));
    assert(vm_resolve_callable(&vm, closure, 0).function == &functions[2]);
    Value *rejected = NULL;
    assert(vm_schema_closure_create(value_schema(closure), closure->as.named.schema_call, "target",
                                    closure->as.named.values, 65, &rejected) == SCHEMA_INVALID && !rejected);
    VMSchemaHandle *extra[65];
    for (size_t i = 0; i < 65; i++) extra[i] = vm_schema_call_generic(closure->as.named.schema_call, 0);
    VMSchemaCall *bad = NULL;
    assert(vm_schema_call_create(owner, 2, extra, 65, &bad) == SCHEMA_INVALID && !bad);
    Value *result = execute(&vm, &functions[0], NULL);
    assert(result && !vm.error && result->kind == V_NAT); release(result); release(closure);
    vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void closure_quota_contracts(void)
{
    TypedClosureFixture f; assert(typed_closure_fixture_init(&f));
    size_t initial = vm_schema_budget_used(f.budget);
    VMSchemaHandle *types[] = {f.nat, f.str}; VMSchemaCall *call = NULL;
    assert(vm_schema_call_create(f.program.schema_owner, 1, types, 2, &call) == SCHEMA_OK);
    size_t call_charge = vm_schema_budget_used(f.budget) - initial;
    vm_schema_call_release(call); typed_closure_fixture_destroy(&f);
    for (size_t headers = 0; headers < 2; headers++) {
        assert(typed_closure_fixture_init_limit(&f, initial + call_charge + headers * sizeof(ExtendedValue)));
        types[0] = f.nat; types[1] = f.str; call = NULL;
        assert(vm_schema_call_create(f.program.schema_owner, 1, types, 2, &call) == SCHEMA_OK);
        Value *captured = value_size(7), *closure = NULL, *rejected = NULL; assert(captured);
        size_t before = vm_schema_budget_used(f.budget);
        VMSchemaStatus status = vm_schema_closure_create(f.pure, call, "body", &captured, 1, &closure);
        if (!headers) assert(status == SCHEMA_LIMIT && !closure && vm_schema_budget_used(f.budget) == before);
        else {
            assert(status == SCHEMA_OK && closure);
            size_t used = vm_schema_budget_used(f.budget);
            assert(vm_schema_convert(f.pure, f.ordinary, closure, &rejected) == SCHEMA_LIMIT && !rejected);
            assert(vm_schema_budget_used(f.budget) == used && closure->as.named.values[0] == captured);
        }
        release(closure); release(captured); vm_schema_call_release(call);
        assert(vm_schema_budget_used(f.budget) == initial); typed_closure_fixture_destroy(&f);
    }
}

static void closure_contracts(void)
{
    direct_call_generic_cleanup();
    closure_maximum_arity(); closure_quota_contracts();
    TypedClosureFixture f, foreign;
    assert(typed_closure_fixture_init(&f) && typed_closure_fixture_init(&foreign));
    VM vm = {.program = &f.program};
    Value *captured = value_size(7), *argument = value_size(99), *wrong = value_data(V_STR, (const uint8_t *)"wrong", 5);
    assert(captured && argument && wrong);
    const char *error = NULL;
    VMExecution *creator = vm_execution_create_typed_pending(&vm, &f.functions[2], &captured,
                                                              &f.nat, 1, NULL, NULL, &error);
    assert(creator && !error && vm_execution_advance(creator, 3) == VM_COMPLETED);
    Value *closure = retain(vm_execution_result(creator));
    assert(closure && value_schema(closure) && closure->as.named.count == 1 && closure->as.named.schema_call);
    assert(vm_execution_destroy(creator));
    VMSchemaCall *environment = closure->as.named.schema_call;
    assert(vm_schema_handle_target(vm_schema_call_generic(environment, 1)) == SCHEMA_STR);
    Value *args[] = {closure, argument};
    Value *result = execute(&vm, &f.functions[3], args);
    assert(result && !vm.error && value_equal(result, captured) == VALUE_EQUAL); release(result);
    Value *widened = NULL;
    assert(vm_schema_convert(f.pure, f.ordinary, closure, &widened) == SCHEMA_OK);
    assert(widened->as.named.count == 1 && widened->as.named.values[0] == captured &&
           widened->as.named.schema_call == environment);
    assert(vm_resolve_callable(&vm, widened, 1).function == &f.functions[1]);
    assert(!vm_resolve_callable(&vm, closure, 2).function);
    size_t baseline = vm_schema_budget_used(f.budget);
    Value *rejected = NULL;
    assert(vm_schema_closure_create(f.pure, environment, "body", &wrong, 1, &rejected) == SCHEMA_INVALID && !rejected);
    assert(vm_schema_closure_create(f.pure, environment, "body", &captured, 0, &rejected) == SCHEMA_INVALID && !rejected);
    assert(vm_schema_closure_create(f.pure, NULL, "body", &captured, 1, &rejected) == SCHEMA_INVALID && !rejected);
    VMSchemaHandle *foreign_types[] = {foreign.nat, foreign.str}; VMSchemaCall *foreign_call = NULL;
    assert(vm_schema_call_create(foreign.program.schema_owner, 1, foreign_types, 2, &foreign_call) == SCHEMA_OK);
    assert(vm_schema_closure_create(f.pure, foreign_call, "body", &captured, 1, &rejected) == SCHEMA_INVALID && !rejected);
    Value *foreign_closure = NULL;
    assert(vm_schema_closure_create(foreign.pure, foreign_call, "body", &captured, 1, &foreign_closure) == SCHEMA_OK);
    /* Equality is lexical body plus captures, never permission to invoke. */
    assert(value_equal(closure, foreign_closure) == VALUE_EQUAL);
    assert(!vm_resolve_callable(&vm, foreign_closure, 1).function); release(foreign_closure);
    closure->as.named.schema_call = NULL;
    assert(!vm_resolve_callable(&vm, closure, 1).function);
    closure->as.named.schema_call = foreign_call;
    assert(!vm_resolve_callable(&vm, closure, 1).function);
    closure->as.named.schema_call = environment;
    Value *original_capture = closure->as.named.values[0]; closure->as.named.values[0] = wrong;
    assert(!vm_resolve_callable(&vm, closure, 1).function);
    closure->as.named.values[0] = original_capture;
    assert(vm_schema_budget_used(f.budget) == baseline);
    vm_schema_call_release(foreign_call);
    /* A conforming endpoint contract still cannot make the resource capturable. */
    VMSchemaHandle *endpoint_callable = NULL;
    assert(vm_schema_resolve(f.program.schema_owner, 5, 2, &f.endpoint, 1, &endpoint_callable) == SCHEMA_OK);
    VMSchemaHandle *endpoint_types[] = {f.endpoint, f.str}; VMSchemaCall *endpoint_call = NULL;
    assert(vm_schema_call_create(f.program.schema_owner, 1, endpoint_types, 2, &endpoint_call) == SCHEMA_OK);
    Value *endpoint = NULL; assert(vm_schema_endpoint_create(f.endpoint, 1, 1, 0, &endpoint) == SCHEMA_OK);
    size_t before_endpoint = vm_schema_budget_used(f.budget);
    assert(vm_schema_closure_create(endpoint_callable, endpoint_call, "body", &endpoint, 1, &rejected) == SCHEMA_INVALID && !rejected);
    assert(vm_schema_budget_used(f.budget) == before_endpoint);
    release(endpoint); vm_schema_call_release(endpoint_call); vm_schema_handle_release(endpoint_callable);
    VMSnapshotBudget *snapshots = vm_snapshot_budget_create(65536, 16, 128); assert(snapshots);
    assert(vm_snapshot_create(snapshots, f.pure, closure, &rejected) == SNAPSHOT_INVALID && !rejected);
    assert(!vm_snapshot_budget_used(snapshots)); vm_snapshot_budget_release(snapshots);
    /* A zero-capture generic body still requires its phantom generic environment. */
    VMSchemaCall *zero_call = NULL;
    assert(vm_schema_call_create(f.program.schema_owner, 5, &f.str, 1, &zero_call) == SCHEMA_OK);
    Value *zero = NULL;
    assert(vm_schema_closure_create(f.pure, zero_call, "zero_body", NULL, 0, &zero) == SCHEMA_OK);
    vm_schema_call_release(zero_call);
    args[0] = zero; result = execute(&vm, &f.functions[3], args);
    assert(result && !vm.error && value_equal(result, argument) == VALUE_EQUAL); release(result);
    zero_call = zero->as.named.schema_call; zero->as.named.schema_call = NULL;
    assert(!vm_resolve_callable(&vm, zero, 1).function); zero->as.named.schema_call = zero_call;
    /* Async native admission owns captures/environment after the callable dies. */
    VMSchemaCall *async_call = NULL;
    assert(vm_schema_call_create(f.program.schema_owner, 0, &f.nat, 1, &async_call) == SCHEMA_OK);
    for (size_t stop = 0; stop <= 2; stop++) {
        Value *async = NULL;
        assert(vm_schema_closure_create(f.async, async_call, "async_body", &captured, 1, &async) == SCHEMA_OK);
        VMCallable callable = vm_resolve_callable(&vm, async, 1); assert(callable.function);
        VMExecution *execution = vm_execution_create_callable_async(&vm, callable, &argument, 1, NULL, NULL, &error);
        assert(execution && !error); release(async);
        VMExecutionStatus state = vm_execution_advance(execution, stop);
        assert(state == (stop == 2 ? VM_COMPLETED : VM_YIELDED));
        if (state == VM_COMPLETED) assert(value_equal(vm_execution_result(execution), captured) == VALUE_EQUAL);
        assert(vm_execution_destroy(execution));
    }
    vm_schema_call_release(async_call);
    vm_schema_budget_close(f.budget);
    assert(vm_schema_closure_create(f.pure, environment, "body", &captured, 1, &rejected) == SCHEMA_CLOSED && !rejected);
    release(zero); release(widened); release(argument); release(wrong);
    typed_closure_fixture_destroy(&foreign); typed_closure_fixture_destroy(&f);
    assert(!strcmp(closure->as.named.name, "body") && closure->as.named.values[0] == captured);
    assert(vm_schema_handle_target(vm_schema_call_generic(closure->as.named.schema_call, 1)) == SCHEMA_STR);
    release(closure); release(captured);
    puts("typed closure capture/environment authority, conversion and lifetime contracts passed");
}

static void state_contracts(void)
{
    TypedStateFixture f; assert(typed_state_fixture_init(&f));
    VM vm = {.program = &f.program}; const char *error = NULL;
    Value *cell = execute(&vm, &f.functions[0], NULL), *callback = NULL;
    assert(cell && cell->kind == V_STATE && value_schema(cell));
    assert(vm_schema_callable_create(f.pure, 2, "transform", &callback) == SCHEMA_OK);
    bool matches = false;
    assert(vm_schema_runtime_check(f.cell, cell, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.other, cell, &matches) == SCHEMA_OK && !matches);
    Value *bad = value_data(V_STR, (const uint8_t *)"wrong", 5), *replacement = value_size(7), *out = NULL;
    assert(bad && replacement);
    assert(vm_schema_state_create(f.cell, bad, &out) == SCHEMA_INVALID && !out);
    Value *empty = value_sequence(V_ARRAY, NULL, 0); assert(empty);
    assert(!vm_schema_snapshot_eligible(f.cell) && !vm_schema_snapshot_eligible(f.array));
    assert(vm_schema_state_create(f.nested, empty, &out) == SCHEMA_INVALID && !out);
    Value *none = NULL;
    assert(vm_schema_variant_create(f.choice, 0, NULL, 0, &none) == SCHEMA_OK);
    assert(!vm_schema_snapshot_eligible(f.choice));
    assert(vm_schema_state_create(f.choice_cell, none, &out) == SCHEMA_INVALID && !out);
    release(none);
    assert(vm_schema_convert(f.cell, f.other, cell, &out) == SCHEMA_INVALID && !out);
    StateStatus status; StateReservation held = {0};
    assert(state_reserve(cell, &held) == STATE_OK);
    assert(!state_read(cell, &status) && status == STATE_BUSY);
    Value *before = state_reserved_read(&held); assert(before);
    assert(state_commit(&held, bad) == STATE_INVALID && held.cell == cell);
    Value *after = state_reserved_read(&held); assert(after == before); release(after);
    assert(state_commit(&held, replacement) == STATE_OK && !held.cell);
    release(before);

    /* Both readers and updaters really wait on a competing reservation, then
     * retry after abort. Destroying a waiter never aborts another owner's lock. */
    for (size_t index = 1; index <= 3; index += 2) {
        Value *args[] = {cell, callback};
        for (size_t cancel = 0; cancel < 2; cancel++) {
            assert(state_reserve(cell, &held) == STATE_OK);
            vm.error = NULL;
            VMExecution *e = vm_execution_create_async(&vm, &f.functions[index], args, NULL, NULL, &error);
            assert(e && vm_execution_advance(e, 100) == VM_WAITING);
            assert(vm_execution_poll_network(e, 0) && held.cell == cell);
            if (cancel) { assert(vm_execution_destroy(e)); assert(held.cell == cell); state_abort(&held); }
            else {
                state_abort(&held); assert(vm_execution_poll_network(e, 0));
                VMExecutionStatus state;
                do { state = vm_execution_advance(e, 1); } while (state == VM_YIELDED);
                assert(state == VM_COMPLETED && value_equal(vm_execution_result(e), replacement) == VALUE_EQUAL);
                assert(vm_execution_destroy(e));
            }
        }
    }
    /* Cancel each instruction, including the held reservation and callback
     * return. The proposal changes seven to zero only at callback return. */
    f.transform[0] = f.create[0];
    Value *args[] = {cell, callback}; size_t steps = 0;
    VMExecution *e = vm_execution_create_async(&vm, &f.functions[3], args, NULL, NULL, &error);
    assert(e); VMExecutionStatus execution_status;
    do { execution_status = vm_execution_advance(e, 1); steps++; } while (execution_status == VM_YIELDED);
    assert(execution_status == VM_COMPLETED && vm_execution_destroy(e));
    assert(steps == 6);
    for (size_t stop = 0; stop < steps; stop++) {
        assert(state_reserve(cell, &held) == STATE_OK && state_commit(&held, replacement) == STATE_OK);
        e = vm_execution_create_async(&vm, &f.functions[3], args, NULL, NULL, &error);
        assert(e && vm_execution_advance(e, stop) == VM_YIELDED && vm_execution_destroy(e));
        assert(state_reserve(cell, &held) == STATE_OK); state_abort(&held);
        out = state_read(cell, &status); size_t actual = SIZE_MAX;
        assert(out && value_index(out, &actual) && actual == (stop < 5 ? 7u : 0u)); release(out);
    }
    assert(state_reserve(cell, &held) == STATE_OK && state_commit(&held, replacement) == STATE_OK);
    /* A widened ordinary callable and a foreign owner cannot enter update. */
    Value *ordinary = NULL;
    assert(vm_schema_convert(f.pure, f.ordinary, callback, &ordinary) == SCHEMA_OK);
    args[1] = ordinary;
    e = vm_execution_create_async(&vm, &f.functions[3], args, NULL, NULL, &error);
    assert(!e && error && !cell->as.state.reservation); vm.error = NULL;
    TypedStateFixture foreign; assert(typed_state_fixture_init(&foreign));
    Value *foreign_cell = NULL;
    assert(vm_schema_state_create(foreign.cell, replacement, &foreign_cell) == SCHEMA_OK);
    args[0] = foreign_cell; args[1] = callback; error = NULL;
    e = vm_execution_create_async(&vm, &f.functions[3], args, NULL, NULL, &error);
    assert(!e && error && !foreign_cell->as.state.reservation); vm.error = NULL;
    release(foreign_cell); typed_state_fixture_destroy(&foreign);

    /* A legacy callback has no typed result frame. Its incompatible proposal
     * must still fail in the backend without publishing or keeping a lock. */
    Instruction legacy_body[] = {
        {.op = OP_CONST, .constant = {.tag = 3, .text = "wrong", .text_length = 5}},
        {.op = OP_RETURN}};
    Function legacy_functions[] = {f.functions[2], f.functions[3]};
    legacy_functions[0].ins = legacy_body;
    Program legacy_program = {.functions = legacy_functions, .count = 2};
    VM legacy_vm = {.program = &legacy_program};
    Value *legacy_callback = value_data(V_STR, (const uint8_t *)"transform", 9); assert(legacy_callback);
    args[0] = cell; args[1] = legacy_callback; error = NULL;
    e = vm_execution_create_async(&legacy_vm, &legacy_functions[1], args, NULL, NULL, &error);
    assert(e && vm_execution_advance(e, 3) == VM_YIELDED && cell->as.state.reservation);
    assert(vm_execution_advance(e, 100) == VM_TRAPPED && legacy_vm.error &&
        !strcmp(legacy_vm.error, "VM trap: State requires immutable data without cells, callables or resources"));
    assert(vm_execution_destroy(e) && !cell->as.state.reservation);
    out = state_read(cell, &status); assert(out == replacement); release(out); out = NULL;
    release(legacy_callback);
    vm.error = NULL;

    /* Backend validation also guards native/v9 writes to stamped cells. */
    assert(state_reserve(cell, &held) == STATE_OK);
    assert(state_commit(&held, bad) == STATE_INVALID); state_abort(&held);
    Value *raw = state_create(replacement, &status); assert(raw && !value_schema(raw));
    assert(state_reserve(raw, &held) == STATE_OK && state_commit(&held, bad) == STATE_OK);
    out = state_read(raw, &status); assert(out == bad); release(out); out = NULL; release(raw);
    release(ordinary); release(callback); release(empty); release(bad);
    vm_schema_budget_close(f.budget);
    assert(vm_schema_state_create(f.cell, replacement, &out) == SCHEMA_CLOSED && !out);
    typed_state_fixture_destroy(&f);
    out = state_read(cell, &status); assert(status == STATE_OK && out == replacement); release(out);
    release(replacement); release(cell);
    /* The cell header consumes exactly one schema charge; both quota rejection
     * and successful release restore the original owner budget. */
    assert(typed_state_fixture_init(&f));
    size_t initial_charge = vm_schema_budget_used(f.budget);
    typed_state_fixture_destroy(&f);
    for (size_t spare = sizeof(ExtendedValue) - 1; spare <= sizeof(ExtendedValue); spare++) {
        assert(typed_state_fixture_init_limit(&f, initial_charge + spare));
        Value *initial = value_size(1); assert(initial);
        VMSchemaStatus expected = spare < sizeof(ExtendedValue) ? SCHEMA_LIMIT : SCHEMA_OK;
        assert(vm_schema_state_create(f.cell, initial, &out) == expected);
        assert(vm_schema_budget_used(f.budget) == initial_charge + (out ? sizeof(ExtendedValue) : 0));
        release(out); out = NULL;
        assert(vm_schema_budget_used(f.budget) == initial_charge);
        release(initial); typed_state_fixture_destroy(&f);
    }
    puts("typed State: invariant payloads, native rejection, waiting/retry, cancellation, quotas and escaped lifetime passed");
}

static void guard_metadata_limits(void)
{
    enum { GROUPS = VM_SCHEMA_MAX_GUARD_NODES / VM_SCHEMA_MAX_GUARD_RULE };
    VMSchemaGuard *guards = calloc(GROUPS, sizeof(*guards));
    VMSchemaGuardNode *nodes = calloc(VM_SCHEMA_MAX_GUARD_NODES, sizeof(*nodes));
    VMSchemaRecord *records = calloc(GROUPS, sizeof(*records));
    char names[GROUPS][16]; uint32_t binders[GROUPS];
    assert(guards && nodes && records);
    for (size_t i = 0; i < GROUPS; i++) {
        snprintf(names[i], sizeof(names[i]), "Guard%zu", i); binders[i] = 0;
        records[i] = (VMSchemaRecord){SCHEMA_STANDALONE, "", "", "limits", names[i], (uint32_t)i, 0, 0};
        guards[i] = (VMSchemaGuard){(uint32_t)i, 0, (uint32_t)(i * VM_SCHEMA_MAX_GUARD_RULE), VM_SCHEMA_MAX_GUARD_RULE};
        for (size_t j = 0; j < VM_SCHEMA_MAX_GUARD_RULE; j++)
            nodes[i * VM_SCHEMA_MAX_GUARD_RULE + j] = j ?
                (VMSchemaGuardNode){GUARD_NOT, (uint32_t)(j - 1), 0, ""} :
                (VMSchemaGuardNode){GUARD_GE, 0, 0, "0"};
    }
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0}};
    VMSchemaInput input = {records, GROUPS, types, 2, NULL, 0, NULL, 0, binders, GROUPS};
    VMSchemaGuards predicates = {guards, GROUPS, nodes, VM_SCHEMA_MAX_GUARD_NODES};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &predicates, &status);
    assert(owner && status == SCHEMA_OK);
    VMSchemaHandle *handle = NULL;
    assert(vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &handle) == SCHEMA_OK);
    Value *zero = value_size(0); bool matches = true; size_t work = 0;
    assert(zero && vm_schema_runtime_check_work(handle, zero, &matches, &work) == SCHEMA_OK && !matches);
    assert(work == VM_SCHEMA_MAX_GUARD_RULE + 2);
    release(zero); vm_schema_handle_release(handle); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget));
    predicates.node_count++;
    assert(!vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &predicates, &status) && status == SCHEMA_LIMIT);
    predicates.node_count--; guards[0].node_count++;
    assert(!vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &predicates, &status) && status == SCHEMA_LIMIT);
    vm_schema_budget_release(budget); free(guards); free(nodes); free(records);
}

/* Physical snapshot memoisation must not erase either field's schema obligation. */
static void guard_snapshot_shared_aliases(void)
{
    for (size_t refined_first = 0; refined_first < 2; refined_first++) {
        VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0},
                                {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 0}};
        VMSchemaRecord records[] = {{SCHEMA_STANDALONE, "", "", "fixture", "Small", 0, 0, 0},
                                    {SCHEMA_STANDALONE, "", "", "fixture", "Pair", 1, 0, 2}};
        VMSchemaField fields[] = {{refined_first ? "refined" : "plain", refined_first ? 1 : 0},
                                  {refined_first ? "plain" : "refined", refined_first ? 0 : 1}};
        uint32_t binders[] = {0, 0};
        VMSchemaInput input = {records, 2, types, 3, NULL, 0, fields, 2, binders, 2};
        VMSchemaGuard guard = {0, 0, 0, 3};
        VMSchemaGuardNode nodes[] = {
            {GUARD_GE, 0, 0, "1"}, {GUARD_LE, 0, 0, "10"}, {GUARD_AND, 0, 1, ""}};
        VMSchemaGuards predicates = {&guard, 1, nodes, 3};
        VMSchemaBudget *schema_budget = vm_schema_budget_create(SIZE_MAX);
        VMSchemaStatus status;
        VMSchemaOwner *owner =
            vm_schema_owner_create_guarded(schema_budget, &input, NULL, NULL, &predicates, &status);
        assert(schema_budget && owner && status == SCHEMA_OK);
        VMSchemaHandle *pair = NULL;
        assert(vm_schema_resolve(owner, 2, VM_SCHEMA_CLOSED, NULL, 0, &pair) == SCHEMA_OK);
        Value *seven = value_size(7), *other_seven = value_size(7), *zero = value_size(0);
        assert(seven && other_seven && zero && seven != other_seven);
        Value *shared_fields[] = {seven, seven}, *distinct_fields[] = {seven, other_seven};
        Value *shared = NULL, *distinct = NULL, *copy = NULL;
        assert(vm_schema_record_create(pair, shared_fields, 2, &shared) == SCHEMA_OK);
        assert(vm_schema_record_create(pair, distinct_fields, 2, &distinct) == SCHEMA_OK);
        assert(shared->as.named.values[0] == seven && shared->as.named.values[1] == seven);
        assert(distinct->as.named.values[0] != distinct->as.named.values[1]);

        /* Independent topology control: an equal but physically distinct scalar
         * requires exactly one more Value and its numeric limb storage. */
        VMSnapshotBudget *control = vm_snapshot_budget_create(65536, 3, 128);
        assert(control && vm_snapshot_create(control, pair, distinct, &copy) == SNAPSHOT_OK);
        assert(copy->as.named.values[0] != copy->as.named.values[1]);
        size_t scalar_charge = sizeof(ExtendedValue) + seven->as.integer.len * sizeof(uint32_t);
        size_t distinct_charge = vm_snapshot_budget_used(control);
        assert(distinct_charge > scalar_charge);
        size_t shared_charge = distinct_charge - scalar_charge;
        release(copy);
        copy = NULL;
        assert(!vm_snapshot_budget_used(control));
        vm_snapshot_budget_release(control);

        /* Two physical nodes suffice even though the scalar has two schema paths. */
        VMSnapshotBudget *snapshots = vm_snapshot_budget_create(shared_charge * 2, 2, 128);
        assert(snapshots && vm_snapshot_create(snapshots, pair, shared, &copy) == SNAPSHOT_OK);
        assert(copy != shared && value_snapshot(copy) && copy->as.named.values[0] != seven);
        assert(copy->as.named.values[0] == copy->as.named.values[1]);
        assert(value_snapshot(copy->as.named.values[0]) && value_equal(shared, copy) == VALUE_EQUAL);
        assert(vm_snapshot_budget_used(snapshots) == shared_charge);

        /* Borrowed native data view: valid backing storage and nominal stamp,
         * but invalid members deliberately bypass the checked constructor. The
         * view owns nothing and is never released or exposed to source code. */
        Value *invalid_fields[] = {zero, zero};
        ExtendedValue invalid = *value_extended(shared);
        invalid.base.as.named.values = invalid_fields;
        assert(invalid.base.as.named.values[0] == invalid.base.as.named.values[1]);
        size_t zero_refs = zero->refs, seven_refs = seven->refs;
        size_t schema_charge = vm_schema_budget_used(schema_budget);
        Value *rejected = copy;
        assert(vm_snapshot_create(snapshots, pair, &invalid.base, &rejected) == SNAPSHOT_INVALID &&
               !rejected);
        assert(vm_snapshot_budget_used(snapshots) == shared_charge);
        assert(vm_schema_budget_used(schema_budget) == schema_charge);
        assert(zero->refs == zero_refs && seven->refs == seven_refs);
        assert(shared->as.named.values[0] == seven && shared->as.named.values[1] == seven);
        assert(invalid.base.as.named.values[0] == zero && invalid.base.as.named.values[1] == zero);
        release(copy);
        assert(!vm_snapshot_budget_used(snapshots));
        vm_snapshot_budget_release(snapshots);
        release(shared);
        release(distinct);
        release(seven);
        release(other_seven);
        release(zero);
        vm_schema_handle_release(pair);
        vm_schema_owner_release(owner);
        assert(!vm_schema_budget_used(schema_budget));
        vm_schema_budget_release(schema_budget);
    }
}

static void guard_contracts(void)
{
    TypedGuardFixture f; assert(typed_guard_fixture_init(&f));
    VM vm = {.program = &f.program};
    Value *seven = execute(&vm, &f.functions[0], NULL), *zero = value_size(0), *out = NULL;
    assert(seven && zero && seven->kind == V_NAT && !value_schema(seven));
    bool matches = false;
    assert(vm_schema_runtime_check(f.range, seven, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.range, zero, &matches) == SCHEMA_OK && !matches);
    assert(vm_schema_runtime_check(f.other, seven, &matches) == SCHEMA_OK && !matches);
    assert(vm_schema_runtime_check(f.other, zero, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_convert(f.nat, f.range, seven, &out) == SCHEMA_OK && out == seven); release(out); out = NULL;
    assert(vm_schema_convert(f.range, f.integer, seven, &out) == SCHEMA_OK && out == seven); release(out); out = NULL;
    assert(vm_schema_convert(f.nat, f.range, zero, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_convert(f.range, f.other, seven, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_record_create(f.box, &zero, 1, &out) == SCHEMA_INVALID && !out);
    Value *record = NULL;
    assert(vm_schema_record_create(f.box, &seven, 1, &record) == SCHEMA_OK);
    Value *items[] = {seven, seven}, *array = value_sequence(V_ARRAY, items, 2); assert(array);
    size_t work = 0, scalar_work = 0;
    assert(vm_schema_runtime_check_work(f.range, seven, &matches, &scalar_work) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check_work(f.array, array, &matches, &work) == SCHEMA_OK && matches && work > scalar_work * 2);
    work = VM_SCHEMA_MAX_VALUE_WORK - 2;
    assert(vm_schema_runtime_check_work(f.range, seven, &matches, &work) == SCHEMA_LIMIT && !matches);
    /* A huge scalar's limb work is bounded before the comparison reads limbs. */
    Value huge = {.kind = V_NAT}; huge.as.integer.len = VM_SCHEMA_MAX_VALUE_WORK;
    work = 0;
    assert(vm_schema_runtime_check_work(f.range, &huge, &matches, &work) == SCHEMA_LIMIT && !matches);
    Value *bad_array = value_sequence(V_ARRAY, &zero, 1); assert(bad_array);
    assert(vm_schema_runtime_check(f.array, bad_array, &matches) == SCHEMA_OK && !matches);
    VMSnapshotBudget *snapshots = vm_snapshot_budget_create(65536, 16, 128); assert(snapshots);
    assert(vm_schema_snapshot_eligible(f.range));
    assert(vm_snapshot_create(snapshots, f.range, zero, &out) == SNAPSHOT_INVALID && !out);
    assert(vm_snapshot_create(snapshots, f.array, bad_array, &out) == SNAPSHOT_INVALID && !out);
    assert(vm_snapshot_create(snapshots, f.range, seven, &out) == SNAPSHOT_OK && value_equal(seven, out) == VALUE_EQUAL);
    release(out); out = NULL;
    assert(vm_snapshot_create(snapshots, f.box, record, &out) == SNAPSHOT_OK);
    release(out); out = NULL; assert(!vm_snapshot_budget_used(snapshots)); vm_snapshot_budget_release(snapshots);
    /* Runtime arguments and returns cannot rely on the writer's static proof. */
    assert(!execute(&vm, &f.functions[1], &zero) && vm.error); vm.error = NULL;
    Instruction original = f.main[0]; f.main[0] = (Instruction){.op = OP_CONST};
    assert(!execute(&vm, &f.functions[0], NULL) && vm.error); vm.error = NULL; f.main[0] = original;
    Value *cell = NULL, *callback = NULL;
    assert(vm_schema_state_create(f.state, zero, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_state_create(f.state, seven, &cell) == SCHEMA_OK);
    assert(vm_schema_callable_create(f.callback, 1, "transform", &callback) == SCHEMA_OK);
    StateReservation held = {0}; StateStatus state_status;
    assert(state_reserve(cell, &held) == STATE_OK && state_commit(&held, zero) == STATE_INVALID && held.cell == cell);
    state_abort(&held); out = state_read(cell, &state_status); assert(out == seven); release(out); out = NULL;
    f.transform[0] = (Instruction){.op = OP_CONST};
    Value *args[] = {cell, callback}; const char *error = NULL;
    VMExecution *e = vm_execution_create_async(&vm, &f.functions[2], args, NULL, NULL, &error);
    assert(e && vm_execution_advance(e, 3) == VM_YIELDED && cell->as.state.reservation);
    assert(vm_execution_advance(e, 100) == VM_TRAPPED && vm.error && vm_execution_destroy(e));
    out = state_read(cell, &state_status); assert(out == seven && !cell->as.state.reservation); release(out); out = NULL;
    release(callback); release(array); release(bad_array); release(record);
    size_t owner_charge = vm_schema_owner_charge(f.program.schema_owner);
    VMSchemaHandle *escaped = f.range; assert(vm_schema_handle_retain(escaped));
    vm_schema_budget_close(f.budget); typed_guard_fixture_destroy(&f);
    assert(vm_schema_runtime_check(escaped, seven, &matches) == SCHEMA_OK && matches);
    out = state_read(cell, &state_status); assert(out == seven); release(out);
    release(cell); release(seven); release(zero); vm_schema_handle_release(escaped);
    /* An exact owner budget admits all copied constants and descriptors; one
     * byte less rejects before publishing any owner or retaining charges. */
    assert(!typed_guard_fixture_init_limit(&f, owner_charge - 1));
    assert(!f.program.schema_owner && !vm_schema_budget_used(f.budget)); typed_guard_fixture_destroy(&f);
    assert(!typed_guard_fixture_init_limit(&f, owner_charge));
    assert(f.program.schema_owner && vm_schema_budget_used(f.budget) == owner_charge); typed_guard_fixture_destroy(&f);
    guard_metadata_limits();
    guard_snapshot_shared_aliases();
    puts("typed guards: transparent values, native/frame/State/snapshot rejection, work/quota limits and escaped metadata passed");
}

static Value *domain_fraction(int numerator, unsigned denominator)
{
    PnBigInt n, d;
    assert(pn_big_from_u64(&n, (uint64_t)(numerator < 0 ? -numerator : numerator)));
    assert(pn_big_from_u64(&d, denominator));
    if (numerator < 0) n.sign = -1;
    const char *error = NULL; Value *value = value_rat(&n, &d, &error);
    pn_big_free(&n); pn_big_free(&d); assert(value && !error); return value;
}

static Value *domain_decimal(uint64_t coefficient, int exponent)
{
    PnBigInt number; assert(pn_big_from_u64(&number, coefficient));
    Value *value = value_decimal(&number, exponent); pn_big_free(&number); assert(value); return value;
}

static void domain_product_comparison(void)
{
    uint32_t left[16], right[16];
    for (size_t i = 0; i < 64; i++) {
        PnBigInt a, b, c, d, ab, cd;
        assert(pn_big_from_u64(&a, UINT64_C(999999999999999999) - i * 17));
        assert(pn_big_from_u64(&b, UINT64_C(1000000000000000001) + i));
        assert(pn_big_from_u64(&c, UINT64_C(999999999999999999) - i * 13));
        assert(pn_big_from_u64(&d, UINT64_C(1000000000000000001) + i * 2));
        if (i & 1) a.sign = c.sign = -1;
        assert(pn_big_mul(&ab, &a, &b) && pn_big_mul(&cd, &c, &d));
        size_t work = 0; int actual = 99;
        assert(pn_big_compare_products(&a, &b, &c, &d, left, right, 16, &work, 65536, &actual));
        assert(actual == pn_big_compare(&ab, &cd) && work > 1);
        work = 0; left[0] = right[0] = UINT32_MAX;
        assert(!pn_big_compare_products(&a, &b, &c, &d, left, right, 1, &work, 65536, &actual));
        assert(!work && left[0] == UINT32_MAX && right[0] == UINT32_MAX);
        assert(!pn_big_compare_products(&a, &b, &c, &d, left, right, 16, &work, 2, &actual));
        assert(!work && left[0] == UINT32_MAX && right[0] == UINT32_MAX);
        pn_big_free(&a); pn_big_free(&b); pn_big_free(&c); pn_big_free(&d); pn_big_free(&ab); pn_big_free(&cd);
    }
}

static void domain_text_work_limits(void)
{
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0}};
    VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "limits", "Printable", 0, 0, 0};
    uint32_t binder = 0;
    VMSchemaInput input = {&record, 1, types, 2, NULL, 0, NULL, 0, &binder, 1};
    VMSchemaGuard guard = {0, 0, 0, 3};
    VMSchemaGuardNode nodes[] = {{GUARD_NON_BLANK, 0, 0, ""},
        {GUARD_CONTROL_FREE, 0, 0, ""}, {GUARD_AND, 0, 1, ""}};
    VMSchemaGuards predicates = {&guard, 1, nodes, 3};
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner = vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &predicates, &status);
    VMSchemaHandle *type = NULL;
    assert(owner && vm_schema_resolve(owner, 1, VM_SCHEMA_CLOSED, NULL, 0, &type) == SCHEMA_OK);
    uint8_t bytes[4096];
    for (size_t i = 0; i < sizeof(bytes); i += 4) memcpy(bytes + i, "\xf0\x9f\x98\x80", 4);
    Value *text = value_data(V_STR, bytes, sizeof(bytes)); assert(text && text->as.bytes.characters == 1024);
    bool matches = false; size_t work = 0;
    assert(vm_schema_runtime_check_work(type, text, &matches, &work) == SCHEMA_OK && matches);
    /* Guard + Str-base visits, three predicate nodes, and one shared byte scan
     * for both Unicode predicates. This pins the exact aggregate charge. */
    assert(work == sizeof(bytes) + 5);
    size_t charge = work;
    work = VM_SCHEMA_MAX_VALUE_WORK - charge;
    assert(vm_schema_runtime_check_work(type, text, &matches, &work) == SCHEMA_OK && matches && work == VM_SCHEMA_MAX_VALUE_WORK);
    work = VM_SCHEMA_MAX_VALUE_WORK - charge + 1;
    assert(vm_schema_runtime_check_work(type, text, &matches, &work) == SCHEMA_LIMIT && !matches);
    size_t before_scan = VM_SCHEMA_MAX_VALUE_WORK - sizeof(bytes) - 2;
    work = before_scan;
    assert(vm_schema_runtime_check_work(type, text, &matches, &work) == SCHEMA_LIMIT && !matches);
    assert(work == before_scan + 3); /* Base/guard/node admitted; byte scan cannot fit. */
    release(text); vm_schema_handle_release(type); vm_schema_owner_release(owner);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void domain_guard_contracts(void)
{
    TypedDomainGuardFixture f; assert(typed_domain_guard_fixture_init(&f));
    bool matches = false; Value *out = NULL;
    struct { const char *text; bool accepts; } texts[] = {
        {"", false}, {" ", false}, {"\xc2\xa0", false}, {"\xe2\x80\x83", false},
        {"\xe2\x80\x8b", true}, {"a\xf0\x9f\x98\x80" "b", true},
        {"a\xf0\x9f\x98\x80\xc2\x85", false}, {"abc\n", false}, {"abcd", false}};
    for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
        Value *text = value_data(V_STR, (const uint8_t *)texts[i].text, strlen(texts[i].text)); assert(text);
        assert(vm_schema_runtime_check(f.types[DG_LABEL], text, &matches) == SCHEMA_OK && matches == texts[i].accepts);
        if (matches) {
            assert(vm_schema_convert(f.types[DG_STR], f.types[DG_LABEL], text, &out) == SCHEMA_OK && out == text);
            release(out); out = NULL;
        }
        release(text);
    }
    Value *one = value_size(1), *two = value_size(2); assert(one && two);
    Value *values[] = {one, two};
    Value *array = value_sequence(V_ARRAY, values, 2), *empty = value_sequence(V_ARRAY, NULL, 0); assert(array && empty);
    assert(vm_schema_convert(f.types[DG_ARRAY_NAT], f.types[DG_SHORT], array, &out) == SCHEMA_OK && out == array);
    release(out); out = NULL;
    assert(vm_schema_convert(f.types[DG_SHORT], f.types[DG_ARRAY_INT], array, &out) == SCHEMA_OK && out != array);
    assert(out->as.sequence.items[0] == one && value_equal(out, array) == VALUE_EQUAL); release(out); out = NULL;
    assert(vm_schema_convert(f.types[DG_SHORT], f.types[DG_EXACT], array, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_runtime_check(f.types[DG_HIDDEN], empty, &matches) == SCHEMA_OK && matches);
    assert(!vm_schema_snapshot_eligible(f.types[DG_HIDDEN]) && !vm_schema_snapshot_eligible(f.types[DG_NESTED]));
    Value *key = value_data(V_STR, (const uint8_t *)"key", 3); assert(key);
    Value *entry[] = {key, one}; Value *map = value_sequence(V_MAP, entry, 2), *set = value_sequence(V_SET, &one, 1);
    assert(map && set && vm_schema_runtime_check(f.types[DG_MAP], map, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.types[DG_SET], set, &matches) == SCHEMA_OK && matches);
    release(map); release(set); release(key);
    Value *pair = NULL, *widened = NULL;
    assert(vm_schema_record_create(f.types[DG_PAIR_NAT], values, 2, &pair) == SCHEMA_OK);
    assert(vm_schema_convert(f.types[DG_PAIR_NAT], f.types[DG_ORDERED_NAT], pair, &out) == SCHEMA_OK && out == pair);
    release(out); out = NULL;
    assert(vm_schema_convert(f.types[DG_ORDERED_NAT], f.types[DG_ORDERED_INT], pair, &widened) == SCHEMA_OK && widened != pair);
    assert(vm_schema_runtime_check(f.types[DG_PAIR_INT], widened, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.types[DG_PAIR_NAT], pair, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.types[DG_ORDERED_NAT], widened, &matches) == SCHEMA_OK && !matches);
    assert(value_equal(pair, widened) == VALUE_EQUAL);
    assert(vm_schema_structural_check(f.types[DG_ORDERED_NAT], pair, &matches) == SCHEMA_INVALID);
    assert(vm_schema_structural_check(f.types[DG_ARRAY_RECORD], empty, &matches) == SCHEMA_INVALID);
    char *names[] = {"left", "right"}; Value *raw = named_value(V_RECORD, "Pair", names, values, 2); assert(raw);
    assert(vm_schema_runtime_check(f.types[DG_ORDERED_NAT], raw, &matches) == SCHEMA_OK && !matches); release(raw);
    TypedDomainGuardFixture foreign; assert(typed_domain_guard_fixture_init(&foreign));
    Value *foreign_pair = NULL;
    assert(vm_schema_record_create(foreign.types[DG_PAIR_NAT], values, 2, &foreign_pair) == SCHEMA_OK);
    assert(vm_schema_runtime_check(f.types[DG_ORDERED_NAT], foreign_pair, &matches) == SCHEMA_OK && !matches);
    release(foreign_pair); typed_domain_guard_fixture_destroy(&foreign);
    Value *decimals[] = {domain_decimal(12, -1), domain_decimal(12001, -4)}, *dec_pair = NULL;
    assert(vm_schema_record_create(f.types[DG_PAIR_DEC], decimals, 2, &dec_pair) == SCHEMA_OK);
    assert(vm_schema_runtime_check(f.types[DG_ORDERED_DEC], dec_pair, &matches) == SCHEMA_OK && matches);
    Value *rationals[] = {domain_fraction(1, 3), domain_fraction(2, 5)}, *rat_pair = NULL;
    assert(vm_schema_record_create(f.types[DG_PAIR_RAT], rationals, 2, &rat_pair) == SCHEMA_OK);
    /* Alternate union-workspace users: Rat cross-products, snapshot eligibility,
     * deep nominal handle comparisons, then the same Rat check again. */
    for (size_t i = 0; i < 8; i++) {
        assert(vm_schema_runtime_check(f.types[DG_ORDERED_RAT], rat_pair, &matches) == SCHEMA_OK && matches);
        assert(vm_schema_snapshot_eligible(f.types[DG_ORDERED_RAT]));
        assert(vm_schema_runtime_check(f.types[DG_ORDERED_NAT], pair, &matches) == SCHEMA_OK && matches);
    }
    size_t work = VM_SCHEMA_MAX_VALUE_WORK - 4;
    assert(vm_schema_runtime_check_work(f.types[DG_ORDERED_RAT], rat_pair, &matches, &work) == SCHEMA_LIMIT && !matches);
    Value *reverse[] = {rationals[1], rationals[0]}, *bad_pair = NULL;
    assert(vm_schema_record_create(f.types[DG_PAIR_RAT], reverse, 2, &bad_pair) == SCHEMA_OK);
    assert(vm_schema_runtime_check(f.types[DG_ORDERED_RAT], bad_pair, &matches) == SCHEMA_OK && !matches);
    Value *spans = value_sequence(V_ARRAY, &pair, 1), *holder = NULL, *some = NULL;
    Value *members[] = {rat_pair, spans}; assert(spans);
    assert(vm_schema_record_create(f.types[DG_HOLDER], members, 2, &holder) == SCHEMA_OK);
    assert(vm_schema_variant_create(f.types[DG_MAYBE], 1, &rat_pair, 1, &some) == SCHEMA_OK);
    assert(vm_schema_variant_create(f.types[DG_MAYBE], 1, &bad_pair, 1, &out) == SCHEMA_INVALID && !out);
    members[0] = bad_pair;
    assert(vm_schema_record_create(f.types[DG_HOLDER], members, 2, &out) == SCHEMA_INVALID && !out);
    release(some); release(holder); release(spans);
    VMSnapshotBudget *snapshots = vm_snapshot_budget_create(65536, 32, 256); assert(snapshots);
    assert(vm_snapshot_create(snapshots, f.types[DG_ORDERED_RAT], rat_pair, &out) == SNAPSHOT_OK);
    assert(value_equal(out, rat_pair) == VALUE_EQUAL); release(out); out = NULL;
    assert(vm_snapshot_create(snapshots, f.types[DG_ORDERED_RAT], bad_pair, &out) == SNAPSHOT_INVALID && !out);
    assert(vm_snapshot_create(snapshots, f.types[DG_HIDDEN], empty, &out) == SNAPSHOT_INVALID && !out);
    vm_snapshot_budget_release(snapshots);
    Value *cell = NULL; assert(vm_schema_state_create(f.types[DG_STATE_RAT], rat_pair, &cell) == SCHEMA_OK);
    StateReservation held = {0}; assert(state_reserve(cell, &held) == STATE_OK);
    assert(state_commit(&held, bad_pair) == STATE_INVALID && held.cell == cell); state_abort(&held);
    vm_schema_budget_close(f.budget);
    VMSchemaHandle *escaped = f.types[DG_ORDERED_RAT]; assert(vm_schema_handle_retain(escaped));
    typed_domain_guard_fixture_destroy(&f);
    assert(vm_schema_runtime_check(escaped, rat_pair, &matches) == SCHEMA_OK && matches);
    StateStatus state_status; out = state_read(cell, &state_status); assert(out == rat_pair && state_status == STATE_OK); release(out);
    assert(state_reserve(cell, &held) == STATE_OK && state_commit(&held, bad_pair) == STATE_INVALID); state_abort(&held);
    release(cell); vm_schema_handle_release(escaped);
    release(bad_pair); release(rat_pair); release(rationals[0]); release(rationals[1]);
    release(dec_pair); release(decimals[0]); release(decimals[1]);
    release(widened); release(pair); release(array); release(empty); release(one); release(two);
    domain_product_comparison();
    domain_text_work_limits();
    puts("typed domain guards: Unicode, cardinality, numeric fields, widening, snapshot/State identity and closed lifetime passed");
}

static void arithmetic_fixed_comparisons(void)
{
    uint32_t storage[128], scratch[256];
    for (size_t i = 0; i < 48; i++) {
        PnBigInt a, b; assert(pn_big_from_u64(&a, i ? UINT64_C(999999999999999999) + i * 17 : 0));
        assert(pn_big_from_u64(&b, i & 2 ? UINT64_C(1000000007) : 37));
        if (i & 1) a.sign = -1;
        for (unsigned op = PN_FIXED_ADD; op <= PN_FIXED_MOD; op++) {
            PnBigInt actual, expected = {0}, quotient = {0}; const PnBigInt *rhs = &b;
            bool ok = op == PN_FIXED_ADD ? pn_big_add(&expected, &a, rhs) :
                op == PN_FIXED_SUB ? pn_big_sub(&expected, &a, rhs) :
                op == PN_FIXED_MUL ? pn_big_mul(&expected, &a, rhs) : pn_big_divmod(&quotient, &expected, &a, rhs);
            assert(ok);
            if (op == PN_FIXED_MOD && expected.sign < 0) {
                PnBigInt adjusted; assert(pn_big_add(&adjusted, &expected, rhs)); pn_big_free(&expected); expected = adjusted;
            }
            size_t work = 0;
            assert(pn_big_fixed_binary(op, &a, rhs, &actual, storage, 128, scratch, 256, &work, 65536));
            assert(pn_big_compare(&actual, &expected) == 0 && work > 0);
            storage[0] = scratch[0] = UINT32_MAX; work = 0;
            assert(!pn_big_fixed_binary(op, &a, rhs, &actual, storage, 128, scratch, 256, &work, 0));
            assert(!work && storage[0] == UINT32_MAX && scratch[0] == UINT32_MAX);
            if (a.sign && b.sign) {
                assert(!pn_big_fixed_binary(op, &a, rhs, &actual, storage, 1, scratch, 256, &work, 65536));
                assert(!work && storage[0] == UINT32_MAX && scratch[0] == UINT32_MAX);
            }
            pn_big_free(&expected); pn_big_free(&quotient);
        }
        pn_big_free(&a); pn_big_free(&b);
    }
}

static void decimal_guard_metadata_limits(void)
{
    VMSchemaType types[] = {{SCHEMA_CORE, SCHEMA_DEC, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0}};
    VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "decimal", "Price", 0, 0, 0};
    uint32_t binder = 0;
    VMSchemaInput input = {&record, 1, types, 2, NULL, 0, NULL, 0, &binder, 1};
    VMSchemaGuard guard = {0, 0, 0, 3};
    VMSchemaGuardNode nodes[] = {{GUARD_CANDIDATE, 0, 0, ""},
        {GUARD_DEC_LITERAL, 0, 0, "12345678901234567890.1234500"}, {GUARD_TERM_LE, 0, 1, ""}};
    VMSchemaGuards guards = {&guard, 1, nodes, 3};
    size_t charge = 0;
    for (unsigned pass = 0; pass < 3; pass++) {
        VMSchemaBudget *budget = vm_schema_budget_create(pass == 0 ? SIZE_MAX : charge - (pass == 1)); assert(budget);
        VMSchemaStatus status;
        VMSchemaOwner *owner = vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &guards, &status);
        if (pass == 1) assert(!owner && status == SCHEMA_LIMIT && !vm_schema_budget_used(budget));
        else { assert(owner && status == SCHEMA_OK); if (!pass) charge = vm_schema_budget_used(budget); else assert(vm_schema_budget_used(budget) == charge); }
        vm_schema_owner_release(owner); assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
    }
    char long_literal[1025]; memset(long_literal, '1', sizeof(long_literal) - 1); long_literal[1024] = 0;
    nodes[1].literal = long_literal;
    VMSchemaBudget *budget = vm_schema_budget_create(SIZE_MAX); assert(budget); VMSchemaStatus status;
    assert(!vm_schema_owner_create_guarded(budget, &input, NULL, NULL, &guards, &status) && status == SCHEMA_LIMIT);
    assert(!vm_schema_budget_used(budget)); vm_schema_budget_release(budget);
}

static void decimal_guard_contracts(void)
{
    decimal_guard_metadata_limits();
    TypedArithmeticGuardFixture f; assert(typed_decimal_guard_fixture_init(&f));
    Value *one = domain_decimal(100, -2), *two = domain_decimal(2, 0), *box = NULL, *cell = NULL, *out = NULL;
    bool matches = false; size_t work = 0;
    assert(vm_schema_runtime_check_work(f.integer_guard, one, &matches, &work) == SCHEMA_OK && matches);
    size_t exact = work; work = VM_SCHEMA_MAX_VALUE_WORK - exact;
    assert(vm_schema_runtime_check_work(f.integer_guard, one, &matches, &work) == SCHEMA_OK && matches && work == VM_SCHEMA_MAX_VALUE_WORK);
    work = VM_SCHEMA_MAX_VALUE_WORK - exact + 1;
    assert(vm_schema_runtime_check_work(f.integer_guard, one, &matches, &work) == SCHEMA_LIMIT && !matches);
    assert(vm_schema_runtime_check(f.integer_guard, two, &matches) == SCHEMA_OK && !matches);
    assert(vm_schema_convert(f.integer, f.integer_guard, one, &out) == SCHEMA_OK && out == one); release(out); out = NULL;
    assert(vm_schema_record_create(f.box, &one, 1, &box) == SCHEMA_OK);
    assert(vm_schema_state_create(f.state, one, &cell) == SCHEMA_OK);
    StateReservation held = {0}; assert(state_reserve(cell, &held) == STATE_OK);
    assert(state_commit(&held, two) == STATE_INVALID); state_abort(&held);
    VMSnapshotBudget *snapshots = vm_snapshot_budget_create(65536, 16, 128); assert(snapshots);
    assert(vm_snapshot_create(snapshots, f.box, box, &out) == SNAPSHOT_OK); release(out); out = NULL;
    assert(vm_snapshot_create(snapshots, f.integer_guard, two, &out) == SNAPSHOT_INVALID && !out);
    vm_snapshot_budget_release(snapshots); release(box);
    VMSchemaHandle *escaped = f.integer_guard; assert(vm_schema_handle_retain(escaped));
    vm_schema_budget_close(f.budget); typed_arithmetic_guard_fixture_destroy(&f);
    assert(vm_schema_runtime_check(escaped, one, &matches) == SCHEMA_OK && matches);
    StateStatus status; out = state_read(cell, &status); assert(status == STATE_OK && out == one); release(out);
    vm_schema_handle_release(escaped); release(cell);
    VMSchemaGuardNode nodes[] = {{GUARD_CANDIDATE, 0, 0, ""}, {GUARD_MUL, 0, 0, ""}, {GUARD_TERM_EQ, 1, 0, ""}};
    assert(typed_arithmetic_guard_fixture_base(&f, nodes, 3, SCHEMA_DEC));
    one->as.decimal.exponent = INT_MAX;
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_LIMIT && !matches);
    one->as.decimal.exponent = INT_MIN;
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_LIMIT && !matches);
    typed_arithmetic_guard_fixture_destroy(&f);
    VMSchemaGuardNode lazy[] = {{GUARD_BOOL, 1, 0, ""}, {GUARD_CANDIDATE, 0, 0, ""},
        {GUARD_MUL, 1, 1, ""}, {GUARD_TERM_EQ, 2, 1, ""}, {GUARD_OR, 0, 3, ""}};
    assert(typed_arithmetic_guard_fixture_base(&f, lazy, 5, SCHEMA_DEC));
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_OK && matches);
    typed_arithmetic_guard_fixture_destroy(&f);
    /* Sign-only negation must not mutate a shared coefficient or decimal node. */
    VMSchemaGuardNode shared[] = {{GUARD_CANDIDATE, 0, 0, ""}, {GUARD_NEG, 0, 0, ""},
        {GUARD_ADD, 0, 1, ""}, {GUARD_DEC_LITERAL, 0, 0, "0.000"}, {GUARD_TERM_EQ, 2, 3, ""}};
    assert(typed_arithmetic_guard_fixture_base(&f, shared, 5, SCHEMA_DEC));
    one->as.decimal.exponent = -2;
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_OK && matches && one->as.decimal.coefficient.sign == 1);
    Value *zero = domain_decimal(0, -2); zero->as.decimal.negative_zero = true;
    assert(vm_schema_convert(f.integer, f.integer_guard, zero, &out) == SCHEMA_OK && out == zero && out->as.decimal.negative_zero);
    release(out); out = NULL;
    assert(vm_schema_state_create(f.state, zero, &cell) == SCHEMA_OK);
    out = state_read(cell, &status); assert(out == zero && out->as.decimal.negative_zero); release(out); release(cell);
    snapshots = vm_snapshot_budget_create(65536, 16, 128); assert(snapshots);
    assert(vm_snapshot_create(snapshots, f.integer_guard, zero, &out) == SNAPSHOT_OK && out->as.decimal.negative_zero && out->as.decimal.exponent == -2);
    release(out); out = NULL; vm_snapshot_budget_release(snapshots); release(zero);
    typed_arithmetic_guard_fixture_destroy(&f);
    VMSchemaGuardNode alignment[] = {{GUARD_BOOL, 0, 0, ""}, {GUARD_CANDIDATE, 0, 0, ""},
        {GUARD_DEC_LITERAL, 0, 0, "0.1"}, {GUARD_ADD, 1, 2, ""},
        {GUARD_DEC_LITERAL, 0, 0, "1000000000.0"}, {GUARD_TERM_EQ, 3, 4, ""}, {GUARD_OR, 0, 5, ""}};
    assert(typed_arithmetic_guard_fixture_base(&f, alignment, 7, SCHEMA_DEC));
    Value *carry = domain_decimal(9999999999ULL, -1);
    assert(vm_schema_runtime_check(f.integer_guard, carry, &matches) == SCHEMA_OK && matches);
    one->as.decimal.exponent = INT_MAX;
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_LIMIT && !matches);
    one->as.decimal.exponent = INT_MIN;
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_LIMIT && !matches);
    typed_arithmetic_guard_fixture_destroy(&f); alignment[0].left = 1;
    assert(typed_arithmetic_guard_fixture_base(&f, alignment, 7, SCHEMA_DEC));
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_OK && matches);
    typed_arithmetic_guard_fixture_destroy(&f);
    VMSchemaGuardNode compare[] = {{GUARD_CANDIDATE, 0, 0, ""}, {GUARD_DEC_LITERAL, 0, 0, "0.1"}, {GUARD_TERM_LT, 0, 1, ""}};
    assert(typed_arithmetic_guard_fixture_base(&f, compare, 3, SCHEMA_DEC));
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_OK && matches);
    one->as.decimal.exponent = INT_MAX;
    assert(vm_schema_runtime_check(f.integer_guard, one, &matches) == SCHEMA_OK && !matches);
    typed_arithmetic_guard_fixture_destroy(&f); release(carry); release(one); release(two);

    puts("typed decimal guards: exact arithmetic, scales, work/exponent limits, lazy branches and escaped admission passed");
}

static void void_contracts(void)
{
    TypedVoidFixture f;assert(typed_void_fixture_init(&f,SIZE_MAX));Value *completion=value_void(),*unit=value_unit();assert(completion&&unit);
    bool matches=false;assert(vm_schema_runtime_check(f.types[VOID_COMPLETION],completion,&matches)==SCHEMA_OK&&matches);
    assert(vm_schema_runtime_check(f.types[VOID_COMPLETION],unit,&matches)==SCHEMA_OK&&!matches);
    assert(vm_schema_runtime_check(f.types[VOID_UNIT],completion,&matches)==SCHEMA_OK&&!matches);
    assert(!vm_schema_snapshot_eligible(f.types[VOID_COMPLETION]));
    const uint32_t generic[]={VOID_T_ARRAY,VOID_T_STATE,VOID_T_ENDPOINT,VOID_T_PARAMETER_FN,VOID_T_BOX,VOID_T_RESULT_FN,VOID_T_CALLBACK,VOID_T_OPTION,VOID_T_PHANTOM};
    for(size_t i=0;i<sizeof(generic)/sizeof(*generic);i++)assert(vm_schema_resolve(f.program.schema_owner,generic[i],1,&f.types[VOID_COMPLETION],1,&f.types[generic[i]])==SCHEMA_OK);
    Value *empty=value_sequence(V_ARRAY,NULL,0),*full=value_sequence(V_ARRAY,&completion,1),*out=NULL;assert(empty&&full);
    assert(vm_schema_runtime_check(f.types[VOID_T_ARRAY],empty,&matches)==SCHEMA_OK&&matches);
    assert(vm_schema_runtime_check(f.types[VOID_T_ARRAY],full,&matches)==SCHEMA_OK&&!matches);
    assert(vm_schema_structural_check(f.types[VOID_T_ARRAY],full,&matches)==SCHEMA_OK&&!matches);
    assert(vm_schema_record_create(f.types[VOID_T_BOX],&completion,1,&out)==SCHEMA_INVALID&&!out);
    assert(vm_schema_variant_create(f.types[VOID_T_OPTION],1,&completion,1,&out)==SCHEMA_INVALID&&!out);
    assert(vm_schema_variant_create(f.types[VOID_T_OPTION],0,NULL,0,&out)==SCHEMA_OK);release(out);out=NULL;
    assert(vm_schema_record_create(f.types[VOID_T_PHANTOM],NULL,0,&out)==SCHEMA_OK);release(out);out=NULL;
    assert(vm_schema_state_create(f.types[VOID_T_STATE],completion,&out)==SCHEMA_INVALID&&!out);
    assert(!vm_schema_snapshot_eligible(f.types[VOID_T_ARRAY])&&!vm_schema_snapshot_eligible(f.types[VOID_T_OPTION]));
    VMSchemaCall *call=NULL;assert(vm_schema_call_create(f.program.schema_owner,1,&f.types[VOID_COMPLETION],1,&call)==SCHEMA_OK);
    Value *closure=NULL;assert(vm_schema_closure_create(f.types[VOID_T_RESULT_FN],call,"result",NULL,0,&closure)==SCHEMA_OK);vm_schema_call_release(call);
    assert(vm_schema_record_create(f.types[VOID_T_CALLBACK],&closure,1,&out)==SCHEMA_OK);release(out);out=NULL;
    Value *array=value_sequence(V_ARRAY,&closure,1);assert(array);assert(vm_schema_runtime_check(f.types[VOID_FN_ARRAY],array,&matches)==SCHEMA_OK&&matches);release(array);
    VM vm={.program=&f.program};Value *append_args[]={empty,completion};
    assert(!builtin_call(&vm,"append",append_args)&&vm.error);vm.error=NULL;
    Program legacy={0};VM old_vm={.program=&legacy};Value *old_array=builtin_call(&old_vm,"append",append_args);assert(old_array&&old_array->as.sequence.count==1&&old_array->as.sequence.items[0]->kind==V_VOID);release(old_array);
    Value *result=execute(&vm,&f.functions[0],NULL);assert(result&&result->kind==V_VOID&&!vm.error);release(result);
    const char *error=NULL;VMExecution *execution=vm_execution_create_typed_pending(&vm,&f.functions[1],NULL,&f.types[VOID_COMPLETION],1,NULL,NULL,&error);assert(execution);
    assert(vm_execution_advance(execution,1)==VM_YIELDED);assert(vm_execution_advance(execution,1)==VM_COMPLETED&&vm_execution_result(execution)->kind==V_VOID);assert(vm_execution_destroy(execution));
    execution=vm_execution_create_typed_pending(&vm,&f.functions[1],NULL,&f.types[VOID_COMPLETION],1,NULL,NULL,&error);assert(execution&&vm_execution_advance(execution,1)==VM_YIELDED);assert(vm_execution_destroy(execution));
    execution=vm_execution_create_typed_pending(&vm,&f.functions[2],&completion,&f.types[VOID_COMPLETION],1,NULL,NULL,&error);assert(!execution);vm.error=NULL;
    f.code[0][0].constant.tag=4;result=execute(&vm,&f.functions[0],NULL);assert(!result&&vm.error);vm.error=NULL;
    vm_schema_budget_close(f.budget);typed_void_fixture_destroy(&f);memset(&f,0,sizeof(f));
    assert(vm_schema_runtime_check(value_schema(closure),closure,&matches)==SCHEMA_OK&&matches);release(closure);release(empty);release(full);release(completion);release(unit);
    for(size_t stop=1;stop<=4;stop++) {
        assert(typed_void_fixture_init_mode(&f,SIZE_MAX,true));size_t baseline=vm_schema_budget_used(f.budget);
        vm=(VM){.program=&f.program};error=NULL;execution=vm_execution_create_async(&vm,&f.functions[0],NULL,NULL,NULL,&error);assert(execution);
        VMExecutionStatus state=VM_YIELDED;for(size_t step=0;step<stop;step++)state=vm_execution_advance(execution,1);
        if(stop==4)assert(state==VM_COMPLETED&&vm_execution_result(execution)->kind==V_VOID&&!vm.error);else assert(state==VM_YIELDED);
        assert(vm_execution_destroy(execution)&&vm_schema_budget_used(f.budget)==baseline);typed_void_fixture_destroy(&f);
    }
    puts("typed Void: exact completion, actual data rejection, empty descriptors, cancellation and lifetime passed");
}

static void void_source(Program *program)
{
    VM vm={.program=program};Value *result=execute(&vm,program_function(program,"main"),NULL);assert(result&&result->kind==V_VOID&&!vm.error);release(result);
    Function *entry=program_function(program,"entry");
    if(!entry&&program->typed_version!=10)for(size_t i=0;i<program->count;i++){const char *name=program->functions[i].name;size_t n=strlen(name);if(n>=6&&!strcmp(name+n-6,"_entry")){assert(!entry);entry=&program->functions[i];}}
    assert(entry);vm=(VM){.program=program};const char *error=NULL;
    VMExecution *execution=entry->is_async?vm_execution_create_async(&vm,entry,NULL,NULL,NULL,&error):vm_execution_create(&vm,entry,NULL,NULL,NULL,&error);assert(execution);
    VMExecutionStatus state;size_t steps=0;do{state=vm_execution_advance(execution,1);assert(++steps<100000);}while(state==VM_YIELDED);
    if(vm.error)fprintf(stderr,"Void source: %s\n",vm.error);
    assert(state==VM_COMPLETED&&!vm.error);
    result=vm_execution_result(execution);size_t answer=0;assert(result&&result->kind==V_RECORD&&(program->typed_version!=10||value_schema(result))&&value_index(result->as.named.values[0],&answer)&&answer==7);
    assert(vm_execution_destroy(execution));puts("Void source: completion slots and discarded calls passed");
}

static void invocation_services_contracts(void)
{
    TypedInvocationFixture f,foreign;assert(typed_invocation_fixture_init(&f,"instant_now_async",SIZE_MAX));assert(typed_invocation_fixture_init(&foreign,"instant_now_async",SIZE_MAX));
    Value *clock=named_value(V_VARIANT,"ClockUnavailable",NULL,NULL,0),*raw=named_value(V_VARIANT,"Error",NULL,&clock,1),*checked=NULL,*bad=NULL;assert(clock&&raw);
    assert(typed_host_result(f.types[INV_RESULT_INSTANT],raw,&checked)==SCHEMA_OK&&value_schema(checked));
    assert(typed_host_result(foreign.types[INV_RESULT_INSTANT],checked,&bad)==SCHEMA_INVALID&&!bad);
    Value *saved=raw->as.named.values[0];raw->as.named.values[0]=checked->as.named.values[0];
    assert(typed_host_result(f.types[INV_RESULT_INSTANT],raw,&bad)==SCHEMA_INVALID&&!bad);raw->as.named.values[0]=saved;
    release(checked);release(raw);release(clock);

    Value *text=value_data(V_STR,(const uint8_t *)"",0);assert(text);raw=named_value(V_VARIANT,"Some",NULL,&text,1);assert(raw);
    assert(typed_host_result(f.types[INV_OPTION_STR],raw,&checked)==SCHEMA_OK&&checked->as.named.values[0]==text);release(checked);release(raw);release(text);
    Value *wrong=value_bool(true);assert(wrong);raw=named_value(V_VARIANT,"Some",NULL,&wrong,1);assert(raw);
    assert(typed_host_result(f.types[INV_OPTION_STR],raw,&bad)==SCHEMA_INVALID&&!bad);release(raw);
    raw=value_sequence(V_ARRAY,&wrong,1);assert(raw);assert(typed_host_result(f.types[INV_ARRAY_STR],raw,&bad)==SCHEMA_INVALID&&!bad);release(raw);release(wrong);
    typed_invocation_fixture_destroy(&f);typed_invocation_fixture_destroy(&foreign);

    for(unsigned mode=0;mode<4;mode++) {
        assert(typed_invocation_fixture_init(&f,"host_sleep_async",SIZE_MAX));VM vm={.program=&f.program};const char *error=NULL;
        Value *duration=value_size(mode==3?0:1000000);assert(duration);duration->kind=V_DURATION;
        VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],&duration,NULL,NULL,&error);assert(execution);
        VMExecutionStatus state=vm_execution_advance(execution,1000);
        if(mode==3)assert(state==VM_COMPLETED);
        else {
            assert(state==VM_WAITING);if(mode==2)vm_schema_budget_close(f.budget);
            if(mode) {
                struct timespec delay={0,1000000};for(size_t i=0;i<5000&&state==VM_WAITING;i++){
                    assert(vm_execution_poll_network(execution,1));state=vm_execution_advance(execution,1000);nanosleep(&delay,NULL);
                }
                assert(mode==2?(state==VM_TRAPPED&&vm.error):state==VM_COMPLETED);
            }
        }
        if(mode==1||mode==3){Value *result=vm_execution_result(execution);assert(result&&value_schema(result)&&!strcmp(result->as.named.name,"Ok"));checked=retain(result);}
        assert(vm_execution_destroy(execution));release(duration);typed_invocation_fixture_destroy(&f);
        if(mode==1||mode==3){bool matches=false;assert(vm_schema_runtime_check(value_schema(checked),checked,&matches)==SCHEMA_OK&&matches);release(checked);}
    }
    const char *operations[]={"host_arguments_async","host_stdout_async","host_stderr_async"};
    for(size_t i=0;i<3;i++) {
        assert(typed_invocation_fixture_init(&f,operations[i],SIZE_MAX));VM vm={.program=&f.program};const char *error=NULL;
        Value *empty=value_data(V_STR,(const uint8_t *)"",0);assert(empty);
        VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],i?&empty:NULL,NULL,NULL,&error);assert(execution&&vm_execution_enable_filesystem(execution));
        assert(vm_execution_advance(execution,1000)==VM_TRAPPED&&vm.error);assert(vm_execution_destroy(execution));release(empty);typed_invocation_fixture_destroy(&f);
    }
    puts("typed invocation services: canonical results, delayed timers, cancellation, budget closure and grants passed");
}

static void staging_quiescent(void)
{
    struct timespec delay={0,1000000};
    for(size_t i=0;i<5000&&(root_read_active_count()||filesystem_stage_pending_cleanup());i++)nanosleep(&delay,NULL);
    assert(!root_read_active_count()&&!filesystem_stage_pending_cleanup());
}
static size_t staging_entries(const char *path)
{
    DIR *dir=opendir(path);assert(dir);size_t count=0;struct dirent *entry;
    while((entry=readdir(dir)))if(strcmp(entry->d_name,".")&&strcmp(entry->d_name,".."))count++;
    assert(!closedir(dir));return count;
}
static void filesystem_staging_contracts(void)
{
    TypedStageFixture f,foreign;assert(typed_stage_fixture_init(&f,"stage_create_async",SIZE_MAX));
    assert(typed_stage_fixture_init(&foreign,"stage_create_async",SIZE_MAX));
    char directory[]="/tmp/panack-typed-staging-XXXXXX";assert(mkdtemp(directory));
    Value *path=value_data(V_PATH,(const uint8_t *)directory,strlen(directory));assert(path);
    VM vm={.program=&f.program};Value *raw=filesystem_stage_resource_checked(&vm,"stage_create",&path),*checked=NULL;
    assert(raw&&!strcmp(raw->as.named.name,"Ok")&&filesystem_stage_result(&vm,f.types[STG_RESULT_STAGE],raw,&checked)==SCHEMA_OK);
    Value *handle=retain(checked->as.named.values[0]);release(checked);release(raw);
    bool matches=false;assert(vm_schema_runtime_check(f.types[STG_STAGE],handle,&matches)==SCHEMA_OK&&matches);
    assert(handle->key_forbidden&&value_capture_check(&handle,1)==CAPTURE_REJECTED);
    for(size_t i=STG_ARRAY;i<=STG_OPTION;i++)assert(!vm_schema_snapshot_eligible(f.types[i]));
    VMSchemaHandle *stamp=value_schema(handle);value_extended(handle)->schema_type=NULL;
    Value *failure=NULL;assert(!filesystem_stage_acquire(&vm,handle,&failure)&&failure);release(failure);
    value_extended(handle)->schema_type=foreign.types[STG_STAGE];assert(vm_schema_handle_retain(value_schema(handle)));
    assert(vm_schema_runtime_check(value_schema(handle),handle,&matches)==SCHEMA_OK&&!matches);
    assert(!filesystem_stage_acquire(&vm,handle,&failure)&&failure);release(failure);vm_schema_handle_release(value_schema(handle));value_extended(handle)->schema_type=stamp;
    VM other={.program=&f.program};assert(!filesystem_stage_acquire(&other,handle,&failure)&&failure);release(failure);
    other=vm;other.program=&foreign.program;assert(!filesystem_stage_acquire(&other,handle,&failure)&&failure);release(failure);
    Program legacy={0};other=vm;other.program=&legacy;assert(!filesystem_stage_acquire(&other,handle,&failure)&&failure);release(failure);
    Value *number=value_size(handle->as.directory_stage.slot);assert(number);failure=filesystem_stage_call(&vm,"fs_stage_path",&number);assert(failure&&!strcmp(failure->as.named.name,"Error"));release(failure);release(number);
    VMStageLease *lease=filesystem_stage_acquire(&vm,handle,&failure);assert(lease&&!failure);
    filesystem_stage_destroy_deferred(&vm);
    Value *result=filesystem_stage_leased_call(lease,"fs_stage_path",NULL);assert(result&&!strcmp(result->as.named.name,"Ok"));release(result);filesystem_stage_lease_release(lease);
    staging_quiescent();assert(!staging_entries(directory));
    vm_schema_budget_close(f.budget);typed_stage_fixture_destroy(&f);memset(&f,0,sizeof(f));typed_stage_fixture_destroy(&foreign);
    assert(vm_schema_runtime_check(value_schema(handle),handle,&matches)==SCHEMA_OK&&matches);release(handle);release(path);assert(!rmdir(directory));
    for(unsigned mode=0;mode<3;mode++) {
        assert(typed_stage_fixture_init(&f,"stage_create_async",SIZE_MAX));
        char root[]="/tmp/panack-typed-staging-XXXXXX";assert(mkdtemp(root));path=value_data(V_PATH,(const uint8_t *)root,strlen(root));assert(path);
        vm=(VM){.program=&f.program};const char *error=NULL;VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],&path,NULL,NULL,&error);assert(execution);
        if(mode)assert(vm_execution_enable_filesystem(execution));
        VMExecutionStatus state=vm_execution_advance(execution,1000);
        if(!mode)assert(state==VM_TRAPPED&&!staging_entries(root));
        else {
            assert(state==VM_WAITING);struct timespec delay={0,1000000};
            for(size_t i=0;i<5000&&!staging_entries(root);i++)nanosleep(&delay,NULL);
            assert(staging_entries(root)==1);
            if(mode==2) {
                for(size_t i=0;i<5000&&state==VM_WAITING;i++){assert(vm_execution_poll_filesystem(execution));state=vm_execution_advance(execution,1000);nanosleep(&delay,NULL);}
                assert(state==VM_COMPLETED);
                checked=vm_execution_result(execution);assert(checked&&value_schema(checked)&&!strcmp(checked->as.named.name,"Ok"));handle=retain(checked->as.named.values[0]);
            }
        }
        assert(vm_execution_destroy(execution));staging_quiescent();assert(!staging_entries(root));typed_stage_fixture_destroy(&f);
        if(mode==2){assert(vm_schema_runtime_check(value_schema(handle),handle,&matches)==SCHEMA_OK&&matches);release(handle);}
        release(path);assert(!rmdir(root));
    }
    puts("typed staging contracts: authority, metadata lifetime, leases, capability and create cancellation passed");
}

static void cpu_resource_quota(unsigned gzip)
{
    TypedCpuFixture f;const char *operation=gzip?"gzip_decoder_create":"sha256_create";
    assert(typed_cpu_fixture_init(&f,operation,SIZE_MAX));size_t low=vm_schema_budget_used(f.budget),high=low+65536;typed_cpu_fixture_destroy(&f);
    Value *limit=value_size(1024);assert(limit);
    while(low+1<high) {
        size_t quota=low+(high-low)/2;assert(typed_cpu_fixture_init(&f,operation,quota));size_t before=vm_schema_budget_used(f.budget);VM vm={.program=&f.program};
        Value *result=gzip?gzip_resource_checked(&vm,operation,&limit,f.types[CPU_RESULT_GZIP]):digest_resource_checked(&vm,operation,NULL,f.types[CPU_RESULT_SHA]);
        if(result){assert(value_schema(result));high=quota;}else {assert(vm.error);low=quota;}
        release(result);digest_destroy(&vm);gzip_stream_destroy(&vm);assert(vm_schema_budget_used(f.budget)==before);typed_cpu_fixture_destroy(&f);
    }
    assert(typed_cpu_fixture_init(&f,operation,high));VM vm={.program=&f.program};size_t before=vm_schema_budget_used(f.budget);
    Value *reserved=NULL;assert(vm_schema_host_create(f.types[gzip?CPU_GZIP:CPU_SHA],&reserved)==SCHEMA_OK);
    Value *failed=gzip?gzip_resource_checked(&vm,operation,&limit,f.types[CPU_RESULT_GZIP]):digest_resource_checked(&vm,operation,NULL,f.types[CPU_RESULT_SHA]);
    assert(!failed&&vm.error);release(reserved);assert(vm_schema_budget_used(f.budget)==before);vm.error=NULL;
    Value *result=gzip?gzip_resource_checked(&vm,operation,&limit,f.types[CPU_RESULT_GZIP]):digest_resource_checked(&vm,operation,NULL,f.types[CPU_RESULT_SHA]);
    assert(result&&value_schema(result)&&!vm.error);Value *handle=result->as.named.values[0];assert((gzip?handle->as.gzip.slot:handle->as.sha256.slot)==0);
    release(result);digest_destroy(&vm);gzip_stream_destroy(&vm);assert(vm_schema_budget_used(f.budget)==before);typed_cpu_fixture_destroy(&f);release(limit);
}

static void cpu_rejected_operand_preserves_resource(unsigned gzip)
{
    TypedCpuFixture f;assert(typed_cpu_fixture_init(&f,gzip?"gzip_decoder_decode_async":"sha256_update_async",SIZE_MAX));
    VM vm={.program=&f.program};Value *limit=value_size(1024);assert(limit);
    Value *created=gzip?gzip_resource_checked(&vm,"gzip_decoder_create",&limit,f.types[CPU_RESULT_GZIP]):digest_resource_checked(&vm,"sha256_create",NULL,f.types[CPU_RESULT_SHA]);assert(created);
    Value *args[]={retain(created->as.named.values[0]),value_data(V_BYTES,(const uint8_t *)"",0),value_bool(false)};assert(args[0]&&args[1]&&args[2]);release(created);
    f.code[1]=(Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=false}};
    const char *error=NULL;assert(verify(&f.program,&error));
    VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],args,NULL,NULL,&error);assert(execution);
    assert(vm_execution_advance(execution,1000)==VM_TRAPPED&&vm.error);vm.error=NULL;
    Value *result=gzip?gzip_resource_call(&vm,"gzip_decoder_decode",args):digest_resource_call(&vm,"sha256_update",args);
    assert(result&&!strcmp(result->as.named.name,"Ok")&&!vm.error);release(result);
    assert(vm_execution_destroy(execution));for(size_t i=0;i<3;i++)release(args[i]);release(limit);typed_cpu_fixture_destroy(&f);
}

static void cpu_resources_contracts(void)
{
    for(unsigned gzip=0;gzip<2;gzip++) {
        cpu_resource_quota(gzip);cpu_rejected_operand_preserves_resource(gzip);
        TypedCpuFixture f,foreign;assert(typed_cpu_fixture_init(&f,gzip?"gzip_decoder_create_async":"sha256_create_async",SIZE_MAX));
        assert(typed_cpu_fixture_init(&foreign,gzip?"gzip_decoder_create_async":"sha256_create_async",SIZE_MAX));
        VM vm={.program=&f.program};Value *limit=value_size(1024);assert(limit);
        Value *created=gzip?gzip_resource_checked(&vm,"gzip_decoder_create",&limit,f.types[CPU_RESULT_GZIP]):digest_resource_checked(&vm,"sha256_create",NULL,f.types[CPU_RESULT_SHA]);
        assert(created&&value_schema(created)&&!vm.error);Value *handle=retain(created->as.named.values[0]);release(created);
        assert(value_schema(handle)&&handle->key_forbidden&&value_capture_check(&handle,1)==CAPTURE_REJECTED);
        for(size_t i=CPU_ARRAY_SHA;i<=CPU_OPTION_GZIP;i++)assert(!vm_schema_snapshot_eligible(f.types[i]));
        assert(!vm_schema_snapshot_eligible(f.types[gzip?CPU_GZIP:CPU_SHA]));
        Value *set=value_sequence(V_SET,NULL,0),*keys[]={set,handle};assert(set&&!builtin_call(&vm,"set_add",keys)&&vm.error);release(set);vm.error=NULL;
        VM foreign_vm=vm;foreign_vm.program=&foreign.program;
        Value *result=gzip?gzip_resource_call(&foreign_vm,"gzip_decoder_close",&handle):digest_resource_call(&foreign_vm,"sha256_close",&handle);
        assert(result&&!strcmp(result->as.named.name,"Error"));release(result);
        VM separate={.program=&f.program};result=gzip?gzip_resource_call(&separate,"gzip_decoder_close",&handle):digest_resource_call(&separate,"sha256_close",&handle);
        assert(result&&!strcmp(result->as.named.name,"Error"));release(result);
        Program legacy_program={0};VM legacy=vm;legacy.program=&legacy_program;
        result=gzip?gzip_resource_call(&legacy,"gzip_decoder_close",&handle):digest_resource_call(&legacy,"sha256_close",&handle);
        assert(result&&!strcmp(result->as.named.name,"Error"));release(result);
        Value *number=value_size(1);assert(number);result=gzip?gzip_stream_call(&vm,"gzip_close",&number):digest_call(&vm,"digest_close",&number);
        assert(result&&!strcmp(result->as.named.name,"Error"));release(result);release(number);
        VMSchemaHandle *stamp=value_schema(handle);value_extended(handle)->schema_type=NULL;
        result=gzip?gzip_resource_call(&vm,"gzip_decoder_close",&handle):digest_resource_call(&vm,"sha256_close",&handle);
        assert(result&&!strcmp(result->as.named.name,"Error"));release(result);value_extended(handle)->schema_type=stamp;
        VMSchemaHandle *foreign_stamp=foreign.types[gzip?CPU_GZIP:CPU_SHA];assert(vm_schema_handle_retain(foreign_stamp));
        value_extended(handle)->schema_type=foreign_stamp;bool foreign_matches=false;
        assert(vm_schema_runtime_check(foreign_stamp,handle,&foreign_matches)==SCHEMA_OK&&!foreign_matches);
        result=gzip?gzip_resource_call(&vm,"gzip_decoder_close",&handle):digest_resource_call(&vm,"sha256_close",&handle);
        assert(result&&!strcmp(result->as.named.name,"Error"));release(result);value_extended(handle)->schema_type=stamp;vm_schema_handle_release(foreign_stamp);

        result=gzip?gzip_resource_call(&vm,"gzip_decoder_close",&handle):digest_resource_call(&vm,"sha256_close",&handle);
        assert(result&&!strcmp(result->as.named.name,"Ok"));release(result);
        bool matches=false;assert(vm_schema_runtime_check(value_schema(handle),handle,&matches)==SCHEMA_OK&&matches);
        result=gzip?gzip_resource_call(&vm,"gzip_decoder_close",&handle):digest_resource_call(&vm,"sha256_close",&handle);
        assert(result&&!strcmp(result->as.named.name,"Error"));release(result);
        digest_destroy(&vm);gzip_stream_destroy(&vm);vm_schema_budget_close(f.budget);typed_cpu_fixture_destroy(&f);typed_cpu_fixture_destroy(&foreign);
        assert(vm_schema_runtime_check(value_schema(handle),handle,&matches)==SCHEMA_OK&&matches);release(handle);release(limit);
        assert(typed_cpu_fixture_init(&f,gzip?"gzip_decoder_create_async":"sha256_create_async",SIZE_MAX));vm=(VM){.program=&f.program};limit=value_size(1024);assert(limit);const char *error=NULL;
        VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],gzip?&limit:NULL,NULL,NULL,&error);assert(execution);
        assert(vm_execution_advance(execution,1000)==VM_YIELDED);assert(gzip?vm.gzip_streams!=NULL:vm.digests!=NULL);
        assert(vm_execution_destroy(execution)&&!vm.digests&&!vm.gzip_streams);release(limit);typed_cpu_fixture_destroy(&f);
    }
    puts("typed CPU resources: owner isolation, expired stamps, payload exclusions and async cancellation passed");
}

static void cpu_resources_source(Program *program)
{
    Function *entry=program_function(program,"entry");
    if(!entry&&program->typed_version!=10)for(size_t i=0;i<program->count;i++) {
        const char *name=program->functions[i].name;size_t n=strlen(name);
        if(n>=6&&!strcmp(name+n-6,"_entry")){assert(!entry);entry=&program->functions[i];}
    }
    assert(entry);VM vm={.program=program};Value *result=NULL;const char *error=NULL;size_t observed[2]={0};
    if(!entry->is_async)result=execute(&vm,entry,NULL);
    else {
        VMExecution *execution=vm_execution_create_async(&vm,entry,NULL,NULL,NULL,&error);assert(execution);VMExecutionStatus state=VM_YIELDED;
        for(size_t i=1;i<1000000&&state==VM_YIELDED;i++) {
            state=vm_execution_advance(execution,1);
            if(vm.digests&&!observed[0])observed[0]=i;
            if(vm.gzip_streams&&!observed[1])observed[1]=i;
        }
        if(state==VM_COMPLETED)result=retain(vm_execution_result(execution));
        assert(vm_execution_destroy(execution));assert(!vm.digests&&!vm.gzip_streams);
    }
    if(vm.error)fprintf(stderr,"typed CPU resources: %s\n",vm.error);
    assert(result&&!vm.error&&result->kind==V_RECORD&&(program->typed_version!=10||value_schema(result)));
    Value *expected=value_size(7);assert(expected);
    if(value_equal(result->as.named.values[0],expected)!=VALUE_EQUAL){size_t actual=0;value_index(result->as.named.values[0],&actual);fprintf(stderr,"CPU source returned %zu\n",actual);}
    assert(value_equal(result->as.named.values[0],expected)==VALUE_EQUAL);release(expected);release(result);
    if(entry->is_async)for(size_t stage=0;stage<2;stage++) {
        assert(observed[stage]);vm=(VM){.program=program};VMExecution *execution=vm_execution_create_async(&vm,entry,NULL,NULL,NULL,&error);assert(execution);
        for(size_t i=0;i<observed[stage];i++)assert(vm_execution_advance(execution,1)==VM_YIELDED);
        assert(stage?vm.gzip_streams!=NULL:vm.digests!=NULL);assert(vm_execution_destroy(execution));assert(!vm.digests&&!vm.gzip_streams);
    }
    puts("CPU resource source: exact results, bounded async yields and observed resource cancellation passed");
}
static void arithmetic_guard_contracts(void)
{
    TypedArithmeticGuardFixture f; assert(typed_arithmetic_guard_fixture_init(&f));
    Value *six = value_size(6), *seven = value_size(7), *out = NULL; assert(six && seven);
    Value *signed_six = value_big(V_INT, &six->as.integer); assert(signed_six);
    bool matches = false;
    assert(vm_schema_runtime_check(f.natural_guard, six, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.integer_guard, signed_six, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.integer_guard, seven, &matches) == SCHEMA_OK && !matches);
    assert(vm_schema_convert(f.nat, f.natural_guard, six, &out) == SCHEMA_OK && out == six); release(out); out = NULL;
    Value *box = NULL, *cell = NULL;
    assert(vm_schema_record_create(f.box, &six, 1, &box) == SCHEMA_OK);
    assert(vm_schema_record_create(f.box, &seven, 1, &out) == SCHEMA_INVALID && !out);
    assert(vm_schema_state_create(f.state, six, &cell) == SCHEMA_OK);
    StateReservation held = {0}; assert(state_reserve(cell, &held) == STATE_OK);
    assert(state_commit(&held, seven) == STATE_INVALID && held.cell == cell); state_abort(&held);
    VMSnapshotBudget *snapshots = vm_snapshot_budget_create(65536, 16, 128); assert(snapshots);
    assert(vm_snapshot_create(snapshots, f.integer_guard, seven, &out) == SNAPSHOT_INVALID && !out);
    assert(vm_snapshot_create(snapshots, f.box, box, &out) == SNAPSHOT_OK); release(out); out = NULL;
    vm_snapshot_budget_release(snapshots); release(box);
    VMSchemaHandle *escaped = f.integer_guard; assert(vm_schema_handle_retain(escaped));
    vm_schema_budget_close(f.budget); typed_arithmetic_guard_fixture_destroy(&f);
    StateStatus status; out = state_read(cell, &status); assert(out == six && status == STATE_OK); release(out);
    assert(vm_schema_runtime_check(escaped, signed_six, &matches) == SCHEMA_OK && matches);
    release(cell); vm_schema_handle_release(escaped);
    /* Old compact equality remains mathematical; new term equality preserves
     * ordinary dynamic integer kinds, including an Int contract holding Nat. */
    VMSchemaGuardNode equality[] = {{GUARD_CANDIDATE, 0, 0, ""}, {GUARD_NAT_LITERAL, 0, 0, "6"}, {GUARD_TERM_EQ, 0, 1, ""}};
    assert(typed_arithmetic_guard_fixture_nodes(&f, equality, 3));
    assert(vm_schema_runtime_check(f.integer_guard, six, &matches) == SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(f.integer_guard, signed_six, &matches) == SCHEMA_OK && !matches);
    typed_arithmetic_guard_fixture_destroy(&f);
    VMSchemaGuardNode lazy[] = {{GUARD_EQ, 0, 0, "0"}, {GUARD_CANDIDATE, 0, 0, ""},
        {GUARD_NAT_LITERAL, 0, 0, "1"}, {GUARD_SUB, 1, 2, ""},
        {GUARD_NAT_LITERAL, 0, 0, "0"}, {GUARD_TERM_GE, 3, 4, ""}, {GUARD_OR, 0, 5, ""}};
    Value *zero = value_size(0); assert(zero && typed_arithmetic_guard_fixture_nodes(&f, lazy, 7));
    assert(vm_schema_runtime_check(f.integer_guard, zero, &matches) == SCHEMA_OK && matches);
    typed_arithmetic_guard_fixture_destroy(&f);
    assert(typed_arithmetic_guard_fixture_nodes(&f, lazy + 1, 1) == false); /* Numeric root forbidden. */
    typed_arithmetic_guard_fixture_destroy(&f);
    VMSchemaGuardNode underflow[] = {{GUARD_CANDIDATE, 0, 0, ""}, {GUARD_NAT_LITERAL, 0, 0, "1"},
        {GUARD_SUB, 0, 1, ""}, {GUARD_NAT_LITERAL, 0, 0, "0"}, {GUARD_TERM_GE, 2, 3, ""}};
    assert(typed_arithmetic_guard_fixture_nodes(&f, underflow, 5));
    assert(vm_schema_runtime_check(f.integer_guard, zero, &matches) == SCHEMA_INVALID && !matches);
    Value *signed_zero = value_big(V_INT, &zero->as.integer); assert(signed_zero);
    assert(vm_schema_runtime_check(f.integer_guard, signed_zero, &matches) == SCHEMA_OK && !matches);
    release(signed_zero); typed_arithmetic_guard_fixture_destroy(&f);
    /* Seventeen 512-limb reservations exceed the arena before exhausting work.
     * Inputs are real, canonical numbers; no fake limb pointer is inspected. */
    VMSchemaGuardNode chain[20] = {{GUARD_CANDIDATE, 0, 0, ""}, {GUARD_NAT_LITERAL, 0, 0, "0"}};
    for (size_t i = 2; i < 19; i++) chain[i] = (VMSchemaGuardNode){GUARD_ADD, i == 2 ? 0 : (uint32_t)i - 1, 1, ""};
    chain[19] = (VMSchemaGuardNode){GUARD_TERM_EQ, 18, 0, ""};
    assert(typed_arithmetic_guard_fixture_nodes(&f, chain, 20));
    Value *huge = value_new(V_NAT); assert(huge);
    huge->as.integer = (PnBigInt){1, 511, calloc(511, sizeof(uint32_t))}; assert(huge->as.integer.limbs);
    huge->as.integer.limbs[510] = 1;
    size_t work = 0;
    assert(vm_schema_runtime_check_work(f.natural_guard, huge, &matches, &work) == SCHEMA_LIMIT && !matches && work < VM_SCHEMA_MAX_VALUE_WORK);
    release(huge); typed_arithmetic_guard_fixture_destroy(&f);
    release(six); release(seven); release(signed_six); release(zero);
    arithmetic_fixed_comparisons();
    puts("typed arithmetic guards: exact fractions, dynamic kinds, lazy underflow, arena/work bounds and escaped lifetime passed");
}

static bool tcp_test_wait(void *context, Value *limit, const char **error)
{
    NativeAwaitWait *wait = context;
    assert(limit && limit->kind == V_NAT);
    wait->calls++;
    assert(vm_execution_advance(wait->execution, 1) == VM_BUSY);
    assert(!vm_execution_destroy(wait->execution));
    if (wait->reject) { *error = "test registration failure"; return false; }
    return true;
}

static void tcp_contracts(void)
{
    TypedTcpFixture f, foreign; assert(typed_tcp_fixture_init(&f) && typed_tcp_fixture_init(&foreign));
    VM vm = {.program=&f.program}; const char *error=NULL;
    Value *limit=value_size(16); assert(limit);
    size_t baseline=vm_schema_budget_used(f.budget);
    for (size_t mode=0; mode<5; mode++) {
        NativeAwaitWait wait={.reject=mode==1};
        vm.error=NULL;
        wait.execution=vm_execution_create_async(&vm,&f.functions[3],&limit,tcp_test_wait,&wait,&error);
        assert(wait.execution && vm_execution_enable_server_reads(wait.execution));
        assert(vm_execution_advance(wait.execution,10)==(mode==1?VM_TRAPPED:VM_WAITING));
        assert(wait.calls==1);
        if (mode!=1 && mode!=2) {
            Value *raw=vm_fake_read_result(mode==3); assert(raw);
            if (mode==4) {
                Value *wrong=value_size(7); assert(wrong);
                release(raw->as.named.values[0]); raw->as.named.values[0]=wrong;
            }
            assert(vm_execution_complete_read(wait.execution,raw)); release(raw);
            assert(!vm_execution_complete_read(wait.execution,NULL));
            if (mode==4) assert(vm.error);
            else {
                assert(vm_execution_advance(wait.execution,10)==VM_COMPLETED);
                Value *result=vm_execution_result(wait.execution); bool matches=false;
                assert(result && value_schema(result) && vm_schema_runtime_check(f.types[TCP_RESULT_BYTES],result,&matches)==SCHEMA_OK && matches);
            }
        }
        assert(vm_execution_destroy(wait.execution));
        assert(vm_schema_budget_used(f.budget)==baseline);
    }
    Value *echo=NULL,*ready=NULL,*other=NULL;
    assert(vm_schema_callable_create(f.types[TCP_CALLBACK],1,"peer",&echo)==SCHEMA_OK);
    assert(vm_schema_callable_create(f.types[TCP_READY_CALLBACK],2,"ready",&ready)==SCHEMA_OK);
    assert(vm_schema_callable_create(foreign.types[TCP_CALLBACK],1,"peer",&other)==SCHEMA_OK);
    Value *address=value_data(V_STR,(const uint8_t *)"127.0.0.1",9); assert(address);
    VMTcpServerLimits limits={.clients=1,.concurrency=1,.request_limit=16,.response_limit=16,
        .client_timeout_ms=50,.admission_timeout_ms=50,.drain_ms=0};
    /* Wrong/foreign/stampless callbacks fail before any listener is opened. */
    VMCallable rejected[]={{&f.functions[1],NULL},{&f.functions[1],other},{&f.functions[2],ready}};
    for (size_t i=0;i<3;i++) {
        VMTcpServer *server=tcp_server_start(&vm,rejected[i],address,12345,limits,false);
        assert(server && tcp_server_done(server) && tcp_server_error(server)); tcp_server_destroy(server);
    }
    Value *unit=value_unit();
    Value *inner=named_value(V_VARIANT,"Ok",NULL,&unit,1); assert(inner);
    Value *array=value_sequence(V_ARRAY,&inner,1); assert(array);
    Value *raw=named_value(V_VARIANT,"Ok",NULL,&array,1),*checked=NULL; assert(raw);
    assert(typed_tcp_result(f.types[TCP_RESULT_OUTCOMES],raw,&checked)==SCHEMA_OK);
    assert(value_schema(checked) && value_schema(checked->as.named.values[0]->as.sequence.items[0]));
    Value *rejected_value=NULL;
    assert(typed_tcp_result(f.types[TCP_RESULT_OUTCOMES],checked,&rejected_value)==SCHEMA_INVALID && !rejected_value);
    release(raw);release(array);release(inner);release(echo);release(ready);release(other);release(address);release(limit);
    /* Closed contracts, escaped payload stamps and release outlive Program. */
    typed_tcp_fixture_destroy(&f); typed_tcp_fixture_destroy(&foreign); release(checked);
    assert(typed_tcp_fixture_init(&f));
    size_t owner_charge=vm_schema_budget_used(f.budget); typed_tcp_fixture_destroy(&f);
    for(size_t spare=2*sizeof(ExtendedValue)-1;spare<=2*sizeof(ExtendedValue);spare++) {
        assert(typed_tcp_fixture_init_limit(&f,owner_charge+spare));
        Value *u=value_unit(),*item=named_value(V_VARIANT,"Ok",NULL,&u,1);
        assert(item);
        Value *items=value_sequence(V_ARRAY,&item,1); assert(items);
        Value *source=named_value(V_VARIANT,"Ok",NULL,&items,1),*output=NULL; assert(source);
        VMSchemaStatus status=typed_tcp_result(f.types[TCP_RESULT_OUTCOMES],source,&output);
        assert(status==(spare<2*sizeof(ExtendedValue)?SCHEMA_LIMIT:SCHEMA_OK));
        assert(vm_schema_budget_used(f.budget)==owner_charge+(output?2*sizeof(ExtendedValue):0));
        release(output);release(source);release(items);release(item);
        assert(vm_schema_budget_used(f.budget)==owner_charge); typed_tcp_fixture_destroy(&f);
    }
    puts("typed TCP contracts: checked completion, cancellation, reentry, callback authority and escaped results passed");
}

static size_t typed_tcp_port(void);
static void tcp_error_entry(Program *program, bool port_argument)
{
    VM vm={.program=program}; const char *error=NULL;
    Value *port=port_argument ? value_size(typed_tcp_port()) : NULL;
    assert(!port_argument || port);
    VMExecution *execution=vm_execution_create_async(&vm,program_function(program,"entry"),port_argument ? &port : NULL,NULL,NULL,&error);
    release(port);
    assert(execution && vm_execution_enable_tcp(execution) && vm_execution_enable_server(execution));
    VMExecutionStatus state=VM_YIELDED;
    for (size_t turns=0;turns<20000 && (state==VM_YIELDED || state==VM_WAITING);turns++) {
        state=vm_execution_advance(execution,1);
        if (state==VM_WAITING) {
            vm_execution_poll_network(execution,0);
            vm_execution_pump_server(execution,1,0);
            state=vm_execution_advance(execution,1);
        }
    }
    if (vm.error) fprintf(stderr,"typed TCP source: %s\n",vm.error);
    assert(state==VM_COMPLETED && !vm.error);
    Value *result=vm_execution_result(execution),*expected=value_size(7); assert(expected);
    assert(result && result->kind==V_RECORD && value_schema(result) && value_equal(result->as.named.values[0],expected)==VALUE_EQUAL);
    release(expected); assert(vm_execution_destroy(execution));
    puts("typed TCP source native errors passed");
}

#ifndef __wasi__
static size_t typed_tcp_port(void)
{
    int fd=socket(AF_INET,SOCK_STREAM,0); assert(fd>=0);
    struct sockaddr_in address={.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
    assert(!bind(fd,(struct sockaddr *)&address,sizeof(address)));
    socklen_t size=sizeof(address); assert(!getsockname(fd,(struct sockaddr *)&address,&size));
    close(fd); return ntohs(address.sin_port);
}
static void tcp_source_entry(Program *program, bool worker_error)
{
    VM server_vm={.program=program},client_vm={.program=program}; const char *error=NULL;
    Value *port=value_size(typed_tcp_port()); assert(port);
    VMExecution *server=vm_execution_create_async(&server_vm,program_function(program,"serve"),&port,NULL,NULL,&error);
    assert(server && vm_execution_enable_tcp(server) && vm_execution_enable_server(server));
    VMExecutionStatus ss=VM_YIELDED,cs=VM_YIELDED;
    size_t startup=0;
    while(ss==VM_YIELDED && startup++<20000) ss=vm_execution_advance(server,1);
    assert(ss==VM_WAITING && !server_vm.error);
    VMExecution *client=vm_execution_create_async(&client_vm,program_function(program,"entry"),&port,NULL,NULL,&error);
    assert(client && vm_execution_enable_tcp(client));
    bool stopped=false;
    for(size_t turns=0;turns<20000 && (ss!=VM_COMPLETED || cs!=VM_COMPLETED);turns++) {
        if(cs==VM_YIELDED) cs=vm_execution_advance(client,1);
        else if(cs==VM_WAITING) { vm_execution_poll_network(client,0); cs=vm_execution_advance(client,1); }
        if(cs==VM_COMPLETED && !stopped) { vm_execution_stop_server(server); stopped=true; }
        if(ss==VM_YIELDED) ss=vm_execution_advance(server,1);
        else if(ss==VM_WAITING) {
            vm_execution_pump_server(server,1,1); ss=vm_execution_advance(server,1);
        }
        if(server_vm.error || client_vm.error) {
            fprintf(stderr,"typed TCP loopback server=%s client=%s\n",server_vm.error?server_vm.error:"ok",client_vm.error?client_vm.error:"ok");
            assert(false);
        }
    }
    assert(cs==VM_COMPLETED && ss==VM_COMPLETED);
    Value *result=vm_execution_result(client),*expected=value_size(7); assert(expected);
    assert(result && result->kind==V_RECORD && value_schema(result) && value_equal(result->as.named.values[0],expected)==VALUE_EQUAL);
    release(expected);
    Value *report=vm_execution_result(server); assert(report && value_schema(report) && !strcmp(report->as.named.name,"Ok"));
    Value *payload=report->as.named.values[0];
    if(payload->kind==V_ARRAY) {
        assert(payload->as.sequence.count==1);
        assert(value_schema(payload->as.sequence.items[0]) && !strcmp(payload->as.sequence.items[0]->as.named.name,worker_error ? "Error" : "Ok"));
    } else {
        assert(payload->kind==V_RECORD && value_schema(payload) && !strcmp(payload->as.named.name,"TcpServiceSummary"));
        size_t accepted=0,succeeded=0,failed=1;
        assert(value_index(payload->as.named.values[0],&accepted) && value_index(payload->as.named.values[1],&succeeded) &&
               value_index(payload->as.named.values[2],&failed) && accepted==1 && succeeded==1 && failed==0);
    }
    assert(vm_execution_destroy(client) && vm_execution_destroy(server));
    /* Cancel each caller bytecode yield, then the live listening wait. */
    for(size_t stop=1;stop<=startup;stop++) {
        server_vm.error=NULL;
        server=vm_execution_create_async(&server_vm,program_function(program,"serve"),&port,NULL,NULL,&error);
        assert(server && vm_execution_enable_tcp(server) && vm_execution_enable_server(server));
        ss=vm_execution_advance(server,stop); assert(ss==VM_YIELDED || ss==VM_WAITING);
        if(ss==VM_WAITING) vm_execution_pump_server(server,1,0);
        assert(vm_execution_destroy(server));
    }
    release(port);
    puts("typed TCP loopback: checked callbacks, native results, budget-one scheduling and cancellation passed");
}
#endif

#ifndef __wasi__
enum HttpSourceCase { HTTP_SETUP, HTTP_REQUEST, HTTP_EXIT };
static void http_source_entry(Program *program, enum HttpSourceCase scenario)
{
    struct VMHttpRuntime runtime={0}; VM vm={.program=program,.http_runtime=&runtime}; const char *error=NULL;
    Value *port=value_size(typed_tcp_port()); assert(port);
    VMExecution *execution=vm_execution_create_async(&vm,program_function(program,"entry"),&port,NULL,NULL,&error);
    assert(execution && vm_execution_enable_tcp(execution) && vm_execution_enable_server(execution));
    runtime.owner=execution;
    VMExecutionStatus state=VM_YIELDED; size_t turns=0;
    bool observed[3]={false,false,false};
    do {
        bool active=http_runtime_active(&runtime);
        bool network=state==VM_WAITING && vm_execution_poll_network(execution,0);
        observed[0] |= active;
        observed[1] |= active && state==VM_WAITING && network;
        observed[2] |= active && state==VM_WAITING && !network;
        http_runtime_pump(&runtime,1,state==VM_WAITING?1:0);
        state=vm_execution_advance(execution,1);
        if(vm.error || runtime.error) fprintf(stderr,"typed HTTP source: %s / %s\n",vm.error?vm.error:"ok",runtime.error?runtime.error:"ok");
        assert(!runtime.error && !vm.error && ++turns<40000);
    } while(state==VM_YIELDED || state==VM_WAITING);
    if (scenario == HTTP_EXIT) {
        assert(observed[0] && state == VM_EXITED && vm_execution_exit_status(execution) == 23);
        assert(!vm_execution_result(execution) && vm_execution_advance(execution, 1) == VM_EXITED);
        http_runtime_destroy(&runtime);
        assert(vm_execution_destroy(execution));
        release(port);
        return;
    }
    assert(state==VM_COMPLETED && !http_runtime_active(&runtime));
    if(scenario == HTTP_SETUP) assert(!observed[0]&&!observed[1]&&!observed[2]);
    else assert(observed[0]&&observed[1]&&observed[2]);
    Value *result=vm_execution_result(execution),*expected=value_size(7); assert(expected);
    assert(result && result->kind==V_RECORD && value_schema(result) && value_equal(result->as.named.values[0],expected)==VALUE_EQUAL);
    release(expected); http_runtime_destroy(&runtime); assert(vm_execution_destroy(execution));
    /* Cover caller cancellation before and during listener ownership; a bounded
     * prefix avoids replaying all parser instructions for each source fixture. */
    for(size_t stop=1;stop<=64;stop++) {
        runtime=(struct VMHttpRuntime){0}; vm.error=NULL;
        execution=vm_execution_create_async(&vm,program_function(program,"entry"),&port,NULL,NULL,&error);
        assert(execution && vm_execution_enable_tcp(execution) && vm_execution_enable_server(execution)); runtime.owner=execution;
        state=vm_execution_advance(execution,stop); assert(state==VM_YIELDED || state==VM_WAITING || state==VM_COMPLETED);
        if(http_runtime_active(&runtime)) http_runtime_pump(&runtime,1,0);
        http_runtime_destroy(&runtime); assert(vm_execution_destroy(execution));
    }
    for(size_t stage=0;stage<3;stage++) if(observed[stage]) {
        runtime=(struct VMHttpRuntime){0};vm.error=NULL;
        execution=vm_execution_create_async(&vm,program_function(program,"entry"),&port,NULL,NULL,&error);
        assert(execution&&vm_execution_enable_tcp(execution)&&vm_execution_enable_server(execution));runtime.owner=execution;
        state=VM_YIELDED;bool reached=false;
        for(size_t step=0;step<40000 && !reached;step++) {
            bool active=http_runtime_active(&runtime);
            bool network=state==VM_WAITING&&vm_execution_poll_network(execution,0);
            reached=active && (stage==0 || (state==VM_WAITING && (stage==1?network:!network)));
            if(reached)break;
            http_runtime_pump(&runtime,1,state==VM_WAITING?1:0);
            state=vm_execution_advance(execution,1);
            assert(!runtime.error&&!vm.error&&(state==VM_YIELDED||state==VM_WAITING));
        }
        assert(reached); /* Listener, live client/read, or pending close/destroy. */
        http_runtime_destroy(&runtime);assert(vm_execution_destroy(execution));
    }
    release(port); puts("typed HTTP source: routed callbacks, host lifecycle, budget-one scheduling and cancellation passed");
}
#endif

static void http_native_classifier_contracts(void)
{
    static const struct { const char *name; int id; } expected[] = {
        {"http_state_create", 0}, {"http_state_context", 1}, {"http_state_setup_error", 2},
        {"http_state_fail_setup", 3}, {"http_state_register", 4}, {"http_writer_get_status", 5},
        {"http_writer_get_headers", 6}, {"http_writer_reject", 7}, {"http_writer_status", 8},
        {"http_writer_headers", 9}, {"http_writer_commit", 10}, {"http_connection_writer", 11},
        {"http_connection_routes", 12}, {"http_connection_fallback", 13}, {"http_connection_admit", 14},
        {"http_connection_invoke", 15}, {"http_listen_ordinary", 16}, {"http_listen_contextual", 17},
        {"http_close", 18}, {"http_destroy", 19}, {"http_body", 20}, {"http_body_size", 21},
        {"http_body_append", 22}, {"http_connection_continue", 23}, {"http_transport_exchange", 24},
        {"http_stream_open", 25}, {"http_stream_read", 26}, {"http_stream_close", 27},
        {"http_stream_open_typed", 28}, {"http_stream_read_typed", 29}, {"http_stream_close_typed", 30},
        {"http_stream_open_async", 31}, {"http_stream_read_async", 32}, {"http_stream_close_async", 33}
    };
    for (size_t i = 0; i < sizeof(expected) / sizeof(*expected); i++)
        assert(typed_http_native(expected[i].name) == expected[i].id);
    static const char *const rejected[] = {
        NULL, "", "h", "ht", "htt", "http", "http_", "len", "print",
        "https_state_create", "HTTP_state_create", "xhttp_state_create",
        "http_state_create_extra", "$http_transport_exchange", "http_bytes_slice"
    };
    for (size_t i = 0; i < sizeof(rejected) / sizeof(*rejected); i++)
        assert(typed_http_native(rejected[i]) == -1);
}

static void http_contracts(void)
{
    http_native_classifier_contracts();
    TypedHttpFixture f,foreign;assert(typed_http_fixture_init(&f)&&typed_http_fixture_init(&foreign));
    VM vm={.program=&f.program},other_vm={.program=&foreign.program};const char *error=NULL;
    Value *address=value_data(V_STR,(const uint8_t *)"127.0.0.1",9),*port=value_size(12345),*handler=NULL;
    assert(address&&port&&vm_schema_callable_create(f.types[HTTP_HANDLER],0,"handler",&handler)==SCHEMA_OK);
    Value *server=typed_http_server(&f,address,port);assert(server&&server->key_forbidden);
    Value *method=value_data(V_STR,(const uint8_t *)"GET",3),*path=value_data(V_STR,(const uint8_t *)"/",1);assert(method&&path);
    Value *args[]={server,method,path,handler};Value *done=builtin_call(&vm,"http_state_register",args);
    assert(done&&!vm.error&&server->as.http_state->route_count==1);release(done);
    args[3]=port;assert(!builtin_call(&vm,"http_state_register",args)&&vm.error);vm.error=NULL;
    assert(!http_state_register(server->as.http_state,method,path,port)&&server->as.http_state->route_count==1);
    assert(!builtin_call(&other_vm,"http_state_context",args)&&other_vm.error);
    Program legacy={0};VM legacy_vm={.program=&legacy};assert(!builtin_call(&legacy_vm,"http_state_context",args)&&legacy_vm.error);
    Value *raw=value_new(V_HTTP_STATE);assert(raw);raw->as.http_state=http_state_create(address,port,value_unit());assert(raw->as.http_state);
    args[0]=raw;assert(!builtin_call(&vm,"http_state_context",args)&&vm.error);vm.error=NULL;release(raw);
    VMExecution *execution=vm_execution_create(&vm,&f.functions[1],NULL,NULL,NULL,&error);assert(execution);
    vm.execution=execution;
    Value *connection=NULL,*writer=NULL;
    assert(vm_schema_host_create(f.types[HTTP_CONNECTION],&connection)==SCHEMA_OK);
    connection->as.http_connection=calloc(1,sizeof(VMHttpConnection));assert(connection->as.http_connection);
    assert(vm_schema_host_create(f.types[HTTP_RESPONSE],&writer)==SCHEMA_OK);
    writer->as.http_writer=http_writer_create();assert(writer->as.http_writer&&http_value_bind(writer)&&http_value_bind(connection));
    connection->as.http_connection->server=server->as.http_state;
    connection->as.http_connection->execution=execution;connection->as.http_connection->writer=retain(writer);
    writer->as.http_writer->execution=execution;
    args[0]=writer;Value *status=builtin_call(&vm,"http_writer_get_status",args);assert(status&&!vm.error);release(status);
    vm.execution=NULL;assert(!builtin_call(&vm,"http_writer_get_status",args)&&vm.error);vm.error=NULL;vm.execution=execution;
    other_vm.error=NULL;
    assert(!builtin_call(&other_vm,"http_writer_get_status",args)&&other_vm.error);
    vm.execution=NULL;args[0]=connection;
    assert(!builtin_call(&vm,"http_body",args)&&vm.error);vm.error=NULL;vm.execution=execution;args[0]=writer;
    http_connection_end(connection->as.http_connection);
    assert(!builtin_call(&vm,"http_writer_get_status",args)&&vm.error);vm.error=NULL;
    args[0]=connection;assert(!builtin_call(&vm,"http_body",args)&&vm.error);vm.error=NULL;
    vm.execution=NULL;assert(vm_execution_destroy(execution));
    assert(!vm_schema_snapshot_eligible(f.types[HTTP_SERVER])&&!vm_schema_snapshot_eligible(f.types[HTTP_ARRAY])&&
           !vm_schema_snapshot_eligible(f.types[HTTP_CHOICE]));
    Value *empty=value_sequence(V_ARRAY,NULL,0),*none=NULL,*copy=NULL;assert(empty);
    assert(vm_schema_variant_create(f.types[HTTP_CHOICE],0,NULL,0,&none)==SCHEMA_OK);
    VMSnapshotBudget *snapshots=vm_snapshot_budget_create(65536,16,128);assert(snapshots);
    assert(vm_snapshot_create(snapshots,f.types[HTTP_ARRAY],empty,&copy)!=SNAPSHOT_OK&&!copy);
    assert(vm_snapshot_create(snapshots,f.types[HTTP_CHOICE],none,&copy)!=SNAPSHOT_OK&&!copy);
    vm_snapshot_budget_release(snapshots);release(empty);release(none);
    vm_schema_budget_close(f.budget);bool matches=false;
    assert(vm_schema_runtime_check(f.types[HTTP_SERVER],server,&matches)==SCHEMA_OK&&matches);
    assert(vm_schema_host_create(f.types[HTTP_RESPONSE],&copy)==SCHEMA_CLOSED&&!copy);
    release(handler);release(method);release(path);release(port);release(address);release(connection);
    typed_http_fixture_destroy(&f);typed_http_fixture_destroy(&foreign);
    /* Both expired writer and retained route/context metadata release safely
     * after the executable program and explicit owner reference are gone. */
    release(writer);release(server);
    assert(typed_http_fixture_init(&f));size_t charge=vm_schema_budget_used(f.budget);typed_http_fixture_destroy(&f);
    for(size_t spare=sizeof(ExtendedValue)-1;spare<=sizeof(ExtendedValue);spare++) {
        assert(typed_http_fixture_init_limit(&f,charge+spare));
        VMSchemaStatus result=vm_schema_host_create(f.types[HTTP_RESPONSE],&copy);
        assert(result==(spare<sizeof(ExtendedValue)?SCHEMA_LIMIT:SCHEMA_OK));release(copy);copy=NULL;
        assert(vm_schema_budget_used(f.budget)==charge);typed_http_fixture_destroy(&f);
    }
    puts("typed HTTP native ownership, expired aliases, registration, snapshot exclusion, quota and lifetime contracts passed");
}


#ifndef __wasi__
typedef struct { int listener; bool accepted; } HttpTransportPeer;
static void *http_transport_peer(void *context)
{
    HttpTransportPeer *peer=context;
    struct pollfd descriptor={.fd=peer->listener,.events=POLLIN};
    if(poll(&descriptor,1,5000)<=0)return NULL;
    int client=accept(peer->listener,NULL,NULL);if(client<0)return NULL;
    peer->accepted=true;
#ifdef SO_NOSIGPIPE
    int enabled=1;assert(!setsockopt(client,SOL_SOCKET,SO_NOSIGPIPE,&enabled,sizeof(enabled)));
#endif
    char request[4096];
    descriptor=(struct pollfd){.fd=client,.events=POLLIN};
    if(poll(&descriptor,1,5000)>0 && read(client,request,sizeof(request))>0) {
        static const char response[]="HTTP/1.1 200 OK\r\nContent-Length: 5\r\nConnection: close\r\n\r\nhello";
        size_t sent=0;
        while(sent<sizeof(response)-1) {
#ifdef MSG_NOSIGNAL
            ssize_t n=send(client,response+sent,sizeof(response)-1-sent,MSG_NOSIGNAL);
#else
            ssize_t n=write(client,response+sent,sizeof(response)-1-sent);
#endif
            if(n<=0)break;
            sent+=(size_t)n;
        }
    }
    close(client);return NULL;
}
static int host_helper(const char *mode)
{
    if(!strcmp(mode,"echo")){char bytes[4096];size_t count;while((count=fread(bytes,1,sizeof(bytes),stdin)))if(fwrite(bytes,1,count,stdout)!=count)return 2;return ferror(stdin)?2:0;}
    if(!strcmp(mode,"exit7"))return 7;
    if(!strcmp(mode,"output")){fputs("hello",stdout);fputs("error",stderr);return 0;}
    if(!strcmp(mode,"environment")){const char *value=getenv("PANACK_TYPED_ENV");if(value)fputs(value,stdout);return 0;}
    if(!strcmp(mode,"limit")){for(size_t i=0;i<4096;i++)fputc('x',stdout);return 0;}
    return 2;
}
typedef struct {
    VMExecution *execution;
    Value *seen;
    bool reject;
} CompilerPrintWait;

static bool compiler_print_wait(void *context, Value *value, const char **error)
{
    CompilerPrintWait *wait = context;
    assert(!wait->seen);
    wait->seen = retain(value);
    assert(vm_execution_advance(wait->execution, 1) == VM_BUSY);
    if (wait->reject) *error = "print registration rejected";
    return !wait->reject;
}

static Value *compiler_helper_adapter(void *context, const char *name,
                                      Value **arguments, size_t count, const char **error)
{
    (void)error;
    assert(!strcmp(name, "print") && count == 1 && arguments[0]->kind == V_RECORD);
    (*(size_t *)context)++;
    return value_unit(); /* Deliberately violates the checked Void completion. */
}

static Value *nested_forbidden_adapter(void *context, const char *name, Value **arguments,
                                       size_t count, const char **error)
{
    (void)name; (void)arguments; (void)count; (void)error;
    (*(size_t *)context)++;
    return value_void();
}

static void nested_invocation_contracts(void)
{
    for (unsigned mode = 0; mode < 7; mode++) {
        NestedBytes child = typed_nested_child(mode);
        Program program = {0}; const char *error = NULL;
        if (!decode(child.data, child.length, &program, &error) || !verify(&program, &error)) {
            fprintf(stderr, "nested child %u: %s\n", mode, error);
            assert(false);
        }
        VM child_vm = {.program = &program};
        Value *child_result = execute(&child_vm, program_function(&program, "main"), NULL);
        if (mode == 5) assert(!child_result && child_vm.error);
        else {
            assert(child_result && !child_vm.error);
            if (mode == 1) assert(child_result->kind == V_RECORD && value_schema(child_result));
            if (mode == 2) assert(child_result->kind == V_CLOSURE && value_schema(child_result));
            if (mode == 3 || mode == 6) {
                assert(child_result->kind == V_VARIANT && !strcmp(child_result->as.named.name, "Ok"));
                assert(child_result->as.named.values[0]->kind == (mode == 3 ? V_SHA256_CONTEXT : V_GZIP_DECODER));
                assert(!child_vm.digests && !child_vm.gzip_streams);
            }
        }
        free_program(&program);
        release(child_result);
        for (unsigned with_arguments = 0; with_arguments < 2; with_arguments++) {
            TypedNestedFixture f; assert(typed_nested_fixture_init(&f, with_arguments != 0));
            Value *argument = value_data(V_STR, (const uint8_t *)"explicit", 8);
            Value *inputs[] = {value_data(V_BYTES, child.data, child.length), value_sequence(V_ARRAY, &argument, 1)};
            assert(argument && inputs[0] && inputs[1]);
            char *argv[] = {"inherited"}, *environment[] = {"NESTED=value"};
            VM vm = {.program = &f.program, .argc = 1, .argv = argv, .env_count = 1, .environment = environment};
            size_t baseline = vm_schema_budget_used(f.budget);
            Value *result = execute(&vm, &f.functions[1], inputs);
            if (mode == 5) assert(!result && vm.error);
            else assert(result && result->kind == V_VOID && !vm.error);
            assert(vm.argv == argv && vm.argc == 1 && vm.environment == environment && vm.env_count == 1);
            assert(!vm.execution && !vm.digests && !vm.gzip_streams && !vm.http_runtime);
            release(result);
            assert(vm_schema_budget_used(f.budget) == baseline);
            vm.error = NULL; size_t calls = 0; error = NULL;
            VMExecution *execution = vm_execution_create(&vm, &f.functions[1], inputs,
                                                          nested_forbidden_adapter, &calls, &error);
            assert(execution && vm_execution_advance(execution, 100) == VM_TRAPPED);
            assert(vm.error && strstr(vm.error, "nested execution is unavailable") && !calls);
            assert(vm_execution_destroy(execution));
            release(inputs[0]); release(inputs[1]); release(argument);
            typed_nested_fixture_destroy(&f);
        }
    }
    /* Observe both inherited and explicit argv through the child's own print. */
    for (unsigned explicit_arguments = 0; explicit_arguments < 2; explicit_arguments++) {
        TypedNestedFixture args_fixture;
        assert(typed_nested_fixture_init(&args_fixture, explicit_arguments != 0));
        NestedBytes echo = typed_nested_child(7);
        Value *text = value_data(V_STR, (const uint8_t *)"explicit", 8);
        Value *inputs[] = {value_data(V_BYTES, echo.data, echo.length), value_sequence(V_ARRAY, &text, 1)};
        char *argv[] = {"inherited"};
        VM parent = {.program = &args_fixture.program, .argc = 1, .argv = argv};
        FILE *capture = tmpfile(); int saved = dup(STDOUT_FILENO);
        assert(capture && saved >= 0); fflush(stdout);
        assert(dup2(fileno(capture), STDOUT_FILENO) >= 0);
        Value *completion = execute(&parent, &args_fixture.functions[1], inputs);
        fflush(stdout); assert(dup2(saved, STDOUT_FILENO) >= 0); close(saved);
        assert(completion && completion->kind == V_VOID && !parent.error && parent.argv == argv && parent.argc == 1);
        const char *expected = explicit_arguments ? "[\"explicit\"]\n" : "[\"inherited\"]\n";
        char output[64]; rewind(capture); size_t count = fread(output, 1, sizeof(output), capture);
        assert(count == strlen(expected) && !memcmp(output, expected, count));
        assert(!fclose(capture)); release(completion); release(inputs[0]); release(inputs[1]); release(text);
        typed_nested_fixture_destroy(&args_fixture);
    }
    TypedNestedFixture f; assert(typed_nested_fixture_init(&f, false));
    Value *bad = value_data(V_BYTES, (const uint8_t *)"invalid", 7);
    VM vm = {.program = &f.program};
    assert(!execute(&vm, &f.functions[1], &bad) && vm.error && !vm.execution);
    release(bad);
    NestedBytes invalid = typed_nested_child(0);
    memcpy(invalid.data + 15, "fail", 4);
    Program rejected = {0}; const char *error = NULL;
    assert(decode(invalid.data, invalid.length, &rejected, &error));
    assert(!verify(&rejected, &error)); free_program(&rejected);
    bad = value_data(V_BYTES, invalid.data, invalid.length); vm.error = NULL;
    assert(!execute(&vm, &f.functions[1], &bad) && vm.error && strstr(vm.error, "no main"));
    release(bad);
    NestedBytes child = typed_nested_child(1);
    Value *good = value_data(V_BYTES, child.data, child.length);
    vm.error = NULL;
    Value *result = execute(&vm, &f.functions[1], &good);
    assert(result && result->kind == V_VOID && !vm.error);
    release(result); release(good); typed_nested_fixture_destroy(&f);
    puts("nested invocation: checked child completion, program/resource lifetime and embedded denial passed");
}

static void compiler_helpers_contracts(void)
{
    for (unsigned mode = 0; mode < 5; mode++) {
        TypedCompilerHelpersFixture f;
        assert(typed_compiler_helpers_fixture_init(&f, "print", CH_RECORD, SIZE_MAX));
        Value *seven = value_size(7), *record = NULL;
        assert(seven && vm_schema_record_create(f.types[CH_RECORD], &seven, 1, &record) == SCHEMA_OK);
        size_t baseline = vm_schema_budget_used(f.budget);
        VM vm = {.program = &f.program};
        const char *error = NULL;
        CompilerPrintWait wait = {.reject = mode == 3};
        VMExecution *execution = vm_execution_create_pending(&vm, &f.functions[1], &record,
                                                              compiler_print_wait, &wait, &error);
        assert(execution && !error);
        wait.execution = execution;
        assert(vm_execution_advance(execution, 100) == (mode == 3 ? VM_TRAPPED : VM_WAITING));
        assert(wait.seen == record);
        if (mode != 1 && mode != 3) {
            if (mode == 4) vm_schema_budget_close(f.budget);
            assert(vm_execution_complete_print(execution, mode == 2 ? "print failed" : NULL));
            assert(vm_execution_advance(execution, 100) == (mode == 2 ? VM_TRAPPED : VM_COMPLETED));
            if (mode != 2) assert(vm_execution_result(execution)->kind == V_VOID && !vm.error);
        }
        assert(vm_execution_destroy(execution));
        release(wait.seen);
        assert(vm_schema_budget_used(f.budget) == baseline);
        release(record); release(seven);
        typed_compiler_helpers_fixture_destroy(&f);
    }
    TypedCompilerHelpersFixture f;
    assert(typed_compiler_helpers_fixture_init(&f, "print", CH_RECORD, SIZE_MAX));
    Value *seven = value_size(7), *record = NULL;
    assert(vm_schema_record_create(f.types[CH_RECORD], &seven, 1, &record) == SCHEMA_OK);
    VM vm = {.program = &f.program}; const char *error = NULL; size_t calls = 0;
    VMExecution *execution = vm_execution_create(&vm, &f.functions[1], &record,
                                                  compiler_helper_adapter, &calls, &error);
    assert(execution && vm_execution_advance(execution, 100) == VM_TRAPPED && calls == 1 && vm.error);
    assert(vm_execution_destroy(execution));
    release(record); release(seven); typed_compiler_helpers_fixture_destroy(&f);
    for (size_t status = 7; status <= 1024; status += 1017) {
        assert(typed_compiler_helpers_fixture_init(&f, "process_exit", CH_NAT, SIZE_MAX));
        Value *code = value_size(status); vm = (VM){.program = &f.program}; error = NULL;
        size_t baseline = vm_schema_budget_used(f.budget);
        execution = vm_execution_create(&vm, &f.functions[1], &code, NULL, NULL, &error);
        assert(execution && vm_execution_advance(execution, 100) == VM_EXITED);
        assert(vm_execution_exit_status(execution) == status && !vm_execution_result(execution) && !vm.error);
        assert(vm_execution_advance(execution, 1) == VM_EXITED && vm_execution_destroy(execution));
        assert(vm_schema_budget_used(f.budget) == baseline);
        release(code); typed_compiler_helpers_fixture_destroy(&f);
    }
    assert(typed_compiler_helpers_fixture_init(&f, "read_file", CH_STR, SIZE_MAX));
    Value *path = value_data(V_STR, (const uint8_t *)"/unused", 7); vm = (VM){.program = &f.program}; error = NULL;
    execution = vm_execution_create(&vm, &f.functions[1], &path, NULL, NULL, &error);
    assert(execution && vm_execution_enable_filesystem(execution));
    assert(vm_execution_advance(execution, 100) == VM_TRAPPED && vm.error);
    assert(vm_execution_destroy(execution)); release(path); typed_compiler_helpers_fixture_destroy(&f);
    puts("compiler helpers: checked print completion, adapters, terminal exit and admission passed");
}

static void compiler_helpers_source(Program *program)
{
    char root[] = "/tmp/panack-typed-compiler-helpers-XXXXXX", path[PATH_MAX];
    assert(mkdtemp(root));
    const char *names[] = {"seed.txt", "binary.dat"};
    const uint8_t binary[] = {0, 1, 255};
    for (size_t i = 0; i < 2; i++) {
        snprintf(path, sizeof(path), "%s/%s", root, names[i]);
        FILE *file = fopen(path, "wb"); assert(file);
        assert(fwrite(i ? (const void *)binary : (const void *)"hello", 1, i ? 3 : 5, file) == (i ? 3u : 5u));
        assert(!fclose(file));
    }
    Function *entry = program_function(program, "entry");
    if (!entry && program->typed_version != 10) {
        for (size_t i = 0; i < program->count; i++) {
            const char *name = program->functions[i].name; size_t n = strlen(name);
            if (n >= 6 && !strcmp(name + n - 6, "_entry")) { assert(!entry); entry = &program->functions[i]; }
        }
    }
    assert(entry);
    int saved[] = {dup(STDOUT_FILENO), dup(STDERR_FILENO)};
    FILE *output = tmpfile(), *errors = tmpfile();
    assert(saved[0] >= 0 && saved[1] >= 0 && output && errors);
    fflush(stdout); fflush(stderr);
    assert(dup2(fileno(output), STDOUT_FILENO) >= 0 && dup2(fileno(errors), STDERR_FILENO) >= 0);
    VM vm = {.program = program}; Value *argument = value_data(V_STR, (const uint8_t *)root, strlen(root));
    Value *result = execute(&vm, entry, &argument);
    fflush(stdout); fflush(stderr);
    assert(dup2(saved[0], STDOUT_FILENO) >= 0 && dup2(saved[1], STDERR_FILENO) >= 0);
    close(saved[0]); close(saved[1]);
    if (vm.error) fprintf(stderr, "compiler helper source: %s\n", vm.error);
    assert(result && !vm.error && result->kind == V_RECORD);
    size_t code = 0; assert(value_index(result->as.named.values[0], &code));
    if (code != 7) fprintf(stderr, "compiler helper source returned Box[%zu]\n", code);
    assert(code == 7 && (program->typed_version != 10 || value_schema(result)));
    const char *box = "Box";
    if (program->typed_version != 10) {
        for (size_t i = 0; i < program->count; i++) for (size_t j = 0; j < program->functions[i].ins_count; j++) {
            Instruction *instruction = &program->functions[i].ins[j];
            if (instruction->op != OP_MAKE_RECORD || !instruction->name) continue;
            size_t n = strlen(instruction->name);
            if (n >= 4 && !strcmp(instruction->name + n - 4, "_Box")) box = instruction->name;
        }
    }
    char expected[256], actual[256];
    int length = snprintf(expected, sizeof(expected), "compiler helpers\n[1, 2]\n%s(value: 7)\n", box);
    rewind(output); size_t n = fread(actual, 1, sizeof(actual), output);
    assert(n == (size_t)length && !memcmp(actual, expected, n));
    rewind(errors); n = fread(actual, 1, sizeof(actual), errors);
    assert(n == 15 && !memcmp(actual, "compiler error\n", n));
    assert(!fclose(output) && !fclose(errors)); release(result); release(argument);
    for (size_t i = 0; i < 2; i++) { snprintf(path, sizeof(path), "%s/%s", root, names[i]); assert(!unlink(path)); }
    assert(!rmdir(root));
    puts("compiler helper source: scalar paths, file operations and rendering parity passed");
}

static void invocation_source(Program *program)
{
    Function *entry=program_function(program,"entry");
    if(!entry&&program->typed_version!=10)for(size_t i=0;i<program->count;i++){
        const char *name=program->functions[i].name;size_t n=strlen(name);if(n>=6&&!strcmp(name+n-6,"_entry")){assert(!entry);entry=&program->functions[i];}
    }
    assert(entry);char *environment[]={"PANACK_TYPED_VALUE=present","PANACK_TYPED_EMPTY="},*arguments[]={"first","second"};
    VM vm={.program=program,.environment=environment,.env_count=2,.argc=2,.argv=arguments};Value *result=NULL;const char *error=NULL;
    int saved[2]={dup(STDOUT_FILENO),dup(STDERR_FILENO)};assert(saved[0]>=0&&saved[1]>=0);
    FILE *output=tmpfile(),*errors=tmpfile();assert(output&&errors);fflush(stdout);fflush(stderr);
    assert(dup2(fileno(output),STDOUT_FILENO)>=0&&dup2(fileno(errors),STDERR_FILENO)>=0);
    if(!entry->is_async)result=execute(&vm,entry,NULL);
    else {
        VMExecution *execution=vm_execution_create_async(&vm,entry,NULL,NULL,NULL,&error);assert(execution&&vm_execution_enable_console(execution));
        VMExecutionStatus state=VM_YIELDED;struct timespec delay={0,1000000};
        for(size_t i=0;i<40000&&(state==VM_YIELDED||state==VM_WAITING);i++){
            if(state==VM_WAITING){assert(vm_execution_poll_network(execution,1));nanosleep(&delay,NULL);}
            state=vm_execution_advance(execution,1);
        }
        if(state==VM_COMPLETED)result=retain(vm_execution_result(execution));
        assert(vm_execution_destroy(execution));
    }
    struct timespec delay={0,1000000};
    for(size_t i=0;i<5000&&console_write_active_count();i++)nanosleep(&delay,NULL);
    assert(!console_write_active_count());
    fflush(stdout);fflush(stderr);assert(dup2(saved[0],STDOUT_FILENO)>=0&&dup2(saved[1],STDERR_FILENO)>=0);close(saved[0]);close(saved[1]);
    if(vm.error)fprintf(stderr,"invocation source: %s\n",vm.error);
    assert(result&&!vm.error&&result->kind==V_RECORD&&(program->typed_version!=10||value_schema(result)));size_t code=0;assert(value_index(result->as.named.values[0],&code));
    if(code!=7)fprintf(stderr,"invocation source returned Box[%zu]\n",code);
    assert(code==7);
    release(result);
    char bytes[64];rewind(output);size_t n=fread(bytes,1,sizeof(bytes),output);assert(entry->is_async?(n==21&&!memcmp(bytes,"typed invocation out\n",21)):n==0);
    rewind(errors);n=fread(bytes,1,sizeof(bytes),errors);assert(entry->is_async?(n==21&&!memcmp(bytes,"typed invocation err\n",21)):n==0);
    assert(!fclose(output)&&!fclose(errors));puts("invocation source: time, environment, arguments and output parity passed");
}

static void console_process_source(Program *program,const char *executable)
{
    char directory[]="/tmp/panack-typed-console-process-XXXXXX",absolute[PATH_MAX];assert(mkdtemp(directory)&&realpath(executable,absolute));
    const char *prior=getenv("PANACK_TYPED_ENV");char *saved_environment=prior?strdup(prior):NULL;assert(!prior||saved_environment);
    assert(!setenv("PANACK_TYPED_ENV","parent",1));
    int saved[3],input[2];for(int i=0;i<3;i++){saved[i]=dup(i);assert(saved[i]>=0);}assert(!pipe(input));
    assert(write(input[1],"hello",5)==5&&!close(input[1])&&dup2(input[0],STDIN_FILENO)>=0&&!close(input[0]));
    FILE *output=tmpfile(),*errors=tmpfile();assert(output&&errors);fflush(stdout);fflush(stderr);
    assert(dup2(fileno(output),STDOUT_FILENO)>=0&&dup2(fileno(errors),STDERR_FILENO)>=0);
    Value *args[]={value_data(V_PATH,(const uint8_t *)absolute,strlen(absolute)),value_data(V_PATH,(const uint8_t *)directory,strlen(directory))};assert(args[0]&&args[1]);
    Function *entry=program_function(program,"entry");
    if(!entry&&program->typed_version!=10)for(size_t i=0;i<program->count;i++) {
        const char *name=program->functions[i].name;size_t n=strlen(name);
        if(n>=6&&!strcmp(name+n-6,"_entry")){assert(!entry);entry=&program->functions[i];}
    }
    assert(entry);char *environment[]={"PANACK_TYPED_ENV=parent"};VM vm={.program=program,.environment=environment,.env_count=1};Value *result=NULL;const char *error=NULL;
    if(!entry->is_async)result=execute(&vm,entry,args);
    else {
        VMExecution *execution=vm_execution_create_async(&vm,entry,args,NULL,NULL,&error);assert(execution);
        assert(vm_execution_enable_console_input(execution)&&vm_execution_enable_console(execution)&&vm_execution_enable_process(execution));
        VMExecutionStatus state=VM_YIELDED;struct timespec delay={0,1000000};
        for(size_t i=0;i<60000&&(state==VM_YIELDED||state==VM_WAITING);i++){
            if(state==VM_WAITING){assert(vm_execution_poll_network(execution,1));nanosleep(&delay,NULL);}
            state=vm_execution_advance(execution,1);
        }
        if(state==VM_COMPLETED)result=retain(vm_execution_result(execution));
        assert(vm_execution_destroy(execution));
    }
    process_async_drain();struct timespec delay={0,1000000};
    for(size_t i=0;i<5000&&(console_read_active_count()||console_write_active_count());i++)nanosleep(&delay,NULL);
    fflush(stdout);fflush(stderr);for(int i=0;i<3;i++){assert(dup2(saved[i],i)>=0);close(saved[i]);}
    if(vm.error)fprintf(stderr,"typed console/process: %s\n",vm.error);
    assert(result&&!vm.error&&result->kind==V_RECORD&&(program->typed_version!=10||value_schema(result)));
    Value *expected=value_size(7);assert(expected);
    if(value_equal(result->as.named.values[0],expected)!=VALUE_EQUAL){size_t actual=0;value_index(result->as.named.values[0],&actual);fprintf(stderr,"console/process source returned Box[%zu], expected7\n",actual);}
    assert(value_equal(result->as.named.values[0],expected)==VALUE_EQUAL);release(expected);
    char bytes[64]={0};rewind(output);size_t n=fread(bytes,1,sizeof(bytes),output);assert(n==10&&!memcmp(bytes,"typed out\n",10));
    rewind(errors);n=fread(bytes,1,sizeof(bytes),errors);assert(n==10&&!memcmp(bytes,"typed err\n",10));
    assert(!fclose(output)&&!fclose(errors));release(result);release(args[0]);release(args[1]);
    if(saved_environment){assert(!setenv("PANACK_TYPED_ENV",saved_environment,1));free(saved_environment);}else assert(!unsetenv("PANACK_TYPED_ENV"));
    assert(!console_read_active_count()&&!console_write_active_count()&&!process_async_active_count()&&!rmdir(directory));
    puts("console/process source: checked operations, controlled child helper and stdio parity passed");
}

static void console_process_contracts(void)
{
    TypedFilesystemFixture f,foreign;
    assert(typed_filesystem_fixture_init(&f,"console_input_async",FS_RESULT_INPUT,SIZE_MAX));
    assert(typed_filesystem_fixture_init(&foreign,"console_input_async",FS_RESULT_INPUT,SIZE_MAX));
    const uint8_t embedded[]={ 'a', 0, 'b' };
    Value *bytes=value_data(V_BYTES,embedded,sizeof(embedded)),*option=named_value(V_VARIANT,"Some",NULL,&bytes,1);
    Value *raw=named_value(V_VARIANT,"Ok",NULL,&option,1),*checked=NULL,*bad=NULL;assert(bytes&&option&&raw);
    assert(typed_host_result(f.types[FS_RESULT_INPUT],raw,&checked)==SCHEMA_OK);
    Value *preserved=checked->as.named.values[0]->as.named.values[0];
    assert(preserved->as.bytes.length==sizeof(embedded)&&!memcmp(preserved->as.bytes.data,embedded,sizeof(embedded)));
    assert(typed_host_result(foreign.types[FS_RESULT_INPUT],checked,&bad)==SCHEMA_INVALID&&!bad);
    Value *wrong=value_size(7);assert(wrong);option->as.named.values[0]=wrong;
    assert(typed_host_result(f.types[FS_RESULT_INPUT],raw,&bad)==SCHEMA_INVALID&&!bad);option->as.named.values[0]=bytes;
    release(wrong);release(checked);release(raw);release(option);release(bytes);
    typed_filesystem_fixture_destroy(&f);typed_filesystem_fixture_destroy(&foreign);
    /* Independent capabilities never grant input, output or subprocess access. */
    for(unsigned kind=0;kind<3;kind++) {
        const char *name=kind==0?"console_input_async":kind==1?"console_output_async":"process_run_async";
        assert(typed_filesystem_fixture_init(&f,name,kind==0?FS_RESULT_INPUT:kind==1?FS_RESULT_UNIT:FS_RESULT_PROCESS,SIZE_MAX));
        Value *args[7]={0};if(kind==0)args[0]=value_size(1);else if(kind==1){args[0]=value_data(V_STR,(const uint8_t *)"",0);args[1]=value_bool(false);args[2]=value_bool(false);}else assert(typed_process_arguments(args,":"));
        VM vm={.program=&f.program};const char *error=NULL;VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],args,NULL,NULL,&error);assert(execution);
        assert(vm_execution_enable_filesystem(execution));if(kind==0)assert(vm_execution_enable_console(execution));else if(kind==1)assert(vm_execution_enable_process(execution));else assert(vm_execution_enable_console_input(execution));
        assert(vm_execution_advance(execution,16)==VM_TRAPPED&&vm.error);assert(vm_execution_destroy(execution));
        for(size_t i=0;i<7;i++)release(args[i]);
        typed_filesystem_fixture_destroy(&f);
    }
    int saved=dup(STDIN_FILENO);assert(saved>=0);struct timespec delay={0,1000000};
    for(unsigned close_budget=0;close_budget<2;close_budget++) {
        int pipefd[2];assert(!pipe(pipefd)&&dup2(pipefd[0],STDIN_FILENO)>=0&&!close(pipefd[0]));
        assert(typed_filesystem_fixture_init(&f,"console_input_async",FS_RESULT_INPUT,SIZE_MAX));
        Value *limit=value_size(1);assert(limit);VM vm={.program=&f.program};const char *error=NULL;
        VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],&limit,NULL,NULL,&error);assert(execution&&vm_execution_enable_console_input(execution));
        assert(vm_execution_advance(execution,2)==VM_WAITING&&console_read_active_count());
        if(!close_budget)assert(vm_execution_destroy(execution));
        assert(write(pipefd[1],"q",1)==1&&!close(pipefd[1]));
        if(close_budget) {
            vm_schema_budget_close(f.budget);VMExecutionStatus state=VM_WAITING;
            for(size_t i=0;i<5000&&state==VM_WAITING;i++){assert(vm_execution_poll_console_input(execution));state=vm_execution_advance(execution,1);nanosleep(&delay,NULL);}
            assert(state==VM_TRAPPED&&vm.error);assert(vm_execution_destroy(execution));
        }
        for(size_t i=0;i<5000&&console_read_active_count();i++)nanosleep(&delay,NULL);
        assert(!console_read_active_count());
        VM retry={0};Value *retried=console_input_call(&retry,"console_input",&limit);assert(retried&&!retry.error);
        Value *some=retried->as.named.values[0];assert(!strcmp(some->as.named.name,"Some")&&some->as.named.values[0]->as.bytes.length==1&&some->as.named.values[0]->as.bytes.data[0]=='q');
        release(retried);release(limit);typed_filesystem_fixture_destroy(&f);
    }
    assert(dup2(saved,STDIN_FILENO)>=0&&!close(saved));
    /* A marker written by the actual child proves cancellation reaches a live
     * process, rather than only a registered worker thread. */
    char directory[]="/tmp/panack-typed-process-XXXXXX",marker[256],command[512];assert(mkdtemp(directory));
    snprintf(marker,sizeof(marker),"%s/ready",directory);snprintf(command,sizeof(command),"echo $$ > '%s'; exec /bin/sleep 30",marker);
    assert(typed_filesystem_fixture_init(&f,"process_run_isolated_async",FS_RESULT_PROCESS,SIZE_MAX));
    Value *args[7]={0};assert(typed_process_arguments(args,command));VM vm={.program=&f.program};const char *error=NULL;
    VMExecution *execution=vm_execution_create_async(&vm,&f.functions[1],args,NULL,NULL,&error);assert(execution&&vm_execution_enable_process(execution));
    assert(vm_execution_advance(execution,8)==VM_WAITING);pid_t child=0;
    for(size_t i=0;i<5000&&!child;i++){FILE *file=fopen(marker,"r");if(file){int number=0;if(fscanf(file,"%d",&number)==1)child=(pid_t)number;fclose(file);}if(!child)nanosleep(&delay,NULL);}
    assert(child>0&&process_async_active_count());assert(vm_execution_destroy(execution));process_async_drain();
    assert(!process_async_active_count()&&kill(child,0)==-1&&errno==ESRCH);
    for(size_t i=0;i<7;i++)release(args[i]);
    typed_filesystem_fixture_destroy(&f);
    assert(!unlink(marker)&&!rmdir(directory));
    puts("typed console/process: exact results, independent capabilities, buffered retry and observed child cancellation passed");
}

static void filesystem_contracts(void)
{
    TypedFilesystemFixture f,foreign;assert(typed_filesystem_fixture_init(&f,"fs_metadata",FS_RESULT_METADATA,SIZE_MAX));
    assert(typed_filesystem_fixture_init(&foreign,"fs_metadata",FS_RESULT_METADATA,SIZE_MAX));
    Value *path=value_data(V_PATH,(const uint8_t *)"/",1);assert(path);VM vm={0};
    Value *raw=host_capability_call(&vm,"fs_metadata",&path),*checked=NULL;assert(raw&&!vm.error);
    assert(typed_host_result(f.types[FS_RESULT_METADATA],raw,&checked)==SCHEMA_OK&&checked);
    bool matches=false;assert(vm_schema_runtime_check(f.types[FS_RESULT_METADATA],checked,&matches)==SCHEMA_OK&&matches);
    Value *invalid=NULL;assert(typed_host_result(f.types[FS_RESULT_METADATA],checked,&invalid)==SCHEMA_INVALID&&!invalid);
    assert(typed_host_result(foreign.types[FS_RESULT_METADATA],checked,&invalid)==SCHEMA_INVALID&&!invalid);
    Value *metadata=raw->as.named.values[0];char *saved=metadata->as.named.names[0];metadata->as.named.names[0]="wrong";
    assert(typed_host_result(f.types[FS_RESULT_METADATA],raw,&invalid)==SCHEMA_INVALID&&!invalid);metadata->as.named.names[0]=saved;
    Value *missing=value_data(V_PATH,(const uint8_t *)"/panack-filesystem-missing/no-such-entry",strlen("/panack-filesystem-missing/no-such-entry"));assert(missing);
    Value *failure=host_capability_call(&vm,"fs_metadata",&missing),*failure_checked=NULL;assert(failure&&!strcmp(failure->as.named.name,"Error"));
    assert(typed_host_result(f.types[FS_RESULT_METADATA],failure,&failure_checked)==SCHEMA_OK);release(failure_checked);failure_checked=NULL;
    Value *host_error=failure->as.named.values[0],*original=host_error->as.named.values[1],*wrong=value_size(9);assert(wrong);
    host_error->as.named.values[1]=wrong;
    assert(typed_host_result(f.types[FS_RESULT_METADATA],failure,&failure_checked)==SCHEMA_INVALID&&!failure_checked);
    host_error->as.named.values[1]=original;release(wrong);release(failure);release(missing);
    size_t length=VM_SCHEMA_MAX_VALUE_WORK;Value **items=malloc(length*sizeof(*items));assert(items);
    for(size_t i=0;i<length;i++)items[i]=path;
    Value *paths=value_sequence(V_ARRAY,items,length);free(items);assert(paths);
    Value *listing=named_value(V_VARIANT,"Ok",NULL,&paths,1);assert(listing);
    assert(typed_host_result(f.types[FS_RESULT_PATHS],listing,&invalid)==SCHEMA_LIMIT&&!invalid);
    release(listing);release(paths);
    /* Find the exact bounded publication threshold, then pin its adjacent byte.
     * Every rejected partial reconstruction must return its complete charge. */
    /* f still owns checked above; foreign has only the fixture's baseline. */
    size_t low=vm_schema_budget_used(foreign.budget),high=low+65536;
    for(unsigned endpoint=0;endpoint<2;endpoint++) {
        TypedFilesystemFixture limited;
        assert(typed_filesystem_fixture_init(&limited,"fs_metadata",FS_RESULT_METADATA,endpoint?high:low));
        size_t before=vm_schema_budget_used(limited.budget);Value *copy=NULL;
        assert(typed_host_result(limited.types[FS_RESULT_METADATA],raw,&copy)==(endpoint?SCHEMA_OK:SCHEMA_LIMIT));
        release(copy);assert(vm_schema_budget_used(limited.budget)==before);typed_filesystem_fixture_destroy(&limited);
    }
    while(low+1<high) {
        size_t limit=low+(high-low)/2;TypedFilesystemFixture limited;
        assert(typed_filesystem_fixture_init(&limited,"fs_metadata",FS_RESULT_METADATA,limit));
        size_t before=vm_schema_budget_used(limited.budget);Value *copy=NULL;
        VMSchemaStatus status=typed_host_result(limited.types[FS_RESULT_METADATA],raw,&copy);
        assert(status==SCHEMA_OK||status==SCHEMA_LIMIT);
        if(status==SCHEMA_OK)high=limit;else low=limit;
        release(copy);assert(vm_schema_budget_used(limited.budget)==before);typed_filesystem_fixture_destroy(&limited);
    }
    for(size_t limit=low;limit<=high;limit++) {
        TypedFilesystemFixture limited;assert(typed_filesystem_fixture_init(&limited,"fs_metadata",FS_RESULT_METADATA,limit));
        size_t before=vm_schema_budget_used(limited.budget);Value *copy=NULL;
        assert(typed_host_result(limited.types[FS_RESULT_METADATA],raw,&copy)==(limit==high?SCHEMA_OK:SCHEMA_LIMIT));
        release(copy);assert(vm_schema_budget_used(limited.budget)==before);typed_filesystem_fixture_destroy(&limited);
    }
    VMSchemaHandle *escaped=f.types[FS_RESULT_METADATA];assert(vm_schema_handle_retain(escaped));
    vm_schema_budget_close(f.budget);typed_filesystem_fixture_destroy(&f);
    assert(vm_schema_runtime_check(escaped,checked,&matches)==SCHEMA_OK&&matches);
    assert(typed_host_result(escaped,raw,&invalid)==SCHEMA_CLOSED&&!invalid);
    vm_schema_handle_release(escaped);release(raw);release(checked);release(path);typed_filesystem_fixture_destroy(&foreign);
    char directory[]="/tmp/panack-filesystem-contract-XXXXXX";assert(mkdtemp(directory));
    struct timespec delay={0,1000000};
    for(unsigned folder=0;folder<2;folder++)for(unsigned async=0;async<2;async++)for(unsigned stage=0;stage<4;stage++) {
        const char *operation=folder?(async?"fs_temp_directory_async":"fs_temp_directory"):(async?"fs_temp_file_async":"fs_temp_file");
        const char *cleanup=folder?"fs_temp_directory":"fs_temp_file";Value *accepted=NULL;
        assert(typed_filesystem_fixture_init(&f,operation,FS_RESULT_PATH,SIZE_MAX));
        path=value_data(V_PATH,(const uint8_t *)directory,strlen(directory));assert(path);vm=(VM){.program=&f.program};const char *error=NULL;
        if(!async&&stage>=2) {
            Value *result=execute(&vm,&f.functions[1],&path);assert(result&&value_schema(result)&&!vm.error);
            host_temporary_discard(cleanup,result);release(result);release(path);typed_filesystem_fixture_destroy(&f);continue;
        }
        VMExecution *execution=async?vm_execution_create_async(&vm,&f.functions[1],&path,NULL,NULL,&error):vm_execution_create(&vm,&f.functions[1],&path,NULL,NULL,&error);
        assert(execution);release(path);if(stage)assert(vm_execution_enable_filesystem(execution));
        VMExecutionStatus state=vm_execution_advance(execution,2);
        if(!stage||!async)assert(state==VM_TRAPPED&&vm.error);
        else if(stage==1||stage==3) {
            assert(state==VM_WAITING&&root_read_active_count());
            if(stage==3) {
                bool observed=false;
                for(size_t i=0;i<5000&&!observed;i++) {
                    DIR *dir=opendir(directory);assert(dir);struct dirent *entry;
                    while((entry=readdir(dir)))if(strcmp(entry->d_name,".")&&strcmp(entry->d_name,".."))observed=true;
                    assert(!closedir(dir));if(!observed)nanosleep(&delay,NULL);
                }
                assert(observed); /* Native creation happened; VM has never accepted its result. */
            }
        } else {
            for(size_t i=0;i<5000&&(state==VM_YIELDED||state==VM_WAITING);i++){
                if(state==VM_WAITING){assert(vm_execution_poll_filesystem(execution));nanosleep(&delay,NULL);}
                state=vm_execution_advance(execution,1);
            }
            assert(state==VM_COMPLETED&&!vm.error);Value *result=vm_execution_result(execution);
            assert(result&&value_schema(result)&&!strcmp(result->as.named.name,"Ok"));accepted=retain(result);
        }
        assert(vm_execution_destroy(execution));
        for(size_t i=0;i<5000&&root_read_active_count();i++)nanosleep(&delay,NULL);
        assert(!root_read_active_count());
        if(accepted) {
            struct stat info;assert(!stat((const char *)accepted->as.named.values[0]->as.bytes.data,&info));
            assert(folder?S_ISDIR(info.st_mode):S_ISREG(info.st_mode));
            host_temporary_discard(cleanup,accepted);release(accepted);
        }
        DIR *dir=opendir(directory);assert(dir);struct dirent *entry;size_t count=0;
        while((entry=readdir(dir)))if(strcmp(entry->d_name,".")&&strcmp(entry->d_name,".."))count++;
        assert(!closedir(dir)&&!count);typed_filesystem_fixture_destroy(&f);
    }
    assert(!rmdir(directory));puts("typed filesystem contracts: fresh nominal results, capability gates, temporary ownership and cancellation passed");
}

static void filesystem_source(Program *program, bool staging)
{
    char directory[]="/tmp/panack-typed-filesystem-XXXXXX"; assert(mkdtemp(directory));
    char seed[256],link[256];snprintf(seed,sizeof(seed),"%s/seed.txt",directory);snprintf(link,sizeof(link),"%s/link",directory);
    if(!staging) {FILE *file=fopen(seed,"wb");assert(file&&fwrite("hello",1,5,file)==5&&!fclose(file)); assert(!symlink("seed.txt",link));}
    Value *path=value_data(V_PATH,(const uint8_t *)directory,strlen(directory));assert(path);
    VM vm={.program=program};const char *error=NULL;Function *entry=program_function(program,"entry");
    if(!entry&&program->typed_version!=10)for(size_t i=0;i<program->count;i++) {
        const char *name=program->functions[i].name;size_t length=strlen(name);
        if(length>=6&&!strcmp(name+length-6,"_entry")){assert(!entry);entry=&program->functions[i];}
    }
    assert(entry);
    if(!entry->is_async) {
        Value *result=execute(&vm,entry,&path),*expected=value_size(7);release(path);assert(expected);
        if(vm.error)fprintf(stderr,"typed filesystem: %s\n",vm.error);
        if(result&&result->kind==V_RECORD){size_t code=0;if(value_index(result->as.named.values[0],&code)&&code!=7)fprintf(stderr,"filesystem source result: %zu\n",code);}
        assert(result&&result->kind==V_RECORD&&(program->typed_version!=10||value_schema(result))&&value_equal(result->as.named.values[0],expected)==VALUE_EQUAL&&!vm.error);
        release(expected);release(result);if(!staging)assert(!unlink(link)&&!unlink(seed));assert(!rmdir(directory));
        puts("typed filesystem source: ordinary checked native results passed");return;
    }
    VMExecution *execution=vm_execution_create_async(&vm,entry,&path,NULL,NULL,&error);

    assert(execution&&vm_execution_enable_filesystem(execution));release(path);
    VMExecutionStatus state=VM_YIELDED;struct timespec delay={0,1000000};
    for(size_t i=0;i<40000&&(state==VM_YIELDED||state==VM_WAITING);i++) {
        if(state==VM_WAITING){assert(vm_execution_poll_filesystem(execution));nanosleep(&delay,NULL);}
        state=vm_execution_advance(execution,1);
    }
    if(vm.error)fprintf(stderr,"typed filesystem: %s\n",vm.error);
    assert(state==VM_COMPLETED&&!vm.error);
    Value *result=vm_execution_result(execution),*expected=value_size(7);assert(expected);
    assert(result&&result->kind==V_RECORD&&(program->typed_version!=10||value_schema(result))&&value_equal(result->as.named.values[0],expected)==VALUE_EQUAL);
    release(expected);assert(vm_execution_destroy(execution));
    for(size_t i=0;i<5000&&(root_read_active_count()||filesystem_stage_pending_cleanup());i++)nanosleep(&delay,NULL);
    assert(!root_read_active_count()&&!filesystem_stage_pending_cleanup());if(!staging)assert(!unlink(link)&&!unlink(seed));assert(!rmdir(directory));
    puts("typed filesystem source: checked ordinary/async results and isolated temporary paths passed");
}

static void http_transport_source(Program *program,bool no_peer)
{
    HttpTransportPeer peer={.listener=-1};pthread_t thread;
    struct sockaddr_in address={.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK)};
    if(!no_peer) {
        peer.listener=socket(AF_INET,SOCK_STREAM,0);assert(peer.listener>=0);
        assert(!bind(peer.listener,(struct sockaddr *)&address,sizeof(address))&& !listen(peer.listener,1));
        socklen_t size=sizeof(address);assert(!getsockname(peer.listener,(struct sockaddr *)&address,&size));
        assert(!pthread_create(&thread,NULL,http_transport_peer,&peer));
    }
    Value *port=value_size(no_peer?1:ntohs(address.sin_port));assert(port);
    VM vm={.program=program};const char *error=NULL;Function *entry=program_function(program,"entry");assert(entry);
    VMExecution *execution=entry->is_async?vm_execution_create_async(&vm,entry,&port,NULL,NULL,&error):
        vm_execution_create(&vm,entry,&port,NULL,NULL,&error);
    assert(execution&&vm_execution_enable_tcp(execution));release(port);
    VMExecutionStatus state=VM_YIELDED;
    for(size_t turns=0;turns<40000&&(state==VM_YIELDED||state==VM_WAITING);turns++) {
        if(state==VM_WAITING)vm_execution_poll_network(execution,1);
        state=vm_execution_advance(execution,1);
    }
    if(vm.error)fprintf(stderr,"typed HTTP transport: %s\n",vm.error);
    assert(state==VM_COMPLETED&&!vm.error);
    Value *result=vm_execution_result(execution),*expected=value_size(7);assert(expected);
    assert(result&&result->kind==V_RECORD&&value_schema(result)&&value_equal(result->as.named.values[0],expected)==VALUE_EQUAL);
    release(expected);assert(vm_execution_destroy(execution));
    if(!no_peer){assert(!pthread_join(thread,NULL)&&peer.accepted);close(peer.listener);}
    puts("typed HTTP transport source: checked native results and independent loopback peer passed");
}
#endif

static void http_transport_contracts(void)
{
    TypedHttpTransportFixture f,foreign;assert(typed_http_transport_fixture_init(&f)&&typed_http_transport_fixture_init(&foreign));
    VM vm={.program=&f.program},other={.program=&foreign.program};Value *args[6]={0};assert(typed_http_transport_arguments(args));
    size_t baseline=vm_schema_budget_used(f.budget);
    Value *opened=http_stream_open_checked(&vm,args,true,f.types[TRANSPORT_RESULT_STREAM]);
    assert(opened&&value_schema(opened)&&!strcmp(opened->as.named.name,"Ok"));
    Value *stream=retain(opened->as.named.values[0]);assert(value_schema(stream)&&stream->key_forbidden);
    assert(!vm_schema_snapshot_eligible(f.types[TRANSPORT_STREAM])&&!vm_schema_snapshot_eligible(f.types[TRANSPORT_ARRAY]));
    assert(value_capture_check(&stream,1)==CAPTURE_REJECTED);
    Value *error=NULL;    Value *foreign_open=http_stream_open_checked(&other,args,true,foreign.types[TRANSPORT_RESULT_STREAM]);assert(foreign_open);
    assert(!http_stream_read_start(&other,stream,&error)&&error);release(error);error=NULL;
    VM foreign_program=vm;foreign_program.program=&foreign.program;
    assert(!http_stream_read_start(&foreign_program,stream,&error)&&error);release(error);error=NULL;
    Value *raw=value_new(V_HTTP_STREAM);assert(raw);
    assert(!http_stream_read_start(&vm,raw,&error)&&error);release(error);error=NULL;release(raw);
    Program legacy={0};VM crossing=vm;crossing.program=&legacy;
    assert(!http_stream_read_start(&crossing,stream,&error)&&error);release(error);error=NULL;
    assert(!http_stream_open_typed(&vm,args)&&vm.error);vm.error=NULL;
    VM pending={.program=&f.program};
    Value *pending_open=http_stream_open_checked(&pending,args,true,f.types[TRANSPORT_RESULT_STREAM]);assert(pending_open);
    assert(!http_stream_read_start(&pending,stream,&error)&&error);release(error);error=NULL;
    VMHttpStreamRead *read=http_stream_read_start(&vm,stream,&error);assert(read&&!error);
    assert(!http_stream_read_start(&vm,stream,&error)&&error&&!strcmp(error->as.named.name,"Error"));release(error);error=NULL;
    Value *closed=http_stream_close_typed(&vm,stream);assert(closed&&!strcmp(closed->as.named.name,"Error"));release(closed);
    http_stream_read_cancel(read);
    assert(!http_stream_read_start(&vm,stream,&error)&&error);release(error);error=NULL;
    Value *pending_stream=pending_open->as.named.values[0];const char *failure=NULL;
    VMExecution *execution=vm_execution_create_async(&pending,&f.functions[1],&pending_stream,NULL,NULL,&failure);
    assert(execution&&vm_execution_enable_tcp(execution));
    assert(vm_execution_advance(execution,10)==VM_WAITING); /* Actual opcode35 retained-result/read lease. */
    assert(vm_execution_destroy(execution)&&!pending.http_streams);release(pending_open);
    pending=(VM){.program=&f.program};
    pending_open=http_stream_open_checked(&pending,args,true,f.types[TRANSPORT_RESULT_STREAM]);assert(pending_open);
    read=http_stream_read_start(&pending,pending_open->as.named.values[0],&error);assert(read&&!error);
    release(pending_open);http_stream_destroy(&pending);
    assert(http_stream_read_poll(read,0));
    Value *ended=http_stream_read_finish(read);assert(ended&&!strcmp(ended->as.named.name,"Error"));release(ended);
    release(opened);release(foreign_open);http_stream_destroy(&other);typed_http_transport_fixture_destroy(&foreign);
    assert(vm_schema_budget_used(f.budget)==baseline+sizeof(ExtendedValue));
    http_stream_destroy(&vm); /* Slot owner survives solely through escaped alias. */
    vm_schema_budget_close(f.budget);bool matches=false;
    assert(vm_schema_runtime_check(f.types[TRANSPORT_STREAM],stream,&matches)==SCHEMA_OK&&matches);
    typed_http_transport_fixture_destroy(&f);
    memset(&f,0,sizeof(f));matches=false;
    assert(vm_schema_runtime_check(value_schema(stream),stream,&matches)==SCHEMA_OK&&matches);
    release(stream);
    assert(typed_http_transport_fixture_init(&f));baseline=vm_schema_budget_used(f.budget);typed_http_transport_fixture_destroy(&f);
    assert(typed_http_transport_fixture_init_limit(&f,baseline+sizeof(ExtendedValue)));
    vm=(VM){.program=&f.program};
    assert(!http_stream_open_checked(&vm,args,true,f.types[TRANSPORT_RESULT_STREAM]));
    assert(vm_schema_budget_used(f.budget)==baseline);
    vm.error=NULL;
    Value *duration=args[5];args[5]=value_size(1000);assert(args[5]);
    Value *retry=http_stream_open_checked(&vm,args,false,f.types[TRANSPORT_RESULT_NAT]);assert(retry);
    size_t first_slot=0;assert(!strcmp(retry->as.named.name,"Ok")&&value_index(retry->as.named.values[0],&first_slot)&&first_slot==1);
    crossing=vm;crossing.program=&legacy;
    Value *handle=retry->as.named.values[0];Value *rejected=http_stream_call(&crossing,"http_stream_close",&handle);
    assert(rejected&&!strcmp(rejected->as.named.name,"Error"));release(rejected);
    release(retry);release(args[5]);args[5]=duration;
    http_stream_destroy(&vm);typed_http_transport_fixture_destroy(&f);
    for(size_t i=0;i<6;i++)release(args[i]);
    puts("typed HTTP streams: owner crossing, pending lease cancellation, quota rollback and escaped lifetime passed");
}


int main(int argc, char **argv)
{
#ifndef __wasi__
    if(argc==3&&!strcmp(argv[1],"host-helper"))return host_helper(argv[2]);
#endif
    if (argc == 2 && !strcmp(argv[1], "http-transport-contracts")) { http_transport_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "http-contracts")) { http_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "tcp-contracts")) { tcp_contracts(); return 0; }
#ifndef __wasi__
    if (argc == 2 && !strcmp(argv[1], "console-process-contracts")) { console_process_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "filesystem-contracts")) { filesystem_contracts(); return 0; }
#endif
    if (argc == 2 && !strcmp(argv[1], "nested-invocation-contracts")) { nested_invocation_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "compiler-helpers-contracts")) { compiler_helpers_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "void-contracts")) { void_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "invocation-services-contracts")) { invocation_services_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "filesystem-staging-contracts")) { filesystem_staging_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "cpu-resources-contracts")) { cpu_resources_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "decimal-guard-contracts")) { decimal_guard_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "arithmetic-guard-contracts")) { arithmetic_guard_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "domain-guard-contracts")) { domain_guard_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "guard-contracts")) { guard_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "state-contracts")) { state_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "closure-contracts")) { closure_contracts(); return 0; }
    if (argc == 2 && !strcmp(argv[1], "callable-contracts")) { callable_contracts(); return 0; }
    /* An incomplete typed marker must not fall through to legacy native entry. */
    Instruction plain_code[] = {{.op = OP_CONST, .constant = {.tag = 4, .boolean = true}}, {.op = OP_RETURN}};
    Function plain_main = {.name = "main", .ins = plain_code, .ins_count = 2};
    Program incomplete = {.functions = &plain_main, .count = 1, .typed_version = 10};
    const char *entry_error = NULL;
    assert(!verify(&incomplete, &entry_error));
    VM incomplete_vm = {.program = &incomplete};
    VMCoverage *coverage = vm_coverage_create(&incomplete, 2, UINT64_MAX); assert(coverage);
    incomplete_vm.coverage = coverage;
    assert(!execute(&incomplete_vm, &plain_main, NULL) && incomplete_vm.error);
    incomplete_vm.error = NULL;
    assert(!vm_execution_create(&incomplete_vm, &plain_main, NULL, NULL, NULL, &entry_error));
    assert(!vm_coverage_entries(coverage, 0) && !vm_coverage_cell(coverage, 0, 0)->attempted);
    incomplete_vm.coverage = NULL; vm_coverage_destroy(coverage);
    incomplete.typed_version = 0; incomplete.verified_typed = true; incomplete_vm.error = NULL;
    assert(!execute(&incomplete_vm, &plain_main, NULL) && incomplete_vm.error);
    /* Native execution APIs also refuse typed opcodes in an ordinary program. */
    incomplete.verified_typed = false; incomplete_vm.error = NULL;
    Instruction raw_call[] = {{.op = OP_TYPED_CALL, .name = "print", .arity = 0}, {.op = OP_RETURN}};
    plain_main.ins = raw_call;
    assert(!execute(&incomplete_vm, &plain_main, NULL));
    assert(incomplete_vm.error && strstr(incomplete_vm.error, "typed call environment"));
    raw_call[0].op = OP_TYPED_AWAIT_CALL; incomplete_vm.error = NULL;
    assert(!execute(&incomplete_vm, &plain_main, NULL));
    assert(incomplete_vm.error && strstr(incomplete_vm.error, "typed call environment"));
    assert(argc == 2 || argc == 3);
    FILE *file = fopen(argv[1], "rb"); assert(file);
    assert(!fseek(file, 0, SEEK_END)); long size = ftell(file); assert(size > 0 && size < MAX_ARTIFACT);
    rewind(file); uint8_t *bytes = malloc((size_t)size); assert(bytes);
    assert(fread(bytes, 1, (size_t)size, file) == (size_t)size); fclose(file);
    Program program = {0}; const char *error = NULL;
    assert(decode(bytes, (size_t)size, &program, &error));
    assert(verify(&program, &error));
#ifndef __wasi__
    if (argc == 3 && (!strcmp(argv[2], "legacy-filesystem-sync") || !strcmp(argv[2], "legacy-filesystem-async") || !strcmp(argv[2], "legacy-filesystem-staging-sync") || !strcmp(argv[2], "legacy-filesystem-staging-async"))) {
        assert(program.typed_version != 10 && !program.verified_typed);
        filesystem_source(&program,strstr(argv[2],"staging")!=NULL); free_program(&program); free(bytes); return 0;
    }
#endif
#ifndef __wasi__
    if(argc==3&&(!strcmp(argv[2],"legacy-console-process-sync")||!strcmp(argv[2],"legacy-console-process-async"))){
        assert(program.typed_version!=10&&!program.verified_typed);console_process_source(&program,argv[0]);free_program(&program);free(bytes);return 0;
    }
#endif
    if(argc==3&&!strcmp(argv[2],"legacy-void")){assert(program.typed_version!=10&&!program.verified_typed);void_source(&program);free_program(&program);free(bytes);return 0;}
    if(argc==3&&(!strcmp(argv[2],"legacy-invocation-sync")||!strcmp(argv[2],"legacy-invocation-async"))){assert(program.typed_version!=10&&!program.verified_typed);invocation_source(&program);free_program(&program);free(bytes);return 0;}
    if(argc==3&&(!strcmp(argv[2],"legacy-cpu-resources-sync")||!strcmp(argv[2],"legacy-cpu-resources-async"))){
        assert(program.typed_version!=10&&!program.verified_typed);cpu_resources_source(&program);free_program(&program);free(bytes);return 0;
    }
    if (argc == 3 && (!strcmp(argv[2], "legacy-compiler-helpers") || !strcmp(argv[2], "typed-compiler-helpers"))) { assert((program.typed_version == 10) == !strcmp(argv[2], "typed-compiler-helpers")); compiler_helpers_source(&program); free_program(&program); free(bytes); return 0; }
    assert(program.verified_typed);
    if (argc == 3) {
        if (!strcmp(argv[2], "answer") || !strcmp(argv[2], "operators") || !strcmp(argv[2], "loop-bytes") || !strcmp(argv[2], "interpolation") || !strcmp(argv[2], "core-time") || !strcmp(argv[2], "core-path")) {
            if (!strcmp(argv[2], "core-path")) {
                VM path_vm = {.program = &program};
                Value *path = value_data(V_PATH, (const uint8_t *)"/tmp/note.txt", 13);
                assert(path);
                Value *result = execute(&path_vm, program_function(&program, "path_check"), &path);
                assert(result && !path_vm.error && result->kind == V_BOOL && result->as.boolean);
                release(result); release(path);
                const uint8_t native[] = {'/', 255};
                path = value_data(V_PATH, native, sizeof(native)); assert(path);
                result = execute(&path_vm, program_function(&program, "path_render"), &path);
                assert(result && !path_vm.error && result->kind == V_STR && result->as.bytes.length == 5);
                const uint8_t expected[] = {'/', 92, 'x', 'f', 'f'};
                assert(!memcmp(result->as.bytes.data, expected, sizeof(expected)));
                release(result); release(path);
            }
            if (!strcmp(argv[2], "core-time")) {
                VM time_vm = {.program = &program};
                Value *args[] = {value_size(10), value_size(4)};
                assert(args[0] && args[1]);
                args[0]->kind = V_INSTANT; args[1]->kind = V_DURATION;
                Value *result = execute(&time_vm, program_function(&program, "time_check"), args);
                assert(result && !time_vm.error && result->kind == V_BOOL && result->as.boolean);
                release(result); release(args[0]); release(args[1]);
            }
            if (!strcmp(argv[2], "interpolation")) {
                VM unit_vm = {.program = &program};
                Value *unit = value_unit();
                Value *text = execute(&unit_vm, program_function(&program, "show_unit"), &unit);
                assert(text && !unit_vm.error && text->kind == V_STR && text->as.bytes.length == 4);
                assert(!memcmp(text->as.bytes.data, "[()]", 4));
                release(text);
                size_t seen = 0;
                for (size_t f = 0; f < program.count; f++) {
                    for (size_t i = 0; i < program.functions[f].ins_count; i++) {
                        if (program.functions[f].ins[i].op != OP_INTERPOLATE) continue;
                        seen++;
                        for (size_t change = 0; change < 3; change++) {
                            Program bad = {0}; const char *failure = NULL;
                            assert(decode(bytes, (size_t)size, &bad, &failure));
                            Instruction *instruction = &bad.functions[f].ins[i];
                            size_t count = instruction->count; char **items = instruction->items;
                            if (change == 0) instruction->count = 0;
                            else if (change == 1) instruction->count = (size_t)UINT16_MAX + 1;
                            else instruction->items = NULL;
                            assert(!verify(&bad, &failure));
                            assert(failure && !strcmp(failure, "unsupported typed execution profile"));
                            instruction->count = count; instruction->items = items;
                            free_program(&bad);
                        }
                    }
                }
                assert(seen >= 2);
            }
            if (!strcmp(argv[2], "loop-bytes")) {
                const uint8_t data[] = {1, 2, 255};
                for (size_t length = 0; length <= sizeof(data); length += sizeof(data)) {
                    VM bytes_vm = {.program = &program};
                    Value *input = value_data(V_BYTES, data, length); assert(input);
                    Value *result = execute(&bytes_vm, program_function(&program, "sum_bytes"), &input);
                    Value *expected = value_size(length ? 258 : 0); assert(expected);
                    assert(result && !bytes_vm.error && value_equal(result, expected) == VALUE_EQUAL);
                    release(result); release(expected); release(input);
                }
            }
            if (!strcmp(argv[2], "operators")) {
                size_t unary = 0, binary = 0;
                for (size_t f = 0; f < program.count; f++) {
                    for (size_t i = 0; i < program.functions[f].ins_count; i++) {
                        uint8_t op = program.functions[f].ins[i].op;
                        if (op != OP_UNARY && op != OP_BINARY) continue;
                        if (op == OP_UNARY) unary++; else binary++;
                        Program bad = {0}; const char *failure = NULL;
                        assert(decode(bytes, (size_t)size, &bad, &failure));
                        bad.functions[f].ins[i].code = op == OP_UNARY ? 2 : 13;
                        assert(!verify(&bad, &failure));
                        assert(failure && !strcmp(failure, "unsupported typed execution profile"));
                        free_program(&bad);
                    }
                }
                // Includes both kinds in the branch that the fixture never executes.
                assert(unary >= 2 && binary >= 3);
            }
            VM vm = {.program = &program};
            Value *root = execute(&vm, program_function(&program, "main"), NULL), *one = value_size(1);
            assert(root && !vm.error && root->kind == V_RECORD && root->as.named.count == 1 && one);
            if (value_equal(root->as.named.values[0], one) != VALUE_EQUAL) {
                Buffer actual = {0};
                assert(render(&actual, root, false));
                fprintf(stderr, "unexpected typed answer: %s\n", actual.data);
                free(actual.data);
            }
            assert(value_equal(root->as.named.values[0], one) == VALUE_EQUAL);
            release(root); release(one); free_program(&program);
            puts("typed variant answer: 1");
        }
        else if (!strcmp(argv[2], "collection-callbacks")) { collection_callback_entry(&program); }
#ifndef __wasi__
        else if (!strcmp(argv[2], "typed-tcp-worker-error")) { tcp_source_entry(&program, true); }
        else if (!strcmp(argv[2], "typed-tcp-ready-error")) { tcp_error_entry(&program, true); }
        else if (!strcmp(argv[2], "typed-http-setup")) { http_source_entry(&program, HTTP_SETUP); }
        else if (!strcmp(argv[2], "typed-http-exit")) { http_source_entry(&program, HTTP_EXIT); }
        else if (!strcmp(argv[2], "typed-void")) { void_source(&program); }
        else if (!strcmp(argv[2], "typed-invocation-sync") || !strcmp(argv[2], "typed-invocation-async")) { invocation_source(&program); }
        else if (!strcmp(argv[2], "typed-cpu-resources-sync") || !strcmp(argv[2], "typed-cpu-resources-async")) { cpu_resources_source(&program); }
        else if (!strcmp(argv[2], "typed-console-process-sync") || !strcmp(argv[2], "typed-console-process-async")) { console_process_source(&program,argv[0]); }
        else if (!strcmp(argv[2], "typed-filesystem-sync") || !strcmp(argv[2], "typed-filesystem-async") || !strcmp(argv[2], "typed-filesystem-staging-sync") || !strcmp(argv[2], "typed-filesystem-staging-async")) { filesystem_source(&program,strstr(argv[2],"staging")!=NULL); }
        else if (!strcmp(argv[2], "typed-http-transport-sync") || !strcmp(argv[2], "typed-http-transport-async")) { http_transport_source(&program, false); }
        else if (!strcmp(argv[2], "typed-http-transport-errors")) { http_transport_source(&program, true); }
        else if (!strcmp(argv[2], "typed-http-source")) { http_source_entry(&program, HTTP_REQUEST); }
        else if (!strcmp(argv[2], "typed-tcp-source")) { tcp_source_entry(&program, false); }
#endif
        else if (!strcmp(argv[2], "typed-tcp-errors")) { tcp_error_entry(&program, false); }
        else if (!strcmp(argv[2], "async-generic")) { generic_async_entry(&program); }
        else if (!strcmp(argv[2], "worker-source")) { worker_source(&program, bytes, (size_t)size, false); }
        else if (!strcmp(argv[2], "worker-composite")) { worker_source(&program, bytes, (size_t)size, true); }
        else if (!strcmp(argv[2], "worker-snapshot")) {
            worker_snapshot(&program, bytes, (size_t)size, false);
        }
        else if (!strcmp(argv[2], "worker-generic-snapshot")) {
            worker_snapshot(&program, bytes, (size_t)size, true);
        }
        else if (!strcmp(argv[2], "snapshot")) {
            VM vm = {.program = &program};
            Value *root = execute(&vm, program_function(&program, "main"), NULL);
            assert(root && !vm.error && root->kind == V_RECORD && value_schema(root) && root->as.named.count);
            VMSnapshotBudget *budget = vm_snapshot_budget_create(1048576, 256, 65536);
            assert(budget);
            Value *copy = NULL;
            assert(vm_snapshot_create(budget, value_schema(root), root, &copy) == SNAPSHOT_OK);
            assert(copy != root && value_equal(copy, root) == VALUE_EQUAL);
            Value *child = retain(copy->as.named.values[0]);
            Buffer before = {0}, after = {0}; assert(render(&before, child, false));
            size_t charged = vm_snapshot_budget_used(budget);
            release(copy); release(root); free_program(&program);
            assert(vm_snapshot_budget_used(budget) == charged);
            vm_snapshot_budget_close(budget); vm_snapshot_budget_release(budget);
            assert(render(&after, child, false));
            assert(before.length == after.length && !memcmp(before.data, after.data, before.length));
            release(child); free(before.data); free(after.data);
            puts("typed saved snapshot: ok");
        }
        else if (!strcmp(argv[2], "queued-snapshot")) {
            VM vm = {.program = &program};
            Value *root = execute(&vm, program_function(&program, "main"), NULL);
            assert(root && !vm.error && root->kind == V_RECORD && value_schema(root) && root->as.named.count);
            VMWorkerQueue *queue = vm_worker_queue_create_typed(1, 1, 1, 1048576, value_schema(root), 256, 65536);
            assert(queue);
            VMQueueTicket sender, receiver, message;
            assert(vm_worker_queue_send_value(queue, root, &sender) == QUEUE_COMMITTED);
            assert(vm_worker_queue_receive(queue, &receiver) == QUEUE_RECEIVED);
            assert(vm_worker_queue_receive_status(queue, receiver, &message) == QUEUE_RECEIVED);
            Value *copy = NULL; assert(vm_worker_queue_value(queue, message, &copy));
            assert(copy != root && value_equal(copy, root) == VALUE_EQUAL);
            Value *child = retain(copy->as.named.values[0]);
            Buffer before = {0}, after = {0}; assert(render(&before, child, false));
            size_t charged = vm_worker_queue_usage(queue).bytes;
            assert(vm_worker_queue_finish_receive(queue, receiver));
            assert(vm_worker_queue_finish_send(queue, sender));
            assert(vm_worker_queue_release(queue, message));
            assert(vm_worker_queue_usage(queue).messages == 0 && vm_worker_queue_usage(queue).bytes == charged);
            release(root); free_program(&program); vm_worker_queue_destroy(queue);
            assert(render(&after, child, false));
            assert(before.length == after.length && !memcmp(before.data, after.data, before.length));
            release(child); free(before.data); free(after.data);
            puts("typed saved queue snapshot: ok");
        }
        else if (!strcmp(argv[2], "native-results")) {
            VM vm = {.program = &program};
            const uint8_t bad_path[] = {'/', 255};
            Value *args[] = {value_data(V_PATH, (const uint8_t *)"/tmp/file", 9),
                            value_data(V_PATH, bad_path, sizeof(bad_path)),
                            value_data(V_PATH, (const uint8_t *)"child", 5), value_size(1)};
            for (size_t i = 0; i < 4; i++) assert(args[i]);
            args[3]->kind = V_DURATION;
            Value *result = execute(&vm, program_function(&program, "exercise"), args);
            if (vm.error) fprintf(stderr, "%s\n", vm.error);
            Value *one = value_size(1); assert(one);
            assert(result && result->kind == V_RECORD && value_schema(result) && !vm.error);
            assert(value_equal(result->as.named.values[0], one) == VALUE_EQUAL);
            release(one); release(result);
            Value *divisor = value_size(2); assert(divisor);
            Value *join_args[] = {args[0], args[0]}, *divide_args[] = {args[3], divisor};
            const char *methods[] = {"$core_$owned$Path$to_text", "$core_$owned$Path$join",
                                     "$core_$owned$Duration$divide", "$core_$owned$Duration$divide"};
            const char *errors[] = {"PathNotUtf8", "AbsolutePathAppend", "FractionalNanosecond", "ZeroDurationDivisor"};
            for (size_t i = 0; i < 4; i++) {
                if (i == 3) { release(divisor); divisor = value_size(0); assert(divisor); divide_args[1] = divisor; }
                result = execute(&vm, program_function(&program, methods[i]), i == 0 ? &args[1] : i == 1 ? join_args : divide_args);
                assert(result && !vm.error && result->kind == V_VARIANT && value_schema(result) &&
                       !strcmp(result->as.named.name, "Error") && result->as.named.count == 1);
                Value *problem = result->as.named.values[0];
                assert(problem->kind == V_VARIANT && value_schema(problem) && !problem->as.named.count &&
                       !strcmp(problem->as.named.name, errors[i]));
                release(result);
            }
            release(divisor);
            Value *kept = execute(&vm, program_function(&program, "keep_filename"), args);
            assert(kept && !vm.error && value_schema(kept) && kept->kind == V_VARIANT);
            uint32_t option_type; assert(typed_native_find_result(program.schema_owner, 2, &option_type));
            Value *out = NULL;
            assert(typed_native_result(program.schema_owner, 2, option_type, kept, &out) == SCHEMA_INVALID && !out);
            Value *raw = named_value(V_VARIANT, "Unexpected", NULL, NULL, 0); assert(raw);
            assert(typed_native_result(program.schema_owner, 2, option_type, raw, &out) == SCHEMA_INVALID && !out);
            release(raw);
            raw = named_value(V_VARIANT, "Some", NULL, &args[3], 1); assert(raw);
            assert(typed_native_result(program.schema_owner, 2, option_type, raw, &out) == SCHEMA_INVALID && !out);
            release(raw);
            // Path constructors admit only their two documented error variants.
            const char *constructor_errors[] = {"EmptyPath", "PathContainsNul", "PathNotUtf8", "AbsolutePathAppend"};
            for (int operation = 4; operation < TYPED_NATIVE_RESULT_COUNT; operation++) {
                uint32_t path_result;
                assert(typed_native_find_result(program.schema_owner, operation, &path_result));
                for (size_t i = 0; i < 4; i++) {
                    Value *problem = named_value(V_VARIANT, constructor_errors[i], NULL, NULL, 0);
                    assert(problem);
                    raw = named_value(V_VARIANT, "Error", NULL, &problem, 1); assert(raw);
                    VMSchemaStatus status = typed_native_result(program.schema_owner, operation, path_result, raw, &out);
                    if (i < 2) {
                        assert(status == SCHEMA_OK && out && value_schema(out));
                        assert(value_schema(out->as.named.values[0]));
                        assert(!strcmp(out->as.named.values[0]->as.named.name, constructor_errors[i]));
                        Value *denied = NULL;
                        assert(typed_native_result(program.schema_owner, operation, path_result, out, &denied) == SCHEMA_INVALID && !denied);
                    } else assert(status == SCHEMA_INVALID && !out);
                    release(out); out = NULL; release(raw); release(problem);
                }
            }
            bool changed = false;
            for (size_t f = 0; f < program.count && !changed; f++) {
                for (size_t i = 0; i < program.functions[f].ins_count && !changed; i++) {
                    Instruction *in = &program.functions[f].ins[i];
                    if (in->op != OP_CALL || strcmp(in->name, "path_to_text")) continue;
                    uint32_t saved = in->target; in->target = UINT32_MAX;
                    VM denied = {.program = &program};
                    out = execute(&denied, program_function(&program, "exercise"), args);
                    assert(!out && denied.error && strstr(denied.error, "invalid typed native result"));
                    in->target = saved; changed = true;
                }
            }
            assert(changed);
            for (size_t i = 0; i < 4; i++) release(args[i]);
            free_program(&program);
            bool matches = false;
            assert(vm_schema_runtime_check(value_schema(kept), kept, &matches) == SCHEMA_OK && matches);
            release(kept);
            puts("typed native results: branches, identities and lifetime passed");
        }
        else if (!strcmp(argv[2], "arrays")) array_contracts(&program);
        else if (!strcmp(argv[2], "map-set")) map_set_contracts(&program);
        else if (!strcmp(argv[2], "variants")) {
            for (size_t prefix = 0; prefix < (size_t)size; prefix++) {
                Program truncated = {0}; const char *failure = NULL;
                assert(!decode(bytes, prefix, &truncated, &failure) && failure);
                free_program(&truncated);
            }
            variant_contracts(&program);
        }
        else if (!strcmp(argv[2], "core-enums") || !strcmp(argv[2], "core-error") || !strcmp(argv[2], "core-branch"))
            core_enum_contracts(&program, bytes, (size_t)size, !strcmp(argv[2], "core-error"), !strcmp(argv[2], "core-branch"));
        else conversion_contracts(&program, bytes, (size_t)size);
        free(bytes); return 0;
    }
    program.verified_typed = false;
    VM denied = {.program = &program};
    assert(!execute(&denied, program_function(&program, "main"), NULL) && denied.error);
    assert(verify(&program, &error));
    VM vm = {.program = &program};
    Value *value = execute(&vm, program_function(&program, "main"), NULL);
    if (vm.error) fprintf(stderr, "%s\n", vm.error);
    assert(value && value->kind == V_RECORD && value_schema(value) && value->as.named.count == 1);
    Value *inner = value->as.named.values[0];
    assert(inner->kind == V_RECORD && value_schema(inner));
    Value *text = inner->as.named.values[0];
    assert(text->kind == V_STR && text->as.bytes.length == 5 && !memcmp(text->as.bytes.data, "hello", 5));
    Function *generic = program_function(&program, "factory");
    if (generic) {
        /* Source values cannot substitute for the internal generic environment. */
        assert(!execute(&vm, generic, &text));
        assert(vm.error && strstr(vm.error, "typed call environment")); vm.error = NULL;
        VMSchemaHandle *wrong = NULL; bool equal = true;
        size_t expression = 0;
        for (;; expression++) {
            const VMSchemaType *candidate = vm_schema_type(program.schema_owner, expression); assert(candidate);
            uint32_t argument;
            if (candidate->kind != SCHEMA_NOMINAL || candidate->target != vm_schema_handle_target(value_schema(inner)) ||
                candidate->argument_count != 1 || !vm_schema_argument(program.schema_owner, candidate->argument_start, &argument)) continue;
            const VMSchemaType *child = vm_schema_type(program.schema_owner, argument);
            if (child && child->kind == SCHEMA_CORE && child->target == SCHEMA_NAT) break;
        }
        assert(vm_schema_resolve(program.schema_owner, (uint32_t)expression, VM_SCHEMA_CLOSED, NULL, 0, &wrong) == SCHEMA_OK);
        assert(vm_schema_handle_equal(value_schema(inner), wrong, &equal) == SCHEMA_OK && !equal);
        vm_schema_handle_release(wrong);
    }
    Value *pass = execute(&vm, program_function(&program, "pass"), &value);
    assert(pass == value); release(pass);
    Value *read = execute(&vm, program_function(&program, "read"), &value);
    assert(read == text); release(read);
    VMExecution *run = vm_execution_create(&vm, program_function(&program, "main"), NULL, NULL, NULL, &error);
    assert(run);
    VMExecutionStatus state;
    size_t steps = 0;
    do { state = vm_execution_advance(run, 1); assert(++steps < 1000); } while (state == VM_YIELDED);
    assert(state == VM_COMPLETED && value_equal(value, vm_execution_result(run)) == VALUE_EQUAL);
    assert(vm_execution_destroy(run));
    for (size_t budget = 1; budget < steps; budget++) {
        run = vm_execution_create(&vm, program_function(&program, "main"), NULL, NULL, NULL, &error);
        assert(run && vm_execution_advance(run, budget) == VM_YIELDED);
        assert(vm_execution_destroy(run)); /* Drop live generic frames at every yield point. */
    }
    /* Same spelling and data cannot forge nominal identity. */
    Value *raw = named_value(V_RECORD, value->as.named.name, value->as.named.names, value->as.named.values, 1);
    assert(raw);
    assert(value_equal(raw, value) == VALUE_EQUAL);
    Buffer typed_text = {0}, raw_text = {0};
    assert(render(&typed_text, value, false) && render(&raw_text, raw, false));
    assert(typed_text.length == raw_text.length && !memcmp(typed_text.data, raw_text.data, typed_text.length));
    free(typed_text.data); free(raw_text.data);
    assert(!execute(&vm, program_function(&program, "pass"), &raw));
    assert(vm.error && strstr(vm.error, "typed argument mismatch")); release(raw); vm.error = NULL;
    /* Separately loaded identical bytes form a different universe. */
    Program other = {0}; assert(decode(bytes, (size_t)size, &other, &error) && verify(&other, &error));
    VM second = {.program = &other};
    Value *foreign = execute(&second, program_function(&other, "main"), NULL);
    assert(foreign && value_equal(value, foreign) == VALUE_EQUAL); release(foreign);
    assert(!execute(&second, program_function(&other, "pass"), &value));
    assert(second.error && strstr(second.error, "typed argument mismatch"));
    free_program(&other);
    assert(value_equal(value, value) == VALUE_EQUAL);
    retain(inner); free_program(&program); release(value);
    assert(value_schema(inner) && !strcmp(vm_schema_record(vm_schema_handle_owner(value_schema(inner)),
        vm_schema_handle_target(value_schema(inner)))->name, "Message"));
    release(inner);
    /* Every truncated envelope fails without publishing a partial owner. */
    for (size_t n = 0; n < (size_t)size; n++) {
        assert(!decode(bytes, n, &program, &error)); free_program(&program);
    }
    free(bytes);
    puts("typed saved execution: checked construction, passage, extraction, identity and lifetime passed");
    return 0;
}

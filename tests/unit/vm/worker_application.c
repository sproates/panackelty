#include "platform.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "snapshot.h"
#include "verify.h"
#include "worker_service.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { APP_ITEMS = 2 };

typedef struct {
    Program program;
    Function *handler, *control, *responses, *sink;
    VMSchemaCall *contract;
    VMSchemaHandle *endpoints[3], *payloads[3];
} ApplicationProgram;

static Function *application_function(Program *program, const char *suffix)
{
    Function *found = NULL;
    size_t length = strlen(suffix);
    for (size_t i = 0; i < program->count; i++) {
        Function *function = &program->functions[i];
        size_t size = strlen(function->name);
        if (!strcmp(function->name, suffix) ||
            (size > length && function->name[size - length - 1] == '_' &&
             !strcmp(function->name + size - length, suffix))) {
            assert(!found);
            found = function;
        }
    }
    assert(found);
    return found;
}

static Value *application_bytes(ValueKind kind, const char *text)
{
    Value *value = value_data(kind, (const uint8_t *)text, strlen(text));
    assert(value);
    return value;
}

static Value *application_record(ApplicationProgram *app, size_t queue, size_t item,
                                 const char *body, bool committed)
{
    for (size_t i = 0; body[i]; i++) {
        assert((unsigned char)body[i] < 128);
    }
    Value *fields[] = {value_size(7), value_size(item), application_bytes(V_BYTES, body),
                       value_bool(committed),
                       application_bytes(V_STR, committed ? "" : "sink rejected")};
    Value *result = NULL;
    size_t count = queue == 2 ? 5 : 3;
    assert(fields[0] && fields[1]);
    assert(vm_schema_record_create(app->payloads[queue], fields, count, &result) == SCHEMA_OK);
    for (size_t i = 0; i < 5; i++) {
        release(fields[i]);
    }
    assert(result);
    return result;
}

static void application_load(ApplicationProgram *app, const char *path)
{
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long size = ftell(file);
    assert(size > 0 && !fseek(file, 0, SEEK_SET));
    uint8_t *wire = malloc((size_t)size);
    assert(wire && fread(wire, 1, (size_t)size, file) == (size_t)size && !fclose(file));
    const char *error = NULL;
    assert(decode(wire, (size_t)size, &app->program, &error));
    free(wire);
    assert(verify(&app->program, &error) && app->program.verified_typed);
    app->handler = application_function(&app->program, "handle");
    app->control = application_function(&app->program, "control");
    app->responses = application_function(&app->program, "responses");
    app->sink = application_function(&app->program, "sink");
    assert(app->handler->is_async && app->handler->param_count == 3);
    assert(vm_schema_call_create(app->program.schema_owner,
                                 (uint32_t)(app->handler - app->program.functions), NULL, 0,
                                 &app->contract) == SCHEMA_OK);
    for (size_t i = 0; i < 3; i++) {
        app->endpoints[i] = vm_schema_call_parameter(app->contract, i);
        assert(vm_schema_handle_kind(app->endpoints[i]) == SCHEMA_ENDPOINT);
        app->payloads[i] = vm_schema_handle_argument(app->endpoints[i], 0);
        assert(vm_schema_handle_kind(app->payloads[i]) == SCHEMA_NOMINAL);
    }
}

static void application_preflight(ApplicationProgram *app)
{
    Function *drivers[] = {app->control, app->responses, app->sink};
    const size_t waits[] = {1, 2, 4};
    const char *labels[3][4] = {
        {"control"}, {"response1", "response2"}, {"output1", "ack1", "output2", "ack2"}};
    VM vm = {.program = &app->program};
    for (size_t i = 0; i < 3; i++) {
        const char *error = NULL;
        assert(!drivers[i]->is_async && drivers[i]->param_count == 0);
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
        assert(group && !error);
        VMTaskId task = vm_worker_group_add(group, drivers[i], NULL, UINT64_MAX, &error);
        assert(task.slot && !error && vm_worker_group_expect_completion(group, task));
        assert(vm_worker_group_start(group));
        for (size_t n = 0; n < waits[i]; n++) {
            assert(vm_worker_group_pump(group, 0, 1000));
            VMOperationId operation;
            Value *input;
            assert(vm_worker_group_pending(group, task, &operation, &input));
            assert(input && input->kind == V_STR && input->as.bytes.length == strlen(labels[i][n]));
            assert(!memcmp(input->as.bytes.data, labels[i][n], strlen(labels[i][n])));
            assert(vm_worker_group_wait(group, operation) == TASK_WAIT_VOID);
            assert(vm_worker_group_complete(group, operation, NULL));
        }
        assert(vm_worker_group_pump(group, 0, 1000) && vm_worker_group_done(group));
        VMWorkerOutcome outcome;
        assert(vm_worker_group_next(group, &outcome) && outcome.reason == WORKER_EXPECTED);
        assert(vm_worker_group_result(group, task)->kind == V_VOID);
        assert(!vm_worker_group_next(group, &outcome));
        vm_worker_group_destroy(group);
    }
    for (size_t queue = 0; queue < 3; queue++) {
        VMSnapshotBudget *budget = vm_snapshot_budget_create(4096, 64, 512);
        assert(budget);
        for (size_t item = 1; item <= APP_ITEMS; item++) {
            const char *body =
                queue == 0 ? (item == 1 ? " A\r\n" : "B\t C\n") : (item == 1 ? "a\n" : "b c\n");
            Value *value = application_record(app, queue, item, body, true), *snapshot = NULL;
            assert(vm_snapshot_create(budget, app->payloads[queue], value, &snapshot) ==
                   SNAPSHOT_OK);
            size_t charge = vm_snapshot_budget_used(budget);
            assert(charge && charge <= 4096 && snapshot && snapshot->snapshot);
            bool equal = false;
            assert(value_equal(value, snapshot) == VALUE_EQUAL);
            assert(vm_schema_runtime_check(app->payloads[queue], snapshot, &equal) == SCHEMA_OK &&
                   equal);

            release(value);
            release(snapshot);
            assert(vm_snapshot_budget_used(budget) == 0);
        }
        vm_snapshot_budget_release(budget);
    }
}

enum { RESPONSE_QUEUE, OUTPUT_QUEUE, ACK_QUEUE, APP_QUEUES };

enum { APP_TURNS = 10000, APP_QUANTUM = 1024, APP_DEADLINE = 100, APP_TRACE = 96 };

typedef enum {
    SINK_NOT_STARTED,
    SINK_IN_FLIGHT,
    SINK_COMMITTED,
    SINK_REJECTED,
    SINK_UNKNOWN
} SinkState;

typedef enum {
    EVENT_ADMIT,
    EVENT_OUTPUT,
    EVENT_BEGIN,
    EVENT_COMMIT,
    EVENT_REJECT,
    EVENT_UNKNOWN,
    EVENT_ACK_SEND,
    EVENT_ACK_OBSERVED,
    EVENT_FINALISE_ATTEMPT,
    EVENT_FINALISE,
    EVENT_ABORT,
    EVENT_HOST_BARRIER,
    EVENT_QUIESCENT,
    EVENT_DESTROY
} ApplicationEvent;

typedef struct {
    ApplicationEvent kind;
    size_t item;
} TraceEvent;

typedef struct {
    bool admitted, ack_sent, ack_observed;
    SinkState sink;
} ItemLedger;

typedef struct {
    size_t group, queue;
    VMOperationId operation;
    bool receive, observed;
    VMQueueStatus status;
} ApplicationOperation;

typedef struct {
    size_t queue;
    VMQueueTicket ticket;
    bool released, discarded;
} ApplicationLease;

typedef struct {
    ApplicationProgram *app;
    VMWorkerGroup *groups[2];
    VMWorkerService *service;
    VMServiceInvocation invocation;
    VMTaskId handler, control, producer, sink;
    Value *responses[APP_ITEMS], *acks[APP_ITEMS];
    ItemLedger items[APP_ITEMS];
    /* Controlled sink storage is independent of the owner's acknowledgements. */
    char sink_output[APP_ITEMS][8];
    size_t sink_writes[APP_ITEMS], sends[APP_QUEUES], receives[APP_QUEUES];
    size_t released[APP_QUEUES], rejected_acks, ack_submissions;
    VMQueueTicket held_output;
    size_t held_item;
    TraceEvent trace[APP_TRACE];
    size_t trace_count;
    uint64_t now;
    bool failed, quiescent, finalised, destroyed, host_barrier, helpers_completed;
    ApplicationOperation operations[12];
    ApplicationLease leases[6];
    size_t operation_count, lease_count, retained_result_charge;
    unsigned expired_mask;
} ApplicationOwner;

static const char *const application_input[] = {" A\r\n", "B\t C\n"};
static const char *const application_output[] = {"a\n", "b c\n"};

static void application_trace(ApplicationOwner *owner, ApplicationEvent kind, size_t item)
{
    assert(owner->trace_count < APP_TRACE);
    owner->trace[owner->trace_count++] = (TraceEvent){kind, item};
}

static size_t application_number(const Value *value)
{
    size_t result;
    assert(value && value->kind == V_NAT && value_index(value, &result));
    return result;
}

static size_t application_output_id(const Value *value)
{
    assert(value && value->kind == V_RECORD && value->as.named.count == 3);
    assert(application_number(value->as.named.values[0]) == 7);
    size_t item = application_number(value->as.named.values[1]);
    assert(item >= 1 && item <= APP_ITEMS);
    Value *body = value->as.named.values[2];
    const char *expected = application_output[item - 1];
    assert(body->kind == V_BYTES && body->as.bytes.length == strlen(expected));
    assert(!memcmp(body->as.bytes.data, expected, strlen(expected)));
    return item;
}

static bool application_admit(ApplicationOwner *owner, size_t item)
{
    if (owner->failed || owner->now >= APP_DEADLINE || !item || item > APP_ITEMS ||
        owner->items[item - 1].admitted) {
        return false;
    }
    owner->items[item - 1].admitted = true;
    application_trace(owner, EVENT_ADMIT, item);
    return true;
}

static void application_setup_count(ApplicationOwner *owner, ApplicationProgram *app,
                                    size_t admitted)
{
    *owner = (ApplicationOwner){.app = app};
    VM vm = {.program = &app->program};
    const char *error = NULL;
    for (size_t i = 0; i < 2; i++) {
        owner->groups[i] = vm_worker_group_create(&vm, 2, 1, &error);
        assert(owner->groups[i] && !error);
    }
    VMWorkerQueueLimits limits[APP_QUEUES];
    VMWorkerQueueSchema schemas[APP_QUEUES];
    for (size_t i = 0; i < APP_QUEUES; i++) {
        limits[i] = (VMWorkerQueueLimits){1, 1, 1, 4096};
        schemas[i] = (VMWorkerQueueSchema){app->payloads[i], 64, 512};
    }
    owner->service =
        vm_worker_service_create_configured(owner->groups, 2, 2, limits, schemas, APP_QUEUES);
    assert(owner->service);
    uint8_t grants[] = {VM_SERVICE_RECEIVE, VM_SERVICE_SEND, VM_SERVICE_RECEIVE};
    assert(vm_worker_service_prepare(owner->service, 0, grants, APP_QUEUES, &owner->invocation));
    Value *endpoints[APP_QUEUES];
    for (size_t i = 0; i < APP_QUEUES; i++) {
        endpoints[i] = vm_worker_service_endpoint_typed(owner->service, owner->invocation, i,
                                                        app->endpoints[i]);
        assert(endpoints[i]);
    }
    owner->handler =
        vm_worker_group_add(owner->groups[0], app->handler, endpoints, APP_DEADLINE, &error);
    assert(owner->handler.slot && !error);
    assert(vm_worker_service_bind(owner->service, owner->invocation, owner->handler));
    for (size_t i = 0; i < APP_QUEUES; i++) {
        release(endpoints[i]);
    }
    owner->control =
        vm_worker_group_add(owner->groups[0], app->control, NULL, APP_DEADLINE, &error);
    owner->producer =
        vm_worker_group_add(owner->groups[1], app->responses, NULL, APP_DEADLINE, &error);
    owner->sink = vm_worker_group_add(owner->groups[1], app->sink, NULL, APP_DEADLINE, &error);
    assert(owner->control.slot && owner->producer.slot && owner->sink.slot && !error);
    assert(vm_worker_group_expect_completion(owner->groups[0], owner->handler));
    assert(vm_worker_group_expect_completion(owner->groups[0], owner->control));
    assert(vm_worker_group_expect_completion(owner->groups[1], owner->producer));
    assert(vm_worker_group_expect_completion(owner->groups[1], owner->sink));
    for (size_t i = 0; i < APP_ITEMS; i++) {
        owner->responses[i] =
            application_record(app, RESPONSE_QUEUE, i + 1, application_input[i], true);
        owner->acks[i] = application_record(app, ACK_QUEUE, i + 1, application_output[i], true);
    }
    assert(admitted <= APP_ITEMS);
    for (size_t i = 1; i <= admitted; i++) {
        assert(application_admit(owner, i));
    }
    assert(!application_admit(owner, 3) && owner->trace_count == admitted);
    for (size_t i = 0; i < 2; i++) {
        assert(vm_worker_group_start(owner->groups[i]));
    }
}

static void application_setup(ApplicationOwner *owner, ApplicationProgram *app)
{
    application_setup_count(owner, app, APP_ITEMS);
}

static VMOperationId application_native_wait(ApplicationOwner *owner, VMTaskId task,
                                             const char *label)
{
    size_t group = task.session == owner->control.session ? 0 : 1;
    VMOperationId operation;
    Value *input;
    assert(vm_worker_group_pending(owner->groups[group], task, &operation, &input));
    assert(input && input->kind == V_STR && input->as.bytes.length == strlen(label));
    assert(!memcmp(input->as.bytes.data, label, strlen(label)));
    assert(vm_worker_group_wait(owner->groups[group], operation) == TASK_WAIT_VOID);
    return operation;
}

static bool application_handler_wait(ApplicationOwner *owner, size_t queue,
                                     VMOperationId *operation)
{
    Value *endpoint, *input;
    if (!vm_worker_group_request(owner->groups[0], owner->handler, operation, &endpoint, &input)) {
        return false;
    }
    return endpoint && endpoint->kind == V_WORKER_ENDPOINT &&
           endpoint->as.worker_endpoint.queue == queue &&
           vm_worker_group_wait(owner->groups[0], *operation) == TASK_WAIT_WORKER_RECEIVE;
}

static bool application_same_operation(VMOperationId a, VMOperationId b)
{
    return a.task.session == b.task.session && a.task.slot == b.task.slot &&
           a.generation == b.generation;
}

static void application_register(ApplicationOwner *owner, size_t group, size_t queue,
                                 VMOperationId operation, bool receive)
{
    VMTaskId expected =
        group == 0 ? owner->handler : (queue == RESPONSE_QUEUE ? owner->producer : owner->sink);
    assert(operation.task.session == expected.session && operation.task.slot == expected.slot);
    assert(group == 0 ? (receive ? queue != OUTPUT_QUEUE : queue == OUTPUT_QUEUE)
                      : (receive ? queue == OUTPUT_QUEUE : queue != OUTPUT_QUEUE));
    for (size_t i = 0; i < owner->operation_count; i++) {
        ApplicationOperation *entry = &owner->operations[i];
        if (application_same_operation(entry->operation, operation)) {
            assert(entry->group == group && entry->queue == queue && entry->receive == receive);
            return;
        }
    }
    assert(owner->operation_count < 12);
    owner->operations[owner->operation_count++] = (ApplicationOperation){
        .group = group, .queue = queue, .operation = operation, .receive = receive};
}

static void application_poll(ApplicationOwner *owner)
{
    VMOperationId operation;
    Value *endpoint, *input;
    if (vm_worker_group_request(owner->groups[0], owner->handler, &operation, &endpoint, &input)) {
        VMTaskWait wait = vm_worker_group_wait(owner->groups[0], operation);
        if (wait == TASK_WAIT_WORKER_SEND || wait == TASK_WAIT_WORKER_RECEIVE) {
            assert(endpoint && endpoint->kind == V_WORKER_ENDPOINT);
            application_register(owner, 0, endpoint->as.worker_endpoint.queue, operation,
                                 wait == TASK_WAIT_WORKER_RECEIVE);
        }
    }
    vm_worker_service_source_poll(owner->service);
}

static void application_outcome(ApplicationOwner *owner, const VMServiceOutcome *outcome)
{
    ApplicationOperation *entry = NULL;
    for (size_t i = 0; i < owner->operation_count; i++) {
        if (application_same_operation(owner->operations[i].operation, outcome->operation)) {
            entry = &owner->operations[i];
        }
    }
    assert(entry && !entry->observed && entry->group == outcome->group &&
           entry->queue == outcome->queue && entry->receive == outcome->receive);
    entry->observed = true;
    entry->status = outcome->status;
}

static void application_lease(ApplicationOwner *owner, size_t queue, VMQueueTicket ticket,
                              bool discarded)
{
    assert(ticket.id && owner->lease_count < 6);
    for (size_t i = 0; i < owner->lease_count; i++) {
        assert(owner->leases[i].ticket.owner != ticket.owner ||
               owner->leases[i].ticket.id != ticket.id);
    }
    if (discarded) {
        Value *value = NULL;
        assert(queue == RESPONSE_QUEUE &&
               vm_worker_service_value(owner->service, queue, ticket, &value));
        assert(value->kind == V_RECORD && application_number(value->as.named.values[1]) == 2);
        Value *body = value->as.named.values[2];
        assert(body->kind == V_BYTES && body->as.bytes.length == strlen(application_input[1]));
        assert(!memcmp(body->as.bytes.data, application_input[1], strlen(application_input[1])));
    }
    owner->leases[owner->lease_count++] = (ApplicationLease){queue, ticket, false, discarded};
}

static void application_release(ApplicationOwner *owner, size_t queue, VMQueueTicket ticket)
{
    ApplicationLease *lease = NULL;
    for (size_t i = 0; i < owner->lease_count; i++) {
        if (owner->leases[i].ticket.owner == ticket.owner &&
            owner->leases[i].ticket.id == ticket.id) {
            lease = &owner->leases[i];
        }
    }
    assert(lease && lease->queue == queue && !lease->released);
    assert(vm_worker_service_release(owner->service, queue, ticket));
    lease->released = true;
}

static void application_drain(ApplicationOwner *owner)
{
    VMServiceOutcome outcome;
    while (vm_worker_service_next(owner->service, &outcome)) {
        application_outcome(owner, &outcome);
        assert(outcome.queue < APP_QUEUES);
        assert(outcome.status == (outcome.receive ? QUEUE_RECEIVED : QUEUE_COMMITTED));
        if (!outcome.receive) {
            owner->sends[outcome.queue]++;
            continue;
        }
        owner->receives[outcome.queue]++;
        assert(outcome.message.id);
        application_lease(owner, outcome.queue, outcome.message, false);
        if (outcome.queue == OUTPUT_QUEUE) {
            assert(!owner->held_output.id);
            Value *value = NULL;
            assert(vm_worker_service_value(owner->service, OUTPUT_QUEUE, outcome.message, &value));
            owner->held_item = application_output_id(value);
            owner->held_output = outcome.message;
            application_trace(owner, EVENT_OUTPUT, owner->held_item);
        } else {
            if (outcome.queue == RESPONSE_QUEUE && owner->receives[RESPONSE_QUEUE] == 2) {
                /* Only validated Ack1 lets the saved handler request Response2. */
                assert(owner->items[0].ack_sent && owner->items[0].sink == SINK_COMMITTED);
                owner->items[0].ack_observed = true;
                application_trace(owner, EVENT_ACK_OBSERVED, 1);
            }
            application_release(owner, outcome.queue, outcome.message);
            owner->released[outcome.queue]++;
        }
    }
}

static void application_tick(ApplicationOwner *owner, unsigned groups)
{
    application_poll(owner);
    application_drain(owner);
    for (size_t i = 0; i < 2; i++) {
        if (groups & (1u << i)) {
            assert(vm_worker_group_pump(owner->groups[i], owner->now, APP_QUANTUM));
            assert(!vm_worker_group_failed(owner->groups[i]));
        }
    }
    application_poll(owner);
    application_drain(owner);
}

static void application_until_ack(ApplicationOwner *owner, size_t item)
{
    VMOperationId operation;
    for (size_t n = 0; n < APP_TURNS; n++) {
        application_tick(owner, 3);
        if (owner->held_output.id && owner->held_item == item &&
            application_handler_wait(owner, ACK_QUEUE, &operation)) {
            return;
        }
    }
    assert(!"application handler did not reach acknowledgement gate");
}

static void application_submit_response(ApplicationOwner *owner, size_t item)
{
    assert(!owner->failed && owner->now < APP_DEADLINE && item >= 1 && item <= APP_ITEMS);
    VMOperationId operation =
        application_native_wait(owner, owner->producer, item == 1 ? "response1" : "response2");
    assert(vm_worker_service_send_value(owner->service, 1, RESPONSE_QUEUE, operation,
                                        owner->responses[item - 1]));
    application_register(owner, 1, RESPONSE_QUEUE, operation, false);
}

static void application_receive_output(ApplicationOwner *owner)
{
    VMOperationId operation = application_native_wait(
        owner, owner->sink, owner->receives[OUTPUT_QUEUE] == 0 ? "output1" : "output2");
    assert(vm_worker_service_receive_value(owner->service, 1, OUTPUT_QUEUE, operation));
    application_register(owner, 1, OUTPUT_QUEUE, operation, true);
}

static void application_first_output(ApplicationOwner *owner)
{
    application_tick(owner, 3);
    VMOperationId operation;
    assert(application_handler_wait(owner, RESPONSE_QUEUE, &operation));
    (void)application_native_wait(owner, owner->control, "control");
    application_receive_output(owner);
    application_submit_response(owner, 1);
    application_until_ack(owner, 1);
    application_submit_response(owner, 2);
    for (size_t n = 0; n < APP_TURNS && owner->sends[RESPONSE_QUEUE] != 2; n++) {
        application_tick(owner, 2);
    }
    assert(owner->sends[RESPONSE_QUEUE] == 2);
    VMQueueUsage response = vm_worker_service_usage(owner->service, RESPONSE_QUEUE);
    VMQueueUsage output = vm_worker_service_usage(owner->service, OUTPUT_QUEUE);
    assert(response.messages == 1 && response.buffered == 1);
    assert(output.messages == 1 && output.buffered == 0);
    assert(!owner->items[0].ack_observed && !owner->finalised);
}

static bool application_sink_begin(ApplicationOwner *owner)
{
    if (owner->failed || owner->now >= APP_DEADLINE || !owner->held_output.id) {
        return false;
    }
    ItemLedger *item = &owner->items[owner->held_item - 1];
    if (item->sink != SINK_NOT_STARTED) {
        return false;
    }
    item->sink = SINK_IN_FLIGHT;
    application_trace(owner, EVENT_BEGIN, owner->held_item);
    return true;
}

static void application_sink_complete(ApplicationOwner *owner, SinkState outcome)
{
    assert(!owner->quiescent && owner->held_output.id);
    size_t item = owner->held_item;
    assert(owner->items[item - 1].sink == SINK_IN_FLIGHT);
    Value *value = NULL;
    assert(vm_worker_service_value(owner->service, OUTPUT_QUEUE, owner->held_output, &value));
    assert(application_output_id(value) == item);
    assert(outcome == SINK_COMMITTED || outcome == SINK_REJECTED || outcome == SINK_UNKNOWN);
    /* UNKNOWN deliberately hides a real write: replay would duplicate the effect. */
    if (outcome != SINK_REJECTED) {
        assert(owner->sink_writes[item - 1]++ == 0);
        memcpy(owner->sink_output[item - 1], value->as.named.values[2]->as.bytes.data,
               value->as.named.values[2]->as.bytes.length);
    }
    owner->items[item - 1].sink = outcome;
    application_trace(owner,
                      outcome == SINK_COMMITTED  ? EVENT_COMMIT
                      : outcome == SINK_REJECTED ? EVENT_REJECT
                                                 : EVENT_UNKNOWN,
                      item);
    application_release(owner, OUTPUT_QUEUE, owner->held_output);
    owner->released[OUTPUT_QUEUE]++;
    owner->held_output = (VMQueueTicket){0};
    assert(!owner->items[item - 1].ack_observed && !owner->finalised);
}

static bool application_ack_matches(ApplicationOwner *owner, Value *ack, size_t *item)
{
    (void)owner;
    assert(ack && ack->kind == V_RECORD && ack->as.named.count == 5);
    size_t run = application_number(ack->as.named.values[0]);
    *item = application_number(ack->as.named.values[1]);
    if (run != 7 || !*item || *item > APP_ITEMS) {
        return false;
    }
    Value *body = ack->as.named.values[2];
    const char *expected = application_output[*item - 1];
    return body->kind == V_BYTES && body->as.bytes.length == strlen(expected) &&
           !memcmp(body->as.bytes.data, expected, strlen(expected));
}

static bool application_ack_offer(ApplicationOwner *owner, Value *ack)
{
    size_t item = 0;
    if (owner->failed || owner->now >= APP_DEADLINE ||
        !application_ack_matches(owner, ack, &item) || owner->items[item - 1].ack_sent ||
        (owner->items[item - 1].sink != SINK_COMMITTED &&
         owner->items[item - 1].sink != SINK_REJECTED)) {
        owner->rejected_acks++;
        return false;
    }
    bool committed = ack->as.named.values[3]->as.boolean;
    if (committed != (owner->items[item - 1].sink == SINK_COMMITTED)) {
        owner->rejected_acks++;
        return false;
    }
    VMOperationId operation =
        application_native_wait(owner, owner->sink, item == 1 ? "ack1" : "ack2");
    assert(vm_worker_service_send_value(owner->service, 1, ACK_QUEUE, operation, ack));
    application_register(owner, 1, ACK_QUEUE, operation, false);
    owner->items[item - 1].ack_sent = true;
    owner->ack_submissions++;
    application_trace(owner, EVENT_ACK_SEND, item);
    return true;
}

static void application_control_complete(ApplicationOwner *owner)
{
    VMOperationId operation = application_native_wait(owner, owner->control, "control");
    assert(vm_worker_group_complete(owner->groups[0], operation, NULL));
}

static void application_ack_pressure(ApplicationOwner *owner)
{
    VMOperationId handler, control = application_native_wait(owner, owner->control, "control");
    assert(application_handler_wait(owner, ACK_QUEUE, &handler));
    assert(vm_worker_group_complete(owner->groups[0], control, NULL));
    assert(vm_worker_group_wait(owner->groups[0], control) == TASK_WAIT_QUEUED);
    assert(application_ack_offer(owner, owner->acks[0]));
    for (size_t n = 0; n < APP_TURNS && !owner->sends[ACK_QUEUE]; n++) {
        application_tick(owner, 2);
    }
    assert(owner->sends[ACK_QUEUE] == 1 && owner->receives[ACK_QUEUE] == 0);
    for (size_t n = 0; n < 3; n++) {
        application_tick(owner, 2);
        assert(vm_worker_group_wait(owner->groups[0], control) == TASK_WAIT_QUEUED);
        assert(vm_worker_group_wait(owner->groups[0], handler) == TASK_WAIT_WORKER_RECEIVE);
        VMQueueUsage usage = vm_worker_service_usage(owner->service, ACK_QUEUE);
        assert(usage.messages == 1 && usage.buffered == 0);
        assert(vm_worker_service_usage(owner->service, RESPONSE_QUEUE).buffered == 1);
        assert(owner->ack_submissions == 1 && owner->sink_writes[0] == 1 &&
               !owner->items[0].ack_observed);
    }
    assert(vm_worker_group_pump(owner->groups[0], owner->now, 0));
    application_poll(owner);
    assert(vm_worker_group_wait(owner->groups[0], handler) == TASK_WAIT_QUEUED);
    assert(owner->ack_submissions == 1 && owner->sink_writes[0] == 1);
}

static bool application_finalise(ApplicationOwner *owner, bool succeed)
{
    if (owner->failed || owner->now >= APP_DEADLINE) {
        return false;
    }
    for (size_t i = 0; i < APP_ITEMS; i++) {
        if (owner->items[i].sink != SINK_COMMITTED || !owner->items[i].ack_observed) {
            return false;
        }
    }
    application_trace(owner, EVENT_FINALISE_ATTEMPT, 0);
    if (!succeed) {
        owner->failed = true;
        return false;
    }
    application_trace(owner, EVENT_FINALISE, 0);
    owner->finalised = true;
    return true;
}

static void application_complete_handler(ApplicationOwner *owner)
{
    for (size_t n = 0; n < APP_TURNS && !vm_worker_group_done(owner->groups[0]); n++) {
        application_tick(owner, 3);
    }
    assert(vm_worker_group_done(owner->groups[0]) && !vm_worker_group_failed(owner->groups[0]));
    for (size_t n = 0; n < APP_TURNS && !vm_worker_group_done(owner->groups[1]); n++) {
        application_tick(owner, 3);
    }
    VMTaskId tasks[] = {owner->handler, owner->control, owner->producer, owner->sink};
    for (size_t i = 0; i < 4; i++) {
        assert(vm_worker_group_status(owner->groups[i / 2], tasks[i]) == TASK_COMPLETED);
    }
    owner->helpers_completed = true;
    Value *result = vm_worker_group_result(owner->groups[0], owner->handler);
    assert(result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Ok"));
    Value *items = result->as.named.values[0];
    assert(items->kind == V_ARRAY && items->as.sequence.count == APP_ITEMS);
    for (size_t i = 0; i < APP_ITEMS; i++) {
        assert(application_number(items->as.sequence.items[i]) == i + 1);
    }
    assert(owner->items[0].ack_observed && owner->items[1].ack_sent);
    owner->items[1].ack_observed = true;
    application_trace(owner, EVENT_ACK_OBSERVED, 2);
}

static void application_host_barrier(ApplicationOwner *owner)
{
    for (size_t i = 0; i < APP_ITEMS; i++) {
        assert(owner->items[i].sink != SINK_IN_FLIGHT);
    }
    assert(!owner->host_barrier);
    application_trace(owner, EVENT_HOST_BARRIER, 0);
    owner->host_barrier = true;
}

static bool application_quiesce(ApplicationOwner *owner)
{
    for (size_t i = 0; i < APP_ITEMS; i++) {
        if (owner->items[i].sink == SINK_IN_FLIGHT) {
            return false;
        }
    }
    if (!owner->host_barrier) {
        return false;
    }
    if (!owner->quiescent) {
        application_trace(owner, EVENT_QUIESCENT, 0);
    }
    owner->quiescent = true;
    return true;
}

static bool application_destroy(ApplicationOwner *owner)
{
    if (!owner->quiescent) {
        return false;
    }
    if (!owner->finalised) {
        owner->failed = true;
        application_trace(owner, EVENT_ABORT, 0);
    }
    for (size_t i = 0; i < 2; i++) {
        vm_worker_group_stop(owner->groups[i]);
        /* Cancelled queued completions still own their snapshot until delivery. */
        assert(vm_worker_group_pump(owner->groups[i], owner->now, 0));
    }
    application_poll(owner);
    VMServiceOutcome outcome;
    while (vm_worker_service_next(owner->service, &outcome)) {
        application_outcome(owner, &outcome);
        if (outcome.receive && outcome.message.id) {
            application_lease(owner, outcome.queue, outcome.message, false);
            application_release(owner, outcome.queue, outcome.message);
            owner->released[outcome.queue]++;
        }
    }
    if (owner->held_output.id) {
        application_release(owner, OUTPUT_QUEUE, owner->held_output);
        owner->released[OUTPUT_QUEUE]++;
        owner->held_output = (VMQueueTicket){0};
    }
    for (size_t queue = 0; queue < APP_QUEUES; queue++) {
        assert(vm_worker_service_abort(owner->service, queue));
        VMQueueTicket discarded;
        while (vm_worker_service_discarded(owner->service, queue, &discarded)) {
            application_lease(owner, queue, discarded, true);
            application_release(owner, queue, discarded);
        }
        VMQueueUsage usage = vm_worker_service_usage(owner->service, queue);
        assert(!usage.messages && !usage.buffered && !usage.receivers);
        assert(usage.bytes == (queue == ACK_QUEUE ? owner->retained_result_charge : 0));
    }
    for (size_t i = 0; i < owner->operation_count; i++) {
        assert(owner->operations[i].observed);
    }
    for (size_t i = 0; i < owner->lease_count; i++) {
        assert(owner->leases[i].released);
    }
    assert(vm_worker_service_destroy(owner->service));
    if (owner->retained_result_charge) {
        Value *result = vm_worker_group_result(owner->groups[0], owner->handler);
        assert(result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Error"));
        Value *message = result->as.named.values[0];
        assert(message->snapshot && message->kind == V_STR &&
               message->as.bytes.length == strlen("sink rejected"));
        assert(!memcmp(message->as.bytes.data, "sink rejected", strlen("sink rejected")));
    }
    for (size_t group = 0; group < 2; group++) {
        VMWorkerOutcome terminal;
        size_t count = 0;
        unsigned seen = 0;
        while (vm_worker_group_next(owner->groups[group], &terminal)) {
            assert(terminal.reason == WORKER_EXPECTED || terminal.reason == WORKER_STOPPED ||
                   (owner->failed && terminal.reason == WORKER_FAILED));
            VMTaskId expected[] = {owner->handler, owner->control, owner->producer, owner->sink};
            size_t index = 4;
            for (size_t i = group * 2; i < group * 2 + 2; i++) {
                if (expected[i].session == terminal.task.session &&
                    expected[i].slot == terminal.task.slot) {
                    index = i;
                }
            }
            assert(index < 4 && !(seen & (1u << index)));
            seen |= 1u << index;
            if (owner->expired_mask & (1u << index)) {
                assert(terminal.reason == WORKER_FAILED && terminal.status == TASK_CANCELLED);
            }
            if (owner->helpers_completed) {
                assert(terminal.reason == WORKER_EXPECTED && terminal.status == TASK_COMPLETED);
            }
            count++;
        }
        assert(count == 2 && vm_worker_group_done(owner->groups[group]));
        vm_worker_group_destroy(owner->groups[group]);
    }
    for (size_t i = 0; i < APP_ITEMS; i++) {
        release(owner->responses[i]);
        release(owner->acks[i]);
    }
    owner->destroyed = true;
    application_trace(owner, EVENT_DESTROY, 0);
    return true;
}

static void application_check_trace(ApplicationOwner *owner)
{
    size_t commit[APP_ITEMS] = {SIZE_MAX, SIZE_MAX}, ack[APP_ITEMS] = {SIZE_MAX, SIZE_MAX};
    size_t observed[APP_ITEMS] = {SIZE_MAX, SIZE_MAX}, quiet = SIZE_MAX, barrier = SIZE_MAX;
    for (size_t i = 0; i < owner->trace_count; i++) {
        TraceEvent event = owner->trace[i];
        if (event.kind == EVENT_COMMIT) {
            assert(commit[event.item - 1] == SIZE_MAX);
            commit[event.item - 1] = i;
        }
        if (event.kind == EVENT_ACK_SEND && owner->items[event.item - 1].sink == SINK_COMMITTED) {
            assert(commit[event.item - 1] < i && ack[event.item - 1] == SIZE_MAX);
            ack[event.item - 1] = i;
        }
        if (event.kind == EVENT_ACK_OBSERVED) {
            assert(ack[event.item - 1] < i);
            observed[event.item - 1] = i;
        }
        if (event.kind == EVENT_FINALISE_ATTEMPT) {
            assert(observed[0] < i && observed[1] < i);
        }
        if (event.kind == EVENT_FINALISE) {
            assert(observed[0] < i && observed[1] < i && !owner->failed);
        }
        if (event.kind == EVENT_HOST_BARRIER) {
            assert(barrier == SIZE_MAX);
            barrier = i;
        }
        if (event.kind == EVENT_QUIESCENT) {
            assert(barrier < i);
            quiet = i;
        }
        if (event.kind == EVENT_BEGIN || event.kind == EVENT_COMMIT ||
            event.kind == EVENT_UNKNOWN) {
            assert(quiet == SIZE_MAX);
        }
        if (event.kind == EVENT_DESTROY) {
            assert(quiet < i);
        }
    }
    assert(owner->destroyed);
    for (size_t i = 0; i < APP_ITEMS; i++) {
        assert(owner->sink_writes[i] <= 1);
        if (owner->sink_writes[i]) {
            assert(!strcmp(owner->sink_output[i], application_output[i]));
        }
    }
}

static void application_success(ApplicationProgram *app, unsigned mode)
{
    ApplicationOwner owner;
    application_setup(&owner, app);
    assert(!application_finalise(&owner, true));
    application_first_output(&owner);
    assert(application_sink_begin(&owner));
    application_sink_complete(&owner, SINK_COMMITTED);
    assert(!application_finalise(&owner, true));
    if (mode == 1) {
        application_ack_pressure(&owner);
    } else {
        application_control_complete(&owner);
        application_tick(&owner, 3);
        assert(application_ack_offer(&owner, owner.acks[0]));
    }
    if (mode == 2) {
        assert(!application_ack_offer(&owner, owner.acks[0]));
    }
    application_tick(&owner, 3);
    application_receive_output(&owner);
    application_until_ack(&owner, 2);
    assert(owner.items[0].ack_observed && owner.sink_writes[0] == 1);
    if (mode == 2) {
        assert(!application_ack_offer(&owner, owner.acks[0]));
    }
    assert(application_sink_begin(&owner));
    application_sink_complete(&owner, SINK_COMMITTED);
    assert(application_ack_offer(&owner, owner.acks[1]));
    application_complete_handler(&owner);
    for (size_t i = 0; i < APP_QUEUES; i++) {
        assert(owner.sends[i] == 2 && owner.receives[i] == 2 && owner.released[i] == 2);
    }
    assert(owner.ack_submissions == 2 && owner.rejected_acks == (mode == 2 ? 2 : 0));
    if (mode == 4) {
        owner.now = APP_DEADLINE;
        assert(!owner.failed && owner.items[0].ack_observed && owner.items[1].ack_observed);
        assert(!application_finalise(&owner, true));
    } else {
        assert(application_finalise(&owner, mode != 3) == (mode != 3));
    }
    assert(!application_destroy(&owner));
    assert(!application_quiesce(&owner));
    application_host_barrier(&owner); /* Explicit fake-adapter notification. */
    assert(application_quiesce(&owner) && application_destroy(&owner));
    application_check_trace(&owner);
}

static void application_handler_error(ApplicationOwner *owner, const char *message)
{
    for (size_t n = 0; n < APP_TURNS && !vm_worker_group_result(owner->groups[0], owner->handler);
         n++) {
        application_tick(owner, 3);
    }
    Value *result = vm_worker_group_result(owner->groups[0], owner->handler);
    assert(result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Error"));
    assert(result->as.named.count == 1);
    Value *error = result->as.named.values[0];
    assert(error->kind == V_STR && error->as.bytes.length == strlen(message));
    assert(!memcmp(error->as.bytes.data, message, strlen(message)));
    assert(owner->receives[RESPONSE_QUEUE] == 1 && !owner->items[0].ack_observed);
    owner->failed = true;
}

static Value *application_ack_value(ApplicationProgram *app, size_t run, size_t item,
                                    const char *body, bool committed)
{
    Value *fields[] = {value_size(run), value_size(item), application_bytes(V_BYTES, body),
                       value_bool(committed),
                       application_bytes(V_STR, committed ? "" : "sink rejected")};
    Value *result = NULL;
    assert(fields[0] && fields[1] && fields[3]);
    assert(vm_schema_record_create(app->payloads[ACK_QUEUE], fields, 5, &result) == SCHEMA_OK);
    for (size_t i = 0; i < 5; i++) {
        release(fields[i]);
    }
    return result;
}

static void application_failed_cleanup(ApplicationOwner *owner)
{
    owner->failed = true;
    assert(!application_finalise(owner, true));
    /* A completed callback is not an adapter-wide quiescence notification. */
    assert(!application_quiesce(owner) && !application_destroy(owner));
    application_host_barrier(owner);
    assert(application_quiesce(owner) && application_destroy(owner));
    application_check_trace(owner);
}

static void application_identity_rejections(ApplicationProgram *app)
{
    ApplicationOwner owner;
    application_setup(&owner, app);
    application_first_output(&owner);
    assert(application_sink_begin(&owner));
    application_sink_complete(&owner, SINK_COMMITTED);
    VMOperationId before, after;
    assert(application_handler_wait(&owner, ACK_QUEUE, &before));
    Value *wrong[] = {application_ack_value(app, 8, 1, "a\n", true),
                      application_ack_value(app, 7, 2, "b c\n", true),
                      application_ack_value(app, 7, 1, "wrong\n", true),
                      application_ack_value(app, 6, 1, "a\n", true)};
    for (size_t i = 0; i < 4; i++) {
        assert(!application_ack_offer(&owner, wrong[i]));
        release(wrong[i]);
    }
    assert(application_handler_wait(&owner, ACK_QUEUE, &after));
    assert(application_same_operation(before, after));
    assert(owner.rejected_acks == 4 && !owner.ack_submissions && owner.sink_writes[0] == 1);
    assert(!vm_worker_service_usage(owner.service, ACK_QUEUE).messages);
    application_failed_cleanup(&owner);

    /* Independently bypass the owner filter: the saved handler must reject each
     * malformed correlation rather than progress to the second response. */
    for (size_t kind = 0; kind < 3; kind++) {
        application_setup(&owner, app);
        application_first_output(&owner);
        assert(application_sink_begin(&owner));
        application_sink_complete(&owner, SINK_COMMITTED);
        application_control_complete(&owner);
        application_tick(&owner, 3);
        Value *ack = application_ack_value(app, kind == 0 ? 8 : 7, kind == 1 ? 2 : 1,
                                           kind == 2 ? "wrong\n" : "a\n", true);
        VMOperationId operation = application_native_wait(&owner, owner.sink, "ack1");
        assert(vm_worker_service_send_value(owner.service, 1, ACK_QUEUE, operation, ack));
        application_register(&owner, 1, ACK_QUEUE, operation, false);
        release(ack);
        application_handler_error(&owner, "wrong acknowledgement identity");
        assert(!owner.sink_writes[1] && owner.sink_writes[0] == 1);
        application_failed_cleanup(&owner);
    }
}

static void application_expire(ApplicationOwner *owner)
{
    VMTaskId tasks[] = {owner->handler, owner->control, owner->producer, owner->sink};
    for (size_t i = 0; i < 4; i++) {
        if (vm_worker_group_status(owner->groups[i / 2], tasks[i]) < TASK_COMPLETED) {
            owner->expired_mask |= 1u << i;
        }
    }
    assert(owner->expired_mask);
    for (size_t group = 0; group < 2; group++) {
        assert(vm_worker_group_pump(owner->groups[group], owner->now, 0));
    }
    for (size_t i = 0; i < 4; i++) {
        if (owner->expired_mask & (1u << i)) {
            assert(vm_worker_group_status(owner->groups[i / 2], tasks[i]) == TASK_CANCELLED);
        }
    }
}

static size_t application_status_count(const ApplicationOwner *owner, size_t queue, bool receive,
                                       VMQueueStatus status)
{
    size_t count = 0;
    for (size_t i = 0; i < owner->operation_count; i++) {
        const ApplicationOperation *entry = &owner->operations[i];
        if (entry->queue == queue && entry->receive == receive && entry->status == status) {
            count++;
        }
    }
    return count;
}

static void application_deadline_gates(ApplicationProgram *app)
{
    ApplicationOwner owner;
    application_setup_count(&owner, app, 1);
    assert(!owner.failed && !owner.items[1].admitted);
    owner.now = APP_DEADLINE;
    assert(!application_admit(&owner, 2));
    application_expire(&owner);
    application_failed_cleanup(&owner);
    for (size_t committed = 0; committed < 2; committed++) {
        application_setup(&owner, app);
        application_first_output(&owner);
        if (committed) {
            assert(application_sink_begin(&owner));
            application_sink_complete(&owner, SINK_COMMITTED);
        }
        assert(!owner.failed && !owner.items[0].ack_sent);
        owner.now = APP_DEADLINE;
        if (committed) {
            assert(!application_ack_offer(&owner, owner.acks[0]));
        } else {
            assert(owner.held_output.id && owner.items[0].sink == SINK_NOT_STARTED);
            assert(!application_sink_begin(&owner));
        }
        application_expire(&owner);
        application_failed_cleanup(&owner);
    }
}

static void application_failure(ApplicationProgram *app, unsigned mode)
{
    ApplicationOwner owner;
    application_setup(&owner, app);
    if (mode == 0) {
        application_tick(&owner, 3);
        VMOperationId waiting;
        assert(application_handler_wait(&owner, RESPONSE_QUEUE, &waiting));
        vm_worker_group_stop(owner.groups[0]);
        assert(!owner.sends[RESPONSE_QUEUE] && !owner.receives[RESPONSE_QUEUE]);
        assert(!owner.sink_writes[0]);
    } else {
        application_first_output(&owner);
        if (mode == 1) {
            vm_worker_group_stop(owner.groups[0]);
            assert(owner.sends[OUTPUT_QUEUE] == 1 && !owner.sink_writes[0]);
        } else {
            assert(application_sink_begin(&owner));
            assert(!application_quiesce(&owner) && !application_destroy(&owner));
            if (mode == 5) {
                owner.now = APP_DEADLINE;
                application_expire(&owner);
                owner.failed = true;
                assert(!application_quiesce(&owner) && !application_destroy(&owner));
                application_sink_complete(&owner, SINK_COMMITTED);
                assert(owner.sink_writes[0] == 1 && !owner.ack_submissions);
                assert(!application_quiesce(&owner) && !application_destroy(&owner));
            } else {
                application_sink_complete(&owner, mode == 2   ? SINK_COMMITTED
                                                  : mode == 3 ? SINK_UNKNOWN
                                                              : SINK_REJECTED);
                if (mode == 2) {
                    application_ack_pressure(&owner);
                    /* Transport committed, but cancellation wins before the
                     * handler executes the queued acknowledgement. No replay. */
                    vm_worker_group_stop(owner.groups[0]);
                    assert(owner.sends[ACK_QUEUE] == 1 && !owner.items[0].ack_observed);
                    assert(!vm_worker_group_result(owner.groups[0], owner.handler));
                } else if (mode == 3) {
                    assert(!application_ack_offer(&owner, owner.acks[0]));
                    assert(owner.sink_writes[0] == 1 && owner.items[0].sink == SINK_UNKNOWN);
                } else {
                    application_control_complete(&owner);
                    application_tick(&owner, 3);
                    Value *ack = application_ack_value(app, 7, 1, "a\n", false);
                    VMSnapshotBudget *budget = vm_snapshot_budget_create(4096, 64, 512);
                    Value *copy = NULL;
                    assert(budget && vm_snapshot_create(budget, app->payloads[ACK_QUEUE], ack,
                                                        &copy) == SNAPSHOT_OK);
                    owner.retained_result_charge = vm_snapshot_budget_used(budget);
                    assert(owner.retained_result_charge > 0);
                    release(copy);
                    assert(!vm_snapshot_budget_used(budget));
                    vm_snapshot_budget_release(budget);
                    assert(application_ack_offer(&owner, ack));
                    release(ack);
                    application_handler_error(&owner, "sink rejected");
                    assert(!owner.sink_writes[0]);
                }
            }
        }
    }
    assert(!owner.items[0].ack_observed && !owner.items[1].ack_observed && !owner.sink_writes[1]);
    application_failed_cleanup(&owner);
    for (size_t i = 0; i < owner.operation_count; i++) {
        const ApplicationOperation *operation = &owner.operations[i];
        bool cancelled = operation->receive &&
                         ((mode == 0 && operation->queue == RESPONSE_QUEUE) ||
                          ((mode == 1 || mode == 3 || mode == 5) && operation->queue == ACK_QUEUE));
        assert(operation->status == (cancelled            ? QUEUE_CANCELLED
                                     : operation->receive ? QUEUE_RECEIVED
                                                          : QUEUE_COMMITTED));
    }
    if (mode == 0) {
        assert(owner.operation_count == 1);
        assert(application_status_count(&owner, RESPONSE_QUEUE, true, QUEUE_CANCELLED) == 1);
    } else {
        assert(application_status_count(&owner, OUTPUT_QUEUE, false, QUEUE_COMMITTED) == 1);
        assert(application_status_count(&owner, OUTPUT_QUEUE, true, QUEUE_RECEIVED) == 1);
        size_t discarded = 0;
        for (size_t i = 0; i < owner.lease_count; i++) {
            if (owner.leases[i].discarded && owner.leases[i].queue == RESPONSE_QUEUE) {
                discarded++;
            }
        }
        assert(discarded == 1);
        if (mode == 2 || mode == 4) {
            assert(application_status_count(&owner, ACK_QUEUE, false, QUEUE_COMMITTED) == 1);
            assert(application_status_count(&owner, ACK_QUEUE, true, QUEUE_RECEIVED) == 1);
        } else {
            assert(application_status_count(&owner, ACK_QUEUE, true, QUEUE_CANCELLED) == 1);
        }
    }
}

void worker_application_contracts(const char *path)
{
    ApplicationProgram app = {0};
    application_load(&app, path);
    application_preflight(&app);
    /* Complete runs: success, full control ring, duplicate Ack, finaliser failure,
     * and otherwise-eligible finalisation blocked by the work deadline. */
    for (unsigned mode = 0; mode < 5; mode++) {
        application_success(&app, mode);
    }
    application_identity_rejections(&app);
    application_deadline_gates(&app);
    /* Cancel before commit, cancel after Output commit, committed/lost Ack,
     * unknown sink outcome, negative Ack, and in-flight completion after expiry. */
    for (unsigned mode = 0; mode < 6; mode++) {
        application_failure(&app, mode);
    }
    vm_schema_call_release(app.contract);
    free_program(&app.program);
    puts("typed worker application completion: ok");
}

#include "platform.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "verify.h"
#include "worker_service.h"
#include "crawl_delivery.h"
#include "crawl_emitter.h"
#include "crawl_invocation.h"
#include "typed_native.h"
#include "crawl_registry.h"
#include "render.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <dirent.h>
#include <sys/stat.h>

static char *params[] = {"context", "fail"};
static Instruction code[] = {{.op = OP_LOAD, .name = "fail"},
                             {.op = OP_AWAIT_CALL, .name = "async_fake_read", .arity = 1},
                             {.op = OP_STORE, .name = "data"},
                             {.op = OP_LOAD, .name = "context"},
                             {.op = OP_RETURN}};
static Function functions[] = {
    {.name = "captured",
     .is_async = true,
     .params = params,
     .param_count = 2,
     .ins = code,
     .ins_count = 5},
    {.name = "ordinary", .params = params, .param_count = 2, .ins = code, .ins_count = 5}};
static Program program = {.functions = functions, .count = 2};

void worker_callable_contracts(void)
{
    VM vm = {.program = &program};
    Value *context = value_data(V_STR, (const uint8_t *)"retained context", 16);
    Value *input = value_new(V_BOOL);
    assert(context && input);
    input->as.boolean = false;
    for (size_t mode = 0; mode < 4; mode++) {
        const char *error;
        CaptureCheck status;
        Value *closure = value_closure("captured", &context, 1, &status);
        assert(closure && status == CAPTURE_ALLOWED);
        VMWorkerGroup *group = vm_worker_group_create(&vm, 1, 1, &error);
        assert(!vm_worker_group_add_callable(group, closure, &input, 0, UINT64_MAX, &error).slot);
        assert(!vm_worker_group_add_callable(group, closure, NULL, 1, UINT64_MAX, &error).slot);
        Value *missing[] = {NULL};
        assert(!vm_worker_group_add_callable(group, closure, missing, 1, UINT64_MAX, &error).slot);
        assert(error && !strcmp(error, "VM trap: invalid function argument"));
        assert(context->refs == 2 && input->refs == 1);
        Value *wrong = value_data(V_STR, (const uint8_t *)"ordinary", 8);
        Value *arguments[] = {context, input};
        assert(!vm_worker_group_add_callable(group, wrong, arguments, 2, UINT64_MAX, &error).slot);
        release(wrong);
        VMTaskId task = vm_worker_group_add_callable(group, closure, &input, 1,
                                                     mode == 2 ? 1 : UINT64_MAX, &error);
        assert(task.slot && !error);
        release(closure); /* Admission must own the environment, not borrow its shell. */
        assert(context->refs == 2);
        assert(vm_worker_group_expect_completion(group, task) && vm_worker_group_start(group));
        assert(vm_worker_group_pump(group, 0, 100));
        VMOperationId operation;
        Value *borrowed;
        assert(vm_worker_group_pending(group, task, &operation, &borrowed) && borrowed == input);
        VMWorkerQueueLimits limits = {1, 1, 1, 1};
        VMWorkerService *service = vm_worker_service_create(&group, 1, 1, &limits, 1);
        uint8_t grants[] = {VM_SERVICE_RECEIVE};
        VMServiceInvocation token;
        assert(vm_worker_service_begin(service, 0, operation, grants, 1, &token));
        assert(vm_worker_service_invoke_receive(service, token, operation, 0));
        if (mode == 0) {
            /* Typed error delivery still resumes the captured async function. */
            assert(vm_worker_service_close(service, 0));
            vm_worker_service_poll(service);
            assert(vm_worker_group_pump(group, 0, 100));
            assert(vm_worker_group_result(group, task) == context);
        } else if (mode == 2) {
            assert(vm_worker_group_pump(group, 1, 100));
            assert(vm_worker_group_failed(group));
        } else {
            if (mode == 3) {
                assert(vm_worker_service_close(service, 0));
                vm_worker_service_poll(service); /* Cancellation after completion enqueue. */
            }
            vm_worker_group_stop(group);
        }
        vm_worker_service_poll(service);
        assert(!vm_worker_service_invoke_receive(service, token, operation, 0));
        VMServiceOutcome outcome;
        assert(vm_worker_service_next(service, &outcome));
        assert(!vm_worker_service_next(service, &outcome));
        assert(vm_worker_service_destroy(service));
        vm_worker_group_destroy(group);
        assert(context->refs == 1 && input->refs == 1);
    }
    /* Named async values use the same checked path without captures. */
    const char *error;
    VMTasks *tasks = vm_tasks_create(&vm, 1, 1, &error);
    Value *name = value_data(V_STR, (const uint8_t *)"captured", 8);
    Value *arguments[] = {context, input};
    VMTaskId task =
        vm_tasks_spawn_callable(tasks, (VMTaskId){0}, name, arguments, 2, UINT64_MAX, &error);
    assert(task.slot && !error);
    release(name);
    assert(vm_tasks_cancel(tasks, task) && vm_tasks_destroy(tasks));
    assert(context->refs == 1 && input->refs == 1);
    release(input);
    release(context);
}

static Value *field(Value *record, const char *name)
{
    assert(record && record->kind == V_RECORD);
    for (size_t i = 0; i < record->as.named.count; i++) {
        if (!strcmp(record->as.named.names[i], name)) {
            return record->as.named.values[i];
        }
    }
    assert(false);
    return NULL;
}

static void text_is(Value *value, const char *text)
{
    assert(value && value->kind == V_STR && value->as.bytes.length == strlen(text));
    assert(!memcmp(value->as.bytes.data, text, strlen(text)));
}

void worker_dispatch_artifact(const char *path)
{
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long length = ftell(file);
    assert(length > 0 && length < 1048576 && !fseek(file, 0, SEEK_SET));
    uint8_t *bytes = malloc((size_t)length);
    assert(bytes && fread(bytes, 1, (size_t)length, file) == (size_t)length && !fclose(file));
    Program loaded = {0};
    const char *error;
    assert(decode(bytes, (size_t)length, &loaded, &error) && verify(&loaded, &error));
    free(bytes);
    VM vm = {.program = &loaded};
    /* v10 keeps jobs unqualified. The v9 module number is compiler-owned. */
    Function *factory = NULL;
    for (size_t i = 0; i < loaded.count; i++) {
        const char *name = loaded.functions[i].name;
        size_t size = strlen(name);
        if (!strcmp(name, "jobs") || (size >= 5 && !strcmp(name + size - 5, "_jobs"))) {
            assert(!factory);
            factory = &loaded.functions[i];
        }
    }
    assert(factory);
    Value *jobs = execute(&vm, factory, NULL);
    assert(jobs && !vm.error && jobs->kind == V_ARRAY && jobs->as.sequence.count == 2);
    VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
    VMTaskId tasks[2];
    for (size_t i = 0; i < 2; i++) {
        assert(jobs->as.sequence.items[i]->kind == V_CLOSURE);
        tasks[i] = vm_worker_group_add_callable(group, jobs->as.sequence.items[i], NULL, 0,
                                                UINT64_MAX, &error);
        assert(tasks[i].slot && !error && vm_worker_group_expect_completion(group, tasks[i]));
        assert(vm_worker_group_status(group, tasks[i]) == TASK_READY);
    }
    release(jobs); /* Includes Route callbacks and both differently typed contexts. */
    assert(vm_worker_group_start(group));
    size_t turns = 0;
    while (!vm_worker_group_done(group)) {
        assert(++turns < 10000 && vm_worker_group_pump(group, 0, 1));
    }
    assert(!vm_worker_group_failed(group));
    const char *keys[] = {"food", "drinks:tea"}, *kinds[] = {"catalogue", "product"};
    for (size_t i = 0; i < 2; i++) {
        Value *result = vm_worker_group_result(group, tasks[i]);
        assert(result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Ok") &&
               result->as.named.count == 1);
        Value *item = result->as.named.values[0];
        text_is(field(item, "kind"), kinds[i]);
        text_is(field(item, "key"), keys[i]);
        VMWorkerOutcome outcome;
        assert(vm_worker_group_next(group, &outcome) && outcome.reason == WORKER_EXPECTED);
    }
    vm_worker_group_destroy(group);
    free_program(&loaded);
    puts("compiled contextual worker dispatch: ok");
}

/* The same source-authored route closures run under a native worker owner.
 * No source scheduler or crawler API is implied by this integration probe. */
static size_t http_probe_descriptors(void)
{
    /* /dev/fd is available on both supported native test platforms. Counting
     * this process observes worker-owned sockets, unlike the template VM. */
    DIR *directory = opendir("/dev/fd");
    assert(directory);
    size_t count = 0;
    struct dirent *entry;
    while ((entry = readdir(directory))) {
        if (entry->d_name[0] >= '0' && entry->d_name[0] <= '9') count++;
    }
    assert(!closedir(directory));
    return count;
}

static off_t http_probe_received(const char *path)
{
    struct stat status;
    assert(!stat(path, &status));
    return status.st_size;
}

/* Exercise delivery with the exact Item schema and a real extracted record. */
static void crawl_delivery_contracts(VMSchemaHandle *type, Value *item)
{
    VMCrawlDelivery *delivery = vm_crawl_delivery_create(2, 65536, type, 128, 4096);
    VMCrawlDelivery *other = vm_crawl_delivery_create(1, 65536, type, 128, 4096);
    assert(delivery && other);
    VMQueueTicket first, second, third, taken, foreign;
    Value *borrowed = NULL;
    assert(!vm_crawl_delivery_begin_finalise(delivery));
    assert(!vm_crawl_delivery_finish(delivery, true));
    Value *wrong = value_size(1);
    assert(vm_crawl_delivery_admit(delivery, wrong, &first) != QUEUE_COMMITTED);
    release(wrong);
    assert(vm_crawl_delivery_report(delivery).accepted == 0);
    assert(vm_crawl_delivery_admit(delivery, item, &first) == QUEUE_COMMITTED);
    assert(vm_crawl_delivery_admit(delivery, item, &second) == QUEUE_COMMITTED);
    assert(vm_crawl_delivery_admit(other, item, &foreign) == QUEUE_COMMITTED);
    assert(vm_crawl_delivery_admit(delivery, item, &third) == QUEUE_LIMIT);
    assert(vm_crawl_delivery_report(delivery).acknowledged == 0);
    assert(!vm_crawl_delivery_resolve(delivery, first, CRAWL_ITEM_ACKNOWLEDGED));
    assert(vm_crawl_delivery_take(delivery, &taken, &borrowed));
    assert(taken.owner == first.owner && taken.id == first.id);
    text_is(field(borrowed, "text"), "Shop");
    assert(!vm_crawl_delivery_resolve(delivery, foreign, CRAWL_ITEM_ACKNOWLEDGED));
    assert(!vm_crawl_delivery_resolve(delivery, first, (VMCrawlItemOutcome)99));
    size_t charged = vm_crawl_delivery_usage(delivery).bytes;
    retain(borrowed); /* A buffered backend must account for its retained alias. */
    assert(vm_crawl_delivery_resolve(delivery, first, CRAWL_ITEM_ACKNOWLEDGED));
    assert(vm_crawl_delivery_usage(delivery).bytes == charged);
    release(borrowed);
    assert(vm_crawl_delivery_usage(delivery).bytes < charged);
    assert(!vm_crawl_delivery_resolve(delivery, first, CRAWL_ITEM_FAILED));
    assert(vm_crawl_delivery_admit(delivery, item, &third) == QUEUE_COMMITTED);
    assert(third.id != first.id);
    assert(!vm_crawl_delivery_resolve(delivery, first, CRAWL_ITEM_ACKNOWLEDGED));
    assert(vm_crawl_delivery_take(delivery, &taken, &borrowed) && taken.id == second.id);
    vm_crawl_delivery_stop(delivery); /* Third was never submitted; second remains owned. */
    vm_crawl_delivery_stop(delivery);
    VMCrawlDeliveryReport report = vm_crawl_delivery_report(delivery);
    assert(report.accepted == 3 && report.acknowledged == 1 && report.rejected == 1);
    assert(!report.pending && report.submitted == 1 && !report.unknown && !report.failed);
    assert(vm_crawl_delivery_admit(delivery, item, &taken) == QUEUE_CLOSED);
    assert(!vm_crawl_delivery_begin_finalise(delivery));
    text_is(field(borrowed, "text"), "Shop");
    assert(vm_crawl_delivery_resolve(delivery, second, CRAWL_ITEM_UNKNOWN));
    assert(vm_crawl_delivery_begin_finalise(delivery));
    assert(!vm_crawl_delivery_begin_finalise(delivery));
    assert(vm_crawl_delivery_finish(delivery, false));
    assert(!vm_crawl_delivery_finish(delivery, true));
    report = vm_crawl_delivery_report(delivery);
    assert(report.sink == CRAWL_SINK_FAILED && report.unknown == 1 && report.acknowledged == 1);
    assert(report.accepted == report.acknowledged + report.failed + report.unknown + report.rejected);
    assert(!vm_crawl_delivery_usage(delivery).bytes && !vm_crawl_delivery_usage(delivery).messages);
    vm_crawl_delivery_destroy(delivery);
    vm_crawl_delivery_stop(other);
    assert(vm_crawl_delivery_report(other).rejected == 1);
    assert(vm_crawl_delivery_begin_finalise(other) && vm_crawl_delivery_finish(other, true));
    vm_crawl_delivery_destroy(other);

    delivery = vm_crawl_delivery_create(1, 65536, type, 128, 4096);
    assert(delivery && vm_crawl_delivery_admit(delivery, item, &first) == QUEUE_COMMITTED);
    size_t item_bytes = vm_crawl_delivery_usage(delivery).bytes;
    vm_crawl_delivery_close(delivery); /* Graceful close still submits admitted work. */
    assert(vm_crawl_delivery_take(delivery, &taken, &borrowed));
    assert(vm_crawl_delivery_resolve(delivery, taken, CRAWL_ITEM_FAILED));
    assert(vm_crawl_delivery_begin_finalise(delivery) && vm_crawl_delivery_finish(delivery, true));
    report = vm_crawl_delivery_report(delivery);
    assert(report.failed == 1 && report.sink == CRAWL_SINK_FINISHED && !report.acknowledged);
    vm_crawl_delivery_destroy(delivery);
    delivery = vm_crawl_delivery_create(1, item_bytes, type, 128, 4096);
    assert(delivery && vm_crawl_delivery_admit(delivery, item, &first) == QUEUE_COMMITTED);
    assert(vm_crawl_delivery_take(delivery, &taken, &borrowed));
    retain(borrowed);
    assert(vm_crawl_delivery_resolve(delivery, taken, CRAWL_ITEM_ACKNOWLEDGED));
    assert(vm_crawl_delivery_usage(delivery).messages == 0);
    assert(vm_crawl_delivery_usage(delivery).bytes == item_bytes);
    assert(vm_crawl_delivery_admit(delivery, item, &second) == QUEUE_LIMIT);
    assert(vm_crawl_delivery_report(delivery).accepted == 1);
    release(borrowed);
    assert(vm_crawl_delivery_usage(delivery).bytes == 0);
    assert(vm_crawl_delivery_admit(delivery, item, &second) == QUEUE_COMMITTED);
    vm_crawl_delivery_stop(delivery);
    assert(vm_crawl_delivery_report(delivery).rejected == 1);
    assert(vm_crawl_delivery_begin_finalise(delivery) && vm_crawl_delivery_finish(delivery, true));
    vm_crawl_delivery_destroy(delivery);
    delivery = vm_crawl_delivery_create(1, 1, type, 128, 4096);
    assert(delivery && vm_crawl_delivery_admit(delivery, item, &first) == QUEUE_LIMIT);
    assert(!vm_crawl_delivery_report(delivery).accepted && !vm_crawl_delivery_usage(delivery).bytes);
    vm_crawl_delivery_close(delivery);
    assert(vm_crawl_delivery_begin_finalise(delivery) && vm_crawl_delivery_finish(delivery, true));
    vm_crawl_delivery_destroy(delivery);
    assert(!vm_crawl_delivery_create(0, 65536, type, 128, 4096));
    assert(!vm_crawl_delivery_create(1, 65536, NULL, 128, 4096));
    puts("crawl delivery: bounded typed items, acknowledgement, cancellation and finalisation passed");
}

static void crawl_emitter_contracts(VM *vm, const char *base)
{
    Function *handler = NULL;
    for (size_t i = 0; i < vm->program->count; i++)
        if (!strcmp(vm->program->functions[i].name, "emit_titles")) handler = &vm->program->functions[i];
    assert(handler);
    VMSchemaCall *call = NULL;
    assert(vm_schema_call_create(vm->program->schema_owner,
        (uint32_t)(handler - vm->program->functions), NULL, 0, &call) == SCHEMA_OK);
    VMSchemaHandle *endpoint_type = vm_schema_call_parameter(call, 1);
    enum { EMIT_OK, EMIT_FAILED, EMIT_UNKNOWN, CANCEL_QUEUED, CANCEL_SUBMITTED,
        CANCEL_ACKNOWLEDGED, WRONG_ENDPOINT, SWAPPED_ENDPOINT, BYTE_LIMIT, EMIT_CASES };
    Value *stale = NULL;
    for (size_t mode = 0; mode < EMIT_CASES; mode++) {
        const char *error = NULL;
        VMWorkerGroup *group = vm_worker_group_create(vm, 2, 1, &error);
        assert(group && !error);
        VMCrawlEmitter *owner = vm_crawl_emitter_create(group, endpoint_type,
            mode == BYTE_LIMIT ? 1 : 65536, 128, 4096);
        assert(owner && !vm_crawl_emitter_create(group, endpoint_type, 65536, 128, 4096));
        Value *endpoints[] = {vm_crawl_emitter_prepare(owner), vm_crawl_emitter_prepare(owner)};
        assert(endpoints[0] && endpoints[1] && !vm_crawl_emitter_prepare(owner));
        char address[1024];
        int length = snprintf(address, sizeof(address), "%s/page", base);
        assert(length > 0 && (size_t)length < sizeof(address));
        Value *url = value_data(V_STR, (const uint8_t *)address, (size_t)length);
        VMTaskId tasks[2];
        size_t workers = mode == EMIT_OK ? 2 : 1;
        for (size_t i = 0; i < workers; i++) {
            Value *arguments[] = {url, mode == WRONG_ENDPOINT ? stale : mode == SWAPPED_ENDPOINT ? endpoints[1] : endpoints[i]};
            assert(arguments[1]);
            tasks[i] = vm_worker_group_add(group, handler, arguments, UINT64_MAX, &error);
            assert(tasks[i].slot && !error);
            assert(!vm_crawl_emitter_bind(owner, endpoints[i], (VMTaskId){tasks[i].session + 1, tasks[i].slot, tasks[i].incarnation}));
            assert(!vm_crawl_emitter_bind(owner, endpoints[i], (VMTaskId){tasks[i].session, tasks[i].slot, tasks[i].incarnation + 1}));
            assert(vm_crawl_emitter_bind(owner, endpoints[i], tasks[i]));
            assert(!vm_crawl_emitter_bind(owner, endpoints[i], tasks[i]));
            assert(!vm_crawl_emitter_bind(owner, endpoints[1 - i], tasks[i]));
            assert(vm_worker_group_enable_network(group, tasks[i]));
            assert(vm_worker_group_expect_completion(group, tasks[i]));
        }
        release(url);
        if (!stale) stale = retain(endpoints[0]);
        release(endpoints[0]); release(endpoints[1]);
        assert(vm_worker_group_start(group));
        assert(!vm_crawl_emitter_destroy(owner));
        size_t delivered = 0;
        bool cancelled = false, observed_wait = false;
        if (mode == EMIT_OK) {
            for (size_t turn = 0; vm_crawl_emitter_report(owner).pending != 2; turn++) {
                assert(turn < 10000 && vm_worker_group_pump(group, 0, 2048));
                vm_crawl_emitter_poll(owner);
                struct timespec pause = {0, 1000000};
                assert(!nanosleep(&pause, NULL));
            }
            VMQueueTicket tickets[2];
            Value *item;
            for (size_t i = 0; i < 2; i++) {
                assert(vm_crawl_emitter_take(owner, &tickets[i], &item));
                text_is(field(item, "key"), "first");
            }
            assert(vm_crawl_emitter_report(owner).acknowledged == 0);
            assert(vm_worker_group_pump(group, 0, 2048));
            assert(!vm_worker_group_done(group));
            /* Both resolutions happen without pumping a one-entry event ring. */
            for (size_t i = 0; i < 2; i++)
                assert(vm_crawl_emitter_resolve(owner, tickets[i], CRAWL_ITEM_ACKNOWLEDGED));
            size_t queued = 0, waiting = 0;
            VMOperationId retained = {0};
            for (size_t i = 0; i < 2; i++) {
                VMOperationId operation;
                Value *endpoint, *input;
                assert(vm_worker_group_request(group, tasks[i], &operation, &endpoint, &input));
                VMTaskWait state = vm_worker_group_wait(group, operation);
                if (state == TASK_WAIT_QUEUED) queued++;
                else { assert(state == TASK_WAIT_WORKER_SEND); waiting++; retained = operation; }
            }
            assert(queued == 1 && waiting == 1);
            /* First source resumes and emits again before its peer's completion
             * can be delivered. The retained peer completion must win capacity. */
            assert(vm_worker_group_pump(group, 0, 2048));
            assert(vm_crawl_emitter_take(owner, &tickets[0], &item));
            text_is(field(item, "key"), "second");
            assert(vm_worker_group_wait(group, retained) == TASK_WAIT_QUEUED);
            assert(vm_crawl_emitter_resolve(owner, tickets[0], CRAWL_ITEM_ACKNOWLEDGED));
            delivered = 3;
            observed_wait = true;
        }
        for (size_t turn = 0; !vm_worker_group_done(group); turn++) {
            assert(turn < 10000 && vm_worker_group_pump(group, 0, 2048));
            vm_crawl_emitter_poll(owner);
            VMCrawlDeliveryReport report = vm_crawl_emitter_report(owner);
            if (mode == CANCEL_QUEUED && report.pending) {
                vm_worker_group_stop(group);
                VMQueueTicket suppressed;
                Value *item;
                /* take itself must reconcile cancellation before submission. */
                assert(!vm_crawl_emitter_take(owner, &suppressed, &item));
                assert(vm_crawl_emitter_report(owner).rejected == 1);
                cancelled = true;
                break;
            }
            VMQueueTicket ticket;
            Value *item;
            while (vm_crawl_emitter_take(owner, &ticket, &item)) {
                text_is(field(item, "text"), "Shop");
                assert(!vm_worker_group_done(group));
                assert(!vm_crawl_emitter_begin_finalise(owner));
                /* Pumping without acknowledgement cannot finish the source call. */
                VMCrawlDeliveryReport before = vm_crawl_emitter_report(owner);
                for (size_t pause = 0; pause < 3; pause++) {
                    assert(vm_worker_group_pump(group, 0, 2048));
                    vm_crawl_emitter_poll(owner);
                }
                assert(vm_crawl_emitter_report(owner).acknowledged == before.acknowledged);
                assert(!vm_worker_group_done(group));
                observed_wait = true;
                if (mode == CANCEL_SUBMITTED) {
                    vm_worker_group_stop(group);
                    vm_crawl_emitter_poll(owner);
                    assert(vm_crawl_emitter_report(owner).submitted == 1);
                    assert(!vm_crawl_emitter_destroy(owner));
                    assert(vm_crawl_emitter_resolve(owner, ticket, CRAWL_ITEM_UNKNOWN));
                    cancelled = true;
                    break;
                }
                assert(!vm_crawl_emitter_resolve(owner, (VMQueueTicket){ticket.owner + 1, ticket.id}, CRAWL_ITEM_ACKNOWLEDGED));
                VMCrawlItemOutcome outcome = mode == EMIT_FAILED ? CRAWL_ITEM_FAILED :
                    mode == EMIT_UNKNOWN ? CRAWL_ITEM_UNKNOWN : CRAWL_ITEM_ACKNOWLEDGED;
                assert(vm_crawl_emitter_resolve(owner, ticket, outcome));
                assert(!vm_crawl_emitter_resolve(owner, ticket, outcome));
                delivered++;
                if (mode == CANCEL_ACKNOWLEDGED) {
                    vm_worker_group_stop(group); /* Ack is enqueued but source has not resumed. */
                    vm_crawl_emitter_poll(owner);
                    cancelled = true;
                    break;
                }
            }
            if (cancelled) break;
            if (!vm_worker_group_done(group)) {
                struct timespec pause = {0, 1000000};
                assert(!nanosleep(&pause, NULL));
            }
        }
        VMCrawlDeliveryReport report = vm_crawl_emitter_report(owner);
        if (mode == EMIT_OK) {
            assert(observed_wait && delivered == 4 && report.acknowledged == 4);
            for (size_t i = 0; i < workers; i++) {
                Value *result = vm_worker_group_result(group, tasks[i]);
                assert(result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Ok"));
                Value *expected = value_size(2);
                assert(expected && value_equal(result->as.named.values[0], expected));
                release(expected);
            }
        } else if (mode == CANCEL_QUEUED) {
            assert(cancelled && report.rejected == 1 && !report.acknowledged && !report.unknown);
        } else if (mode == CANCEL_SUBMITTED) {
            assert(cancelled && observed_wait && report.unknown == 1 && !report.acknowledged);
        } else if (mode == CANCEL_ACKNOWLEDGED) {
            assert(cancelled && report.acknowledged == 1 && !report.unknown);
        } else {
            Value *result = vm_worker_group_result(group, tasks[0]);
            assert(result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Error"));
            text_is(result->as.named.values[0], mode == EMIT_FAILED ? "sink rejected item" :
                mode == EMIT_UNKNOWN ? "sink outcome unknown" :
                mode == BYTE_LIMIT ? "crawl item limit" : "invalid crawl output authority");
            assert(report.accepted == (mode == EMIT_FAILED || mode == EMIT_UNKNOWN ? 1 : 0));
            assert(!report.acknowledged);
        }
        assert(!report.pending && !report.submitted);
        assert(vm_crawl_emitter_begin_finalise(owner));
        assert(vm_crawl_emitter_finish(owner, mode != EMIT_FAILED));
        assert(vm_crawl_emitter_destroy(owner));
        vm_worker_group_destroy(group);
    }
    release(stale);
    vm_schema_call_release(call);
    puts("crawl source emission: acknowledged waits, authority, pressure and cancellation passed");
}

static Function *crawl_function(Program *program, const char *name)
{
    for (size_t i = 0; i < program->count; i++)
        if (!strcmp(program->functions[i].name, name)) return &program->functions[i];
    assert(!"missing crawl fixture function");
    return NULL;
}
static void crawl_invocation_contracts(VM *vm, const char *base)
{
    enum { LISTING_OK, DETAIL_OK, NETWORK_DENIED, SINK_FAILURE, STOP_SETUP, EXPIRED,
        SUBMITTED_STOP, FETCH_FAILURE, FINALISE_FAILURE, REQUEST_FINALISE_FAILURE,
        LIMIT_SETUP, UNKNOWN_SINK, HANDLER_FINALISE_FAILURE, BOUNDARY_DIAGNOSTIC, INVOCATION_CASES };
    for (size_t mode = 0; mode < INVOCATION_CASES; mode++) {
        size_t descriptors = http_probe_descriptors();
        char address[1024];
        int length = snprintf(address, sizeof(address), "%s/%s", base, (mode == FETCH_FAILURE || mode == HANDLER_FINALISE_FAILURE) ? "missing" : "page");
        assert(length > 0 && (size_t)length < sizeof(address));
        Value *url = value_data(V_STR, (const uint8_t *)address, (size_t)length);
        Value *listing_context = execute(vm, crawl_function(vm->program, "listing_context"), &url);
        Value *detail_context = execute(vm, crawl_function(vm->program, "detail_context"), &url);
        release(url);
        assert(listing_context && detail_context && !vm->error);
        Function *listing = crawl_function(vm->program, "crawl_listing");
        Function *detail = crawl_function(vm->program, "crawl_detail");
        VMCrawlInvocationLimits limits = {65536, 65536, 128, 4096,
            (mode == EXPIRED || mode == SUBMITTED_STOP || mode == LISTING_OK) ? 1 : UINT64_MAX, mode != NETWORK_DENIED};
        const char *error = NULL;
        assert(!vm_crawl_invocation_create(vm, listing, detail_context, limits, &error));
        assert(error && !strcmp(error, "invalid crawl context"));
        VMCrawlInvocationLimits small = limits;
        small.context_bytes = 1;
        assert(!vm_crawl_invocation_create(vm, listing, listing_context, small, &error));
        assert(error && !strcmp(error, "crawl context limit"));
        Function foreign = *listing;
        assert(!vm_crawl_invocation_create(vm, &foreign, listing_context, limits, &error));
        assert(!vm_crawl_invocation_create(vm, crawl_function(vm->program, "listing"), listing_context, limits, &error));
        assert(!vm_crawl_invocation_create(vm, crawl_function(vm->program, "wrong_output_route"), listing_context, limits, &error));
        assert(!vm_crawl_invocation_create(vm, crawl_function(vm->program, "generic_route"), listing_context, limits, &error));
        assert(!vm_crawl_invocation_create(vm, crawl_function(vm->program, "wrong_result_route"), listing_context, limits, &error));
        size_t references = mode == DETAIL_OK ? detail_context->refs : listing_context->refs;
        VMCrawlInvocation *invocation = vm_crawl_invocation_create(vm,
            mode == DETAIL_OK ? detail : listing, mode == DETAIL_OK ? detail_context : listing_context, limits, &error);
        assert(invocation && !error);
        assert((mode == DETAIL_OK ? detail_context->refs : listing_context->refs) == references);
        assert(vm_crawl_invocation_context_bytes(invocation) > 0);
        assert(vm_crawl_invocation_context_bytes(invocation) <= limits.context_bytes);
        assert(vm_crawl_invocation_context_workspace(invocation) > 0);
        release(listing_context); release(detail_context); /* No source context borrow survives admission. */
        assert(!vm_crawl_invocation_done(invocation));
        assert(!vm_crawl_invocation_destroy(invocation));
        assert(!vm_crawl_invocation_begin_finalise(invocation));
        assert(vm_crawl_invocation_stop_reason(invocation) == CRAWL_STOP_NONE);
        assert(!vm_crawl_invocation_stop(invocation, CRAWL_STOP_DEADLINE));
        assert(!vm_crawl_invocation_finish(invocation, "premature"));
        assert(!vm_crawl_invocation_sink_error(invocation));
        assert(vm_crawl_invocation_stop_reason(invocation) == CRAWL_STOP_NONE);
        if (mode == STOP_SETUP || mode == LIMIT_SETUP) {
            assert(vm_crawl_invocation_stop(invocation, mode == LIMIT_SETUP ? CRAWL_STOP_LIMIT : CRAWL_STOP_REQUESTED));
            assert(vm_crawl_invocation_stop(invocation, CRAWL_STOP_REQUESTED));
            assert(!vm_crawl_invocation_start(invocation));
        } else {
            assert(vm_crawl_invocation_start(invocation));
            assert(!vm_crawl_invocation_start(invocation));
            for (size_t turn = 0; !vm_crawl_invocation_done(invocation); turn++) {
                assert(turn < 10000 && vm_crawl_invocation_pump(invocation, mode == EXPIRED ? 1 : 0, 2048));
                VMQueueTicket ticket;
                Value *item;
                if (vm_crawl_invocation_take(invocation, &ticket, &item)) {
                    text_is(field(item, "key"), mode == DETAIL_OK ? "detail:23" : "owned listing");
                    text_is(field(item, "text"), "Shop");
                    assert(!vm_crawl_invocation_done(invocation));
                    assert(!vm_crawl_invocation_begin_finalise(invocation));
                    if (mode == SUBMITTED_STOP) {
                        assert(vm_crawl_invocation_stop(invocation, CRAWL_STOP_REQUESTED));
                        assert(vm_crawl_invocation_pump(invocation, 1, 0));
                        assert(vm_crawl_invocation_stop_reason(invocation) == CRAWL_STOP_REQUESTED);
                        assert(vm_crawl_invocation_report(invocation).submitted == 1);
                        assert(!vm_crawl_invocation_destroy(invocation));
                        assert(!vm_crawl_invocation_begin_finalise(invocation));
                    }
                    assert(vm_crawl_invocation_resolve(invocation, ticket,
                        (mode == SUBMITTED_STOP || mode == UNKNOWN_SINK) ? CRAWL_ITEM_UNKNOWN :
                        mode == SINK_FAILURE ? CRAWL_ITEM_FAILED : CRAWL_ITEM_ACKNOWLEDGED));
                    VMCrawlStopReason before_duplicate = vm_crawl_invocation_stop_reason(invocation);
                    assert(!vm_crawl_invocation_resolve(invocation, ticket, CRAWL_ITEM_FAILED));
                    assert(vm_crawl_invocation_stop_reason(invocation) == before_duplicate);
                }
                if (!vm_crawl_invocation_done(invocation)) {
                    struct timespec pause = {0, 1000000};
                    assert(!nanosleep(&pause, NULL));
                }
            }
        }
        VMCrawlDeliveryReport report = vm_crawl_invocation_report(invocation);
        assert(!report.pending && !report.submitted);
        bool handler_success = mode == LISTING_OK || mode == DETAIL_OK ||
            mode == FINALISE_FAILURE || mode == REQUEST_FINALISE_FAILURE || mode == BOUNDARY_DIAGNOSTIC;
        if (handler_success || mode == SINK_FAILURE || mode == FETCH_FAILURE ||
            mode == HANDLER_FINALISE_FAILURE || mode == UNKNOWN_SINK) {
            assert(vm_crawl_invocation_status(invocation) == TASK_COMPLETED);
            Value *result = vm_crawl_invocation_result(invocation);
            bool success = handler_success;
            assert(result && result->kind == V_VARIANT && !strcmp(result->as.named.name, success ? "Ok" : "Error"));
            assert(report.acknowledged == (success ? 1 : 0));
            if (!success) text_is(result->as.named.values[0], mode == SINK_FAILURE ? "sink rejected item" :
                mode == UNKNOWN_SINK ? "sink outcome unknown" : "unexpected HTTP status");
        } else if (mode == NETWORK_DENIED) {
            assert(vm_crawl_invocation_status(invocation) == TASK_TRAPPED);
            assert(strstr(vm_crawl_invocation_error(invocation), "HTTP transport is unavailable"));
        } else {
            assert(vm_crawl_invocation_status(invocation) == TASK_CANCELLED);
            assert(report.unknown == (mode == SUBMITTED_STOP ? 1 : 0));
        }
        if (mode == LISTING_OK) {
            assert(vm_crawl_invocation_pump(invocation, 1, 0));
            assert(vm_crawl_invocation_stop_reason(invocation) == CRAWL_STOP_NONE);
        }
        assert(vm_crawl_invocation_begin_finalise(invocation));
        assert(!vm_crawl_invocation_begin_finalise(invocation));
        if (mode == REQUEST_FINALISE_FAILURE)
            assert(vm_crawl_invocation_stop(invocation, CRAWL_STOP_REQUESTED));
        bool sink_failure = mode == SINK_FAILURE || mode == FINALISE_FAILURE ||
            mode == REQUEST_FINALISE_FAILURE || mode == HANDLER_FINALISE_FAILURE || mode == BOUNDARY_DIAGNOSTIC;
        char diagnostic[VM_CRAWL_DIAGNOSTIC_BYTES + 1] = "sink finalisation failed";
        if (mode == BOUNDARY_DIAGNOSTIC) {
            for (size_t i = 0; i < VM_CRAWL_DIAGNOSTIC_BYTES; i += 2) {
                diagnostic[i] = (char)0xc3; diagnostic[i + 1] = (char)0xa9;
            }
            diagnostic[VM_CRAWL_DIAGNOSTIC_BYTES] = 0;
        }
        char expected_diagnostic[sizeof(diagnostic)];
        memcpy(expected_diagnostic, diagnostic, sizeof(diagnostic));
        char oversized[VM_CRAWL_DIAGNOSTIC_BYTES + 2];
        memset(oversized, 'x', sizeof(oversized) - 1); oversized[sizeof(oversized) - 1] = 0;
        VMCrawlStopReason before_finish = vm_crawl_invocation_stop_reason(invocation);
        assert(!vm_crawl_invocation_finish(invocation, oversized));
        assert(!vm_crawl_invocation_finish(invocation, ""));
        assert(!vm_crawl_invocation_finish(invocation, "\xff"));
        assert(vm_crawl_invocation_stop_reason(invocation) == before_finish);
        assert(!vm_crawl_invocation_sink_error(invocation));
        assert(vm_crawl_invocation_finish(invocation, sink_failure ? diagnostic : NULL));
        diagnostic[0] = 'X'; /* Owner retained a copy, not caller storage. */
        assert(!vm_crawl_invocation_finish(invocation, "replacement"));
        assert(!vm_crawl_invocation_stop(invocation, CRAWL_STOP_REQUESTED));
        report = vm_crawl_invocation_report(invocation);
        VMTaskStatus status = vm_crawl_invocation_status(invocation);
        Value *handler_result = vm_crawl_invocation_result(invocation);
        size_t handler_code = status == TASK_CANCELLED ? 3 : status == TASK_TRAPPED ? 2 :
            handler_result && !strcmp(handler_result->as.named.name, "Error") ? 1 : 0;
        size_t stop_code = vm_crawl_invocation_stop_reason(invocation);
        const char *trap_text = status == TASK_TRAPPED ? vm_crawl_invocation_error(invocation) : "";
        Value *handler_detail = handler_code == 1 ? retain(handler_result->as.named.values[0]) :
            value_data(V_STR, (const uint8_t *)trap_text, strlen(trap_text));
        const char *sink_detail = vm_crawl_invocation_sink_error(invocation);
        if (!sink_detail) sink_detail = "";
        assert(!strcmp(sink_detail, sink_failure ? expected_diagnostic : ""));
        Value *arguments[] = {value_size(handler_code), value_size(stop_code), value_size(report.accepted),
            value_size(report.acknowledged), value_size(report.rejected), value_size(report.failed),
            value_size(report.unknown), value_size(report.sink == CRAWL_SINK_FINISHED ? 0 : 1),
            handler_detail, value_data(V_STR, (const uint8_t *)sink_detail, strlen(sink_detail))};
        for (size_t i = 0; i < 10; i++) assert(arguments[i]);
        Value *observed = execute(vm, crawl_function(vm->program, "observe_report"), arguments);
        for (size_t i = 0; i < 10; i++) release(arguments[i]);
        assert(observed && !vm->error);
        const char *expected_handler = handler_success ? "completed" :
            mode == SINK_FAILURE || mode == FETCH_FAILURE || mode == HANDLER_FINALISE_FAILURE || mode == UNKNOWN_SINK ? "failed" : mode == NETWORK_DENIED ? "trapped" : "cancelled";
        const char *expected_detail = mode == SINK_FAILURE ? "sink rejected item" :
            (mode == FETCH_FAILURE || mode == HANDLER_FINALISE_FAILURE) ? "unexpected HTTP status" :
            mode == UNKNOWN_SINK ? "sink outcome unknown" : mode == NETWORK_DENIED ? trap_text : "";
        const char *expected_stop = mode == EXPIRED ? "deadline" : mode == LIMIT_SETUP ? "limit" :
            mode == STOP_SETUP || mode == SUBMITTED_STOP || mode == REQUEST_FINALISE_FAILURE ? "requested" :
            mode == SINK_FAILURE || mode == FINALISE_FAILURE || mode == UNKNOWN_SINK || mode == BOUNDARY_DIAGNOSTIC ? "sink" :
            mode == NETWORK_DENIED || mode == FETCH_FAILURE || mode == HANDLER_FINALISE_FAILURE ? "handler" : "none";
        char expected[VM_CRAWL_DIAGNOSTIC_BYTES + 512];
        int expected_length = snprintf(expected, sizeof(expected), "%s|%s|%s|%s|%s|%s|%zu:%zu:%zu:%zu:%zu",
            mode == LISTING_OK || mode == DETAIL_OK ? "true" : "false", expected_handler, expected_detail,
            expected_stop, sink_failure ? "failed" : "finalised", sink_detail, report.accepted,
            report.acknowledged, report.rejected, report.failed, report.unknown);
        assert(expected_length > 0 && (size_t)expected_length < sizeof(expected));
        text_is(observed, expected);
        release(observed);
        assert(vm_crawl_invocation_destroy(invocation));
        assert(http_probe_descriptors() == descriptors);
    }
    puts("crawl invocation: typed contexts, bounded admission, HTTP delivery and owned teardown passed");
}

static void crawl_source_cancellation(VM *vm, const char *base, const char *received)
{
    for (size_t grant = 0; grant < 3; grant++) {
        size_t descriptors = http_probe_descriptors();
        off_t before = http_probe_received(received);
        char address[1024];
        int n = snprintf(address, sizeof(address), "%s/slow", base);
        assert(n > 0 && (size_t)n < sizeof(address));
        Value *url = value_data(V_STR, (const uint8_t *)address, (size_t)n);
        const char *error = NULL;
        VMExecution *execution = vm_execution_create_async(vm, crawl_function(vm->program, "source_cancel"), &url, NULL, NULL, &error);
        release(url);
        assert(execution && !error);
        assert(vm_execution_enable_tcp(execution));
        if (grant) assert(vm_execution_enable_crawl(execution));
        bool received_request = false, blocked_completion = false, completed = false;
        for (size_t turn = 0; turn < 10000; turn++) {
            VMExecutionStatus status = vm_execution_advance(execution, 2048);
            if (!grant && status == VM_TRAPPED) break;
            if (grant == 2 && status == VM_COMPLETED) { completed = true; break; }
            assert(status == VM_YIELDED || status == VM_WAITING);
            if (status == VM_WAITING) vm_execution_poll_network(execution, 0);
            if (http_probe_received(received) > before) {
                received_request = true;
                if (!blocked_completion) {
                    assert(!vm_execution_complete_print(execution, NULL));
                    blocked_completion = true;
                }
                if (grant == 1) break;
            }
            struct timespec pause = {0, 1000000};
            assert(!nanosleep(&pause, NULL));
        }
        if (grant == 2) {
            assert(completed && received_request && blocked_completion && !vm->error);
            Value *result = vm_execution_result(execution);
            assert(result && !strcmp(result->as.named.name, "Ok"));
        } else if (grant) {
            assert(received_request && http_probe_descriptors() > descriptors && !vm->error);
            assert(!vm_execution_complete_print(execution, NULL));
            Value *foreign = value_unit();
            assert(!vm_execution_complete_read(execution, foreign));
            assert(!vm_execution_complete_worker(execution, VM_WORKER_SEND, foreign));
            release(foreign);
        }
        else assert(!received_request && vm->error && strstr(vm->error, "crawl service is unavailable"));
        assert(vm_execution_destroy(execution));
        vm->error = NULL;
        assert(http_probe_descriptors() == descriptors);
    }
    char address[1024];
    int length = snprintf(address, sizeof(address), "%s/slow", base);
    assert(length > 0 && (size_t)length < sizeof(address));
    Value *url = value_data(V_STR, (const uint8_t *)address, (size_t)length);
    struct timespec started, ended;
    assert(!clock_gettime(CLOCK_MONOTONIC, &started));
    clock_t cpu_started = clock();
    Value *result = execute(vm, crawl_function(vm->program, "source_cancel"), &url);
    assert(result && !vm->error && !strcmp(result->as.named.name, "Ok"));
    assert(!clock_gettime(CLOCK_MONOTONIC, &ended));
    double elapsed = (double)(ended.tv_sec - started.tv_sec) + (double)(ended.tv_nsec - started.tv_nsec) / 1e9;
    double cpu = (double)(clock() - cpu_started) / CLOCKS_PER_SEC;
    printf("crawl root idle probe: elapsed=%.3fs cpu=%.3fs\n", elapsed, cpu);
    release(result); release(url);
    puts("crawl source bridge: explicit grant, completion isolation and sink cancellation passed");
}

void worker_http_artifact(const char *path, const char *url, const char *received)
{
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long length = ftell(file);
    assert(length > 0 && length < 16777216 && !fseek(file, 0, SEEK_SET));
    uint8_t *wire = malloc((size_t)length);
    assert(wire && fread(wire, 1, (size_t)length, file) == (size_t)length && !fclose(file));
    Program loaded = {0};
    const char *error = NULL;
    assert(decode(wire, (size_t)length, &loaded, &error) && verify(&loaded, &error));
    free(wire);
    assert(loaded.verified_typed && loaded.typed_version == 10);
    size_t crawl_calls = 0;
    uint32_t nat_type = UINT32_MAX;
    for (uint32_t i = 0; vm_schema_type(loaded.schema_owner, i); i++) {
        const VMSchemaType *type = vm_schema_type(loaded.schema_owner, i);
        if (type->kind == SCHEMA_CORE && type->target == SCHEMA_NAT) nat_type = i;
    }
    assert(nat_type != UINT32_MAX);
    for (size_t f = 0; f < loaded.count; f++) for (size_t i = 0; i < loaded.functions[f].ins_count; i++) {
        Instruction *instruction = &loaded.functions[f].ins[i];
        if (instruction->op != OP_TYPED_NATIVE_AWAIT || strcmp(instruction->name, "worker_crawl_run_async")) continue;
        crawl_calls++;
        uint32_t target = instruction->target;
        instruction->target = nat_type;
        assert(!verify(&loaded, &error));
        instruction->target = target;
        uint8_t arity = instruction->arity;
        instruction->arity = 4;
        assert(!verify(&loaded, &error));
        instruction->arity = arity;
        instruction->op = OP_AWAIT_CALL;
        assert(!verify(&loaded, &error));
        instruction->op = OP_TYPED_NATIVE_AWAIT;
        assert(verify(&loaded, &error));
    }
    assert(crawl_calls);

    Function *factory = NULL;
    for (size_t i = 0; i < loaded.count; i++) {
        if (!strcmp(loaded.functions[i].name, "jobs")) {
            assert(!factory);
            factory = &loaded.functions[i];
        }
    }
    assert(factory);
    Function *item_function = NULL;
    for (size_t i = 0; i < loaded.count; i++) {
        if (!strcmp(loaded.functions[i].name, "delivery_item")) item_function = &loaded.functions[i];
    }
    assert(item_function);
    VMSchemaCall *item_contract = NULL;
    assert(vm_schema_call_create(loaded.schema_owner, (uint32_t)(item_function - loaded.functions),
        NULL, 0, &item_contract) == SCHEMA_OK);
    VMSchemaHandle *item_type = vm_schema_call_parameter(item_contract, 0);
    assert(item_type);
    VM vm = {.program = &loaded};
    char source_url[1024];
    int source_length = snprintf(source_url, sizeof(source_url), "%s/page", url);
    assert(source_length > 0 && (size_t)source_length < sizeof(source_url));
    Value *source_argument = value_data(V_STR, (const uint8_t *)source_url, (size_t)source_length);
    Value *source_checks = execute(&vm, crawl_function(&loaded, "source_run_cases"), &source_argument);
    assert(source_checks && source_checks->kind == V_BOOL && source_checks->as.boolean && !vm.error);
    release(source_checks); release(source_argument);

    enum { SUCCESS, DENIED, CANCEL, DEADLINE, HTTP_ERROR, CASES };
    for (size_t mode = 0; mode < CASES; mode++) {
        size_t descriptors = http_probe_descriptors();
        off_t before_request = http_probe_received(received);
        char address[1024];
        int size = snprintf(address, sizeof(address), "%s/%s", url,
            mode == CANCEL || mode == DEADLINE ? "slow" : mode == HTTP_ERROR ? "missing" : "page");
        assert(size > 0 && (size_t)size < sizeof(address));
        Value *input = value_data(V_STR, (const uint8_t *)address, (size_t)size);
        Value *jobs = execute(&vm, factory, &input);
        release(input);
        assert(jobs && !vm.error && jobs->kind == V_ARRAY && jobs->as.sequence.count == 2);
        VMWorkerGroup *group = vm_worker_group_create(&vm, 2, 1, &error);
        assert(group && !error);
        VMTaskId tasks[2];
        size_t count = mode == SUCCESS ? 2 : 1;
        for (size_t i = 0; i < count; i++) {
            tasks[i] = vm_worker_group_add_callable(group, jobs->as.sequence.items[i], NULL, 0,
                mode == DEADLINE ? 1 : UINT64_MAX, &error);
            assert(tasks[i].slot && !error && vm_worker_group_expect_completion(group, tasks[i]));
            assert(!vm_worker_group_enable_network(group, (VMTaskId){tasks[i].session + 1, tasks[i].slot, tasks[i].incarnation}));
            assert(!vm_worker_group_enable_network(group, (VMTaskId){tasks[i].session, tasks[i].slot, tasks[i].incarnation + 1}));
            if (mode != DENIED) assert(vm_worker_group_enable_network(group, tasks[i]));
        }
        release(jobs); /* The admitted workers now own both typed route captures. */
        assert(vm_worker_group_start(group));
        assert(!vm_worker_group_enable_network(group, tasks[0]));
        VMCrawlDelivery *delivery = vm_crawl_delivery_create(2, 65536, item_type, 128, 4096);
        assert(delivery);
        bool interrupted = false;
        for (size_t turn = 0; !vm_worker_group_done(group); turn++) {
            assert(turn < 10000 && vm_worker_group_pump(group, 0, 2048));
            if ((mode == CANCEL || mode == DEADLINE) &&
                http_probe_received(received) > before_request &&
                vm_worker_group_status(group, tasks[0]) == TASK_WAITING) {
                /* The peer has received /slow; the worker still has a pending read.
                 * Observe live worker descriptors before requesting teardown. */
                assert(http_probe_descriptors() > descriptors);
                if (mode == CANCEL) vm_worker_group_stop(group);
                else assert(vm_worker_group_pump(group, 1, 0));
                interrupted = true;
                break;
            }
            if (!vm_worker_group_done(group)) {
                struct timespec pause = {0, 1000000};
                assert(!nanosleep(&pause, NULL));
            }
        }
        assert(vm_worker_group_done(group));
        if (mode == SUCCESS || mode == HTTP_ERROR) {
            assert(!vm_worker_group_failed(group));
            for (size_t i = 0; i < count; i++) {
                Value *result = vm_worker_group_result(group, tasks[i]);
                assert(result && result->kind == V_VARIANT && result->as.named.count == 1);
                if (mode == HTTP_ERROR) {
                    assert(!strcmp(result->as.named.name, "Error"));
                    text_is(result->as.named.values[0], "unexpected HTTP status");
                } else {
                    assert(!strcmp(result->as.named.name, "Ok"));
                    Value *item = result->as.named.values[0];
                    text_is(field(item, "key"), i ? "detail:7" : "listing");
                    text_is(field(item, "text"), "Shop");
                    VMQueueTicket ticket;
                    assert(vm_crawl_delivery_admit(delivery, item, &ticket) == QUEUE_COMMITTED);
                    if (!i) crawl_delivery_contracts(item_type, item);
                }
                VMWorkerOutcome outcome;
                assert(vm_worker_group_next(group, &outcome) && outcome.reason == WORKER_EXPECTED);
            }
        } else {
            assert(!vm_worker_group_result(group, tasks[0]));
            if (mode == DENIED) {
                assert(vm_worker_group_failed(group));
                assert(vm_worker_group_error(group, tasks[0]));
                assert(strstr(vm_worker_group_error(group, tasks[0]), "HTTP transport is unavailable"));
            } else {
                assert(interrupted && vm_worker_group_status(group, tasks[0]) == TASK_CANCELLED);
            }
        }
        vm_worker_group_stop(group);
        vm_worker_group_destroy(group);
        assert(!vm.error && http_probe_descriptors() == descriptors);
        /* Snapshots outlive worker destruction; only consumer resolution counts. */
        vm_crawl_delivery_close(delivery);
        assert(vm_crawl_delivery_report(delivery).acknowledged == 0);
        VMQueueTicket ticket;
        Value *item;
        size_t delivered = 0;
        while (vm_crawl_delivery_take(delivery, &ticket, &item)) {
            text_is(field(item, "key"), delivered ? "detail:7" : "listing");
            text_is(field(item, "text"), "Shop");
            assert(!vm_crawl_delivery_begin_finalise(delivery));
            assert(vm_crawl_delivery_resolve(delivery, ticket, CRAWL_ITEM_ACKNOWLEDGED));
            delivered++;
        }
        assert(delivered == (mode == SUCCESS ? 2 : 0));
        assert(vm_crawl_delivery_report(delivery).acknowledged == delivered);
        assert(vm_crawl_delivery_begin_finalise(delivery) && vm_crawl_delivery_finish(delivery, true));
        assert(!vm_crawl_delivery_usage(delivery).bytes && !vm_crawl_delivery_usage(delivery).messages);
        vm_crawl_delivery_destroy(delivery);
    }
    /* A granted parent does not confer transport authority on a child. */
    char address[1024];
    int size = snprintf(address, sizeof(address), "%s/slow", url);
    assert(size > 0 && (size_t)size < sizeof(address));
    Value *input = value_data(V_STR, (const uint8_t *)address, (size_t)size);
    Value *jobs = execute(&vm, factory, &input);
    release(input);
    assert(jobs && !vm.error);
    VMTasks *session = vm_tasks_create(&vm, 2, 1, &error);
    assert(session && !error);
    VMTaskId parent = vm_tasks_spawn_callable(session, (VMTaskId){0}, jobs->as.sequence.items[0],
        NULL, 0, UINT64_MAX, &error);
    VMTaskId child = vm_tasks_spawn_callable(session, parent, jobs->as.sequence.items[1],
        NULL, 0, UINT64_MAX, &error);
    assert(parent.slot && child.slot && !error && vm_tasks_enable_network(session, parent));
    release(jobs);
    for (size_t turn = 0; vm_tasks_status(session, child) == TASK_READY; turn++) {
        assert(turn < 1000 && vm_tasks_pump(session, 0, 2048));
    }
    assert(vm_tasks_status(session, child) == TASK_TRAPPED);
    assert(vm_tasks_error(session, child));
    assert(strstr(vm_tasks_error(session, child), "HTTP transport is unavailable"));
    vm_tasks_destroy(session);
    crawl_emitter_contracts(&vm, url);
    crawl_invocation_contracts(&vm, url);
    crawl_source_cancellation(&vm, url, received);
    vm_schema_call_release(item_contract);
    free_program(&loaded);
    puts("typed HTTP workers: grants, captures, results, denial, cancellation and deadline passed");
}

static void crawl_registry_phantom(VM *vm)
{
    Program *p=vm->program;
    VMSchemaCall *nat=NULL,*str=NULL,*status=NULL;
    assert(vm_schema_call_create(p->schema_owner,(uint32_t)(crawl_function(p,"registry_nat_shape")-p->functions),NULL,0,&nat)==SCHEMA_OK);
    assert(vm_schema_call_create(p->schema_owner,(uint32_t)(crawl_function(p,"registry_str_shape")-p->functions),NULL,0,&str)==SCHEMA_OK);
    assert(vm_schema_call_create(p->schema_owner,(uint32_t)(crawl_function(p,"registry_status_shape")-p->functions),NULL,0,&status)==SCHEMA_OK);
    Value *limits=execute(vm,crawl_function(p,"registry_limits"),NULL);
    assert(limits && !vm->error);
    Value *created=vm_crawl_registry_call(vm,0,&limits,vm_schema_call_result(nat));
    assert(created && !strcmp(created->as.named.name,"Ok"));
    Value *registry=created->as.named.values[0],*forged=NULL;
    Value *anchor=registry->as.named.values[0];
    assert(vm_schema_record_create(vm_schema_handle_argument(vm_schema_call_result(str),0),&anchor,1,&forged)==SCHEMA_OK);
    Value *denied=vm_crawl_registry_call(vm,4,&forged,vm_schema_call_result(status));
    assert(denied && !strcmp(denied->as.named.name,"Error"));
    Value *valid=vm_crawl_registry_call(vm,4,&registry,vm_schema_call_result(status));
    assert(valid && !strcmp(valid->as.named.name,"Ok"));
    release(valid); release(denied); release(forged); release(created); release(limits);
    vm_crawl_registries_destroy(vm);
    vm_schema_call_release(nat); vm_schema_call_release(str); vm_schema_call_release(status);
}

static void crawl_capture_ownership(VM *vm)
{
    const char *names[] = {"registry_nat_shape", "capture_route_shape", "capture_admission_shape"};
    VMSchemaCall *calls[3] = {0};
    for (size_t i = 0; i < 3; i++)
        assert(vm_schema_call_create(vm->program->schema_owner,
            (uint32_t)(crawl_function(vm->program, names[i])-vm->program->functions), NULL, 0, &calls[i]) == SCHEMA_OK);
    Value *limits = execute(vm, crawl_function(vm->program, "registry_limits"), NULL);
    Value *original = value_data(V_STR, (const uint8_t *)"original", 8);
    Value *handler = execute(vm, crawl_function(vm->program, "capture_snapshot_handler"), &original);
    assert(handler && !vm->error);
    Value *created = vm_crawl_registry_call(vm, 0, &limits, vm_schema_call_result(calls[0]));
    assert(created && !strcmp(created->as.named.name, "Ok"));
    Value *registry = created->as.named.values[0];
    Value *registration[] = {registry, handler};
    Value *registered = vm_crawl_registry_call(vm, 1, registration, vm_schema_call_result(calls[1]));
    assert(registered && !strcmp(registered->as.named.name, "Ok"));
    memcpy(original->as.bytes.data, "changed!", 8);
    Value *identity = value_data(V_STR, (const uint8_t *)"identity", 8), *unit = value_unit();
    Value *submission[] = {registered->as.named.values[0], identity, identity, identity, unit};
    Value *admitted = vm_crawl_registry_call(vm, 2, submission, vm_schema_call_result(calls[2]));
    assert(admitted && !strcmp(admitted->as.named.name, "Ok"));
    const char *error = NULL;
    VMCrawlRegistry *owner = vm_crawl_registry_claim(vm, registry, 1, &error);
    Value *owned = NULL, *context = NULL;
    assert(owner && vm_crawl_registry_take(owner, &owned, &context));
    assert(owned != handler && owned->as.named.count == 1);
    text_is(owned->as.named.values[0], "original");
    VMCrawlInvocationLimits page = {8192, 8192, 128, 4096, UINT64_MAX, false};
    VMCrawlInvocation *invocation = vm_crawl_invocation_create_callable(vm, owned, context, page, &error);
    assert(invocation && !error);
    vm_crawl_registry_commit(owner);
    vm_crawl_registry_close(owner);
    release(owned); release(context); release(handler); release(original);
    release(admitted); release(registered); release(created); release(identity); release(unit); release(limits);
    vm_crawl_registries_destroy(vm);
    for (size_t i = 0; i < 3; i++) vm_schema_call_release(calls[i]);
    /* The page frame is now the only owner of the capture and its reservation. */
    assert(vm_crawl_invocation_start(invocation));
    size_t delivered = 0;
    for (size_t turn = 0; !vm_crawl_invocation_done(invocation); turn++) {
        assert(turn < 10000 && vm_crawl_invocation_pump(invocation, 0, 2048));
        VMQueueTicket ticket;
        Value *item;
        if (vm_crawl_invocation_take(invocation, &ticket, &item)) {
            size_t number = 0;
            assert(value_index(item, &number) && number == 7);
            delivered++;
            assert(vm_crawl_invocation_resolve(invocation, ticket, CRAWL_ITEM_ACKNOWLEDGED));
        }
    }
    Value *result = vm_crawl_invocation_result(invocation);
    assert(delivered == 1 && result && !strcmp(result->as.named.name, "Ok"));
    assert(vm_crawl_invocation_begin_finalise(invocation));
    assert(vm_crawl_invocation_finish(invocation, NULL));
    assert(vm_crawl_invocation_destroy(invocation));
}

void crawl_batch_artifact(const char *path, const char *base, const char *received)
{
    FILE *file = fopen(path, "rb");
    assert(file && !fseek(file, 0, SEEK_END));
    long length = ftell(file);
    assert(length > 0 && length < 16777216 && !fseek(file, 0, SEEK_SET));
    uint8_t *wire = malloc((size_t)length);
    assert(wire && fread(wire, 1, (size_t)length, file) == (size_t)length && !fclose(file));
    Program loaded = {0};
    const char *error = NULL;
    assert(decode(wire, (size_t)length, &loaded, &error) && verify(&loaded, &error));
    free(wire);
    size_t calls = 0, pacing_calls = 0;
    uint32_t nat = UINT32_MAX;
    for (uint32_t i = 0; vm_schema_type(loaded.schema_owner, i); i++) {
        const VMSchemaType *type = vm_schema_type(loaded.schema_owner, i);
        if (type->kind == SCHEMA_CORE && type->target == SCHEMA_NAT) nat = i;
    }
    assert(nat != UINT32_MAX);
    for (size_t f = 0; f < loaded.count; f++) for (size_t i = 0; i < loaded.functions[f].ins_count; i++) {
        Instruction *instruction = &loaded.functions[f].ins[i];
        bool pacing = instruction->op == OP_TYPED_HOST_CALL && (!strcmp(instruction->name,"crawl_pace_async") || !strcmp(instruction->name,"crawl_pace_until_async"));
        if (!pacing && (instruction->op != OP_TYPED_NATIVE_AWAIT || (strcmp(instruction->name, "worker_crawl_batch_async") && strcmp(instruction->name, "worker_crawl_schedule_async") && typed_crawl_registry_operation(instruction->name)<0))) continue;
        Opcode original_op = instruction->op;
        if(pacing) {
            pacing_calls++;
            uint32_t input = instruction->type_arguments[0];
            instruction->type_arguments[0] = nat;
            assert(!verify(&loaded,&error));
            instruction->type_arguments[0] = input;
            if(!strcmp(instruction->name,"crawl_pace_until_async")) {
                input=instruction->type_arguments[2];
                instruction->type_arguments[2]=nat;
                assert(!verify(&loaded,&error));
                instruction->type_arguments[2]=input;
            }

        }
        calls++;
        uint32_t target = instruction->target;
        instruction->target = nat;
        assert(!verify(&loaded, &error));
        instruction->target = target;
        uint8_t arity = instruction->arity;
        instruction->arity = arity+1;
        assert(!verify(&loaded, &error));
        instruction->arity = arity;
        instruction->op = OP_AWAIT_CALL;
        assert(!verify(&loaded, &error));
        instruction->op = original_op;
        assert(verify(&loaded, &error));
    }
    assert(calls && pacing_calls);
    VM vm = {.program = &loaded};
    crawl_registry_phantom(&vm);
    crawl_capture_ownership(&vm);
    size_t baseline = http_probe_descriptors();
    Value *check_url = value_data(V_STR, (const uint8_t *)base, strlen(base));
    Value *checked = execute(&vm, crawl_function(&loaded, "checks"), &check_url);
    if (!checked || vm.error || strcmp(checked->as.named.name, "Ok")) {
        Buffer detail = {0};
        fprintf(stderr, "crawl-batch checks failed: VM=%s; result=",
                vm.error ? vm.error : "no VM error");
        if (checked && render(&detail, checked, false))
            fwrite(detail.data, 1, detail.length, stderr);
        else
            fputs(checked ? "<unrenderable>" : "<missing>", stderr);
        fputc('\n', stderr);
        free(detail.data);
    }
    assert(checked && !vm.error && !strcmp(checked->as.named.name, "Ok"));
    release(checked); release(check_url);
    assert(http_probe_descriptors() == baseline);
    for (size_t rolling = 0; rolling < 6; rolling++) for (size_t grant = 0; grant < 3; grant++) {
        size_t descriptors = http_probe_descriptors();
        off_t before = http_probe_received(received);
        Value *url = value_data(V_STR, (const uint8_t *)base, strlen(base));
        VMExecution *execution = vm_execution_create_async(&vm,
            crawl_function(&loaded, rolling == 5 ? "routes_sink_cancel_probe" : rolling == 4 ? "routes_cancel_probe" : rolling == 3 ? "sink_cancel_probe" : rolling == 2 ? "provider_cancel_probe" : rolling == 1 ? "schedule_cancel_probe" : "cancel_probe"), &url, NULL, NULL, &error);
        release(url);
        assert(execution && !error && vm_execution_enable_tcp(execution));
        if (grant) assert(vm_execution_enable_crawl(execution));
        bool both = false, completed = false;
        for (size_t turn = 0; turn < 10000; turn++) {
            VMExecutionStatus status = vm_execution_advance(execution, 2048);
            if (!grant && status == VM_TRAPPED) break;
            if (grant == 2 && status == VM_COMPLETED) { completed = true; break; }
            assert(status == VM_YIELDED || status == VM_WAITING);
            if (status == VM_WAITING) vm_execution_poll_network(execution, 0);
            if (http_probe_received(received) - before >= (off_t)((rolling == 2 || rolling == 3 || rolling == 5 ? 1 : 2) * strlen("slow-request\n"))) {
                both = true;
                assert(!vm_execution_complete_print(execution, NULL));
                if (grant == 1) break;
            }
            struct timespec pause = {0, 1000000};
            assert(!nanosleep(&pause, NULL));
        }
        if (grant == 2) {
            assert(completed && both && !vm.error);
            Value *result = vm_execution_result(execution);
            assert(result && !strcmp(result->as.named.name, "Ok"));
            assert(result->as.named.values[0]->kind == V_ARRAY && result->as.named.values[0]->as.sequence.count == (rolling >= 4 ? 3u : rolling == 3 ? 1u : rolling == 2 ? 0u : 2u));
        } else if (grant) {
            assert(both && http_probe_descriptors() > descriptors && !vm.error);
            Value *foreign = value_unit();
            assert(!vm_execution_complete_read(execution, foreign));
            assert(!vm_execution_complete_worker(execution, VM_WORKER_SEND, foreign));
            release(foreign);
        } else assert(!both && vm.error && strstr(vm.error, "crawl service is unavailable"));
        assert(vm_execution_destroy(execution));
        vm.error = NULL;
        assert(http_probe_descriptors() == descriptors);
    }
    Value *address = value_data(V_STR, (const uint8_t *)base, strlen(base));
    struct timespec started, ended;
    assert(!clock_gettime(CLOCK_MONOTONIC, &started));
    clock_t cpu_started = clock();
    Value *result = execute(&vm, crawl_function(&loaded, "schedule_cancel_probe"), &address);
    assert(result && !vm.error && !strcmp(result->as.named.name, "Ok"));
    assert(!clock_gettime(CLOCK_MONOTONIC, &ended));
    double elapsed = (double)(ended.tv_sec - started.tv_sec) + (double)(ended.tv_nsec - started.tv_nsec) / 1e9;
    double cpu = (double)(clock() - cpu_started) / CLOCKS_PER_SEC;
    printf("rolling crawl idle probe: pages=2 elapsed=%.3fs cpu=%.3fs\n", elapsed, cpu);
    release(result); release(address);
    free_program(&loaded);
    puts("concurrent crawl native: verifier, grants, two-request cancellation and descriptor balance passed");
}

#include "crawl_invocation.h"
#include "snapshot.h"
#include "typed_native.h"
#include "utf8.h"
#include <string.h>
#include <stdlib.h>

struct VMCrawlInvocation {
    VMWorkerGroup *group;
    VMCrawlEmitter *output;
    VMSnapshotBudget *contexts;
    VMTaskId task;
    uint64_t deadline;
    VMCrawlStopReason stop;
    char sink_error[VM_CRAWL_DIAGNOSTIC_BYTES + 1];
};

static VMCrawlInvocation *create(const VM *vm, Function *handler, Value *callable,
    const Value *context, VMCrawlInvocationLimits limits, const char **error)
{
    if (!error) return NULL;
    *error = "invalid crawl invocation";
    if (!vm || !vm->program || !vm->program->verified_typed || !program_typed_version(vm->program->typed_version) ||
        !handler || !context) return NULL;
    Program *program = vm->program;
    size_t index = 0;
    while (index < program->count && &program->functions[index] != handler) index++;
    size_t captures = callable ? callable->as.named.count : 0;
    if (index == program->count || index > UINT32_MAX || !handler->is_async || handler->param_count != captures + 2)
        return NULL;
    VMSchemaCall *call = callable ? callable->as.named.schema_call : NULL;
    if (call) {
        if (!vm_schema_call_retain(call)) return NULL;
        for (size_t i = 0; i < captures; i++) {
            if (!vm_schema_snapshot_eligible(vm_schema_call_parameter(call, i))) {
                vm_schema_call_release(call);
                return NULL;
            }
        }
    } else if (captures || vm_schema_call_create(program->schema_owner, (uint32_t)index, NULL, 0, &call) != SCHEMA_OK)
        return NULL;
    VMSchemaHandle *endpoint = vm_schema_call_parameter(call, captures + 1);
    if (vm_schema_handle_kind(endpoint) != SCHEMA_ENDPOINT || vm_schema_handle_arity(endpoint) != 1 ||
        !typed_worker_result_contract(vm_schema_call_result(call), endpoint, true)) {
        vm_schema_call_release(call);
        return NULL;
    }
    VMCrawlInvocation *invocation = calloc(1, sizeof(*invocation));
    Value *snapshot = NULL, *output = NULL;
    if (!invocation) { vm_schema_call_release(call); *error = "crawl allocation failed"; return NULL; }
    invocation->deadline = limits.deadline;
    invocation->contexts = vm_snapshot_budget_create(limits.context_bytes, limits.max_nodes, limits.max_work);
    if (!invocation->contexts) { *error = "crawl context budget unavailable"; goto fail; }
    VMSnapshotStatus copied = vm_snapshot_create(invocation->contexts,
        vm_schema_call_parameter(call, captures), context, &snapshot);
    if (copied != SNAPSHOT_OK) {
        *error = copied == SNAPSHOT_INVALID ? "invalid crawl context" :
            copied == SNAPSHOT_NO_MEMORY ? "crawl context allocation failed" : "crawl context limit";
        goto fail;
    }
    vm_snapshot_budget_close(invocation->contexts);
    invocation->group = vm_worker_group_create(vm, 1, 1, error);
    if (!invocation->group) goto fail;
    invocation->output = vm_crawl_emitter_create(invocation->group, endpoint,
        limits.item_bytes, limits.max_nodes, limits.max_work);
    if (!invocation->output) { *error = "crawl output setup failed"; goto fail; }
    output = vm_crawl_emitter_prepare(invocation->output);
    if (!output) { *error = "crawl output capability unavailable"; goto fail; }
    Value *arguments[] = {snapshot, output};
    invocation->task = callable
        ? vm_worker_group_add_callable(invocation->group, callable, arguments, 2, limits.deadline, error)
        : vm_worker_group_add(invocation->group, handler, arguments, limits.deadline, error);
    if (!invocation->task.slot) goto fail;
    if (!vm_crawl_emitter_bind(invocation->output, output, invocation->task) ||
        !vm_worker_group_expect_completion(invocation->group, invocation->task) ||
        (limits.network && !vm_worker_group_enable_network(invocation->group, invocation->task))) {
        *error = "crawl worker setup failed";
        goto fail;
    }
    release(snapshot);
    release(output);
    vm_schema_call_release(call);
    *error = NULL;
    return invocation;
fail:
    /* No worker has run, so there can be no submitted external effect. */
    if (invocation->group) vm_worker_group_stop(invocation->group);
    if (invocation->output) {
        vm_crawl_emitter_begin_finalise(invocation->output);
        vm_crawl_emitter_finish(invocation->output, false);
        vm_crawl_emitter_destroy(invocation->output);
    }
    vm_worker_group_destroy(invocation->group);
    release(snapshot);
    release(output);
    vm_snapshot_budget_release(invocation->contexts);
    vm_schema_call_release(call);
    free(invocation);
    return NULL;
}

VMCrawlInvocation *vm_crawl_invocation_create(const VM *vm, Function *handler,
    const Value *context, VMCrawlInvocationLimits limits, const char **error)
{
    return create(vm, handler, NULL, context, limits, error);
}

VMCrawlInvocation *vm_crawl_invocation_create_callable(const VM *vm, Value *callable,
    const Value *context, VMCrawlInvocationLimits limits, const char **error)
{
    VMCallable resolved = vm_resolve_callable(vm, callable, 2);
    return create(vm, resolved.function, resolved.closure, context, limits, error);
}

bool vm_crawl_invocation_start(VMCrawlInvocation *invocation)
{
    return invocation && vm_worker_group_start(invocation->group);
}
bool vm_crawl_invocation_pump(VMCrawlInvocation *invocation, uint64_t now, size_t budget)
{
    if (!invocation || !vm_worker_group_pump(invocation->group, now, budget)) return false;
    vm_crawl_emitter_poll(invocation->output);
    VMTaskStatus status = vm_crawl_invocation_status(invocation);
    if (invocation->stop == CRAWL_STOP_NONE) {
        Value *result = vm_crawl_invocation_result(invocation);
        if (status == TASK_CANCELLED && invocation->deadline != UINT64_MAX && now >= invocation->deadline)
            invocation->stop = CRAWL_STOP_DEADLINE;
        else if (status == TASK_TRAPPED || status == TASK_EXITED ||
                 (status == TASK_COMPLETED && result && !strcmp(result->as.named.name, "Error")))
            invocation->stop = CRAWL_STOP_HANDLER;
    }
    return true;
}
bool vm_crawl_invocation_done(const VMCrawlInvocation *invocation)
{
    return invocation && vm_worker_group_done(invocation->group);
}
VMTaskStatus vm_crawl_invocation_status(const VMCrawlInvocation *invocation)
{
    return invocation ? vm_worker_group_status(invocation->group, invocation->task) : TASK_INVALID;
}
Value *vm_crawl_invocation_result(const VMCrawlInvocation *invocation)
{
    return invocation ? vm_worker_group_result(invocation->group, invocation->task) : NULL;
}
const char *vm_crawl_invocation_error(const VMCrawlInvocation *invocation)
{
    return invocation ? vm_worker_group_error(invocation->group, invocation->task) : NULL;
}
bool vm_crawl_invocation_take(VMCrawlInvocation *invocation, VMQueueTicket *ticket, Value **item)
{
    return invocation && vm_crawl_emitter_take(invocation->output, ticket, item);
}
bool vm_crawl_invocation_resolve(VMCrawlInvocation *invocation, VMQueueTicket ticket, VMCrawlItemOutcome outcome)
{
    if (!invocation || !vm_crawl_emitter_resolve(invocation->output, ticket, outcome)) return false;
    if (outcome != CRAWL_ITEM_ACKNOWLEDGED && invocation->stop == CRAWL_STOP_NONE)
        invocation->stop = CRAWL_STOP_SINK;
    return true;
}
bool vm_crawl_invocation_stop(VMCrawlInvocation *invocation, VMCrawlStopReason reason)
{
    if (!invocation || (reason != CRAWL_STOP_REQUESTED && reason != CRAWL_STOP_LIMIT)) return false;
    VMCrawlSinkState sink = vm_crawl_invocation_report(invocation).sink;
    if (sink == CRAWL_SINK_FINISHED || sink == CRAWL_SINK_FAILED) return false;
    if (invocation->stop == CRAWL_STOP_NONE) invocation->stop = reason;
    vm_worker_group_stop(invocation->group);
    vm_crawl_emitter_poll(invocation->output);
    return true;
}
bool vm_crawl_invocation_begin_finalise(VMCrawlInvocation *invocation)
{
    return invocation && vm_crawl_emitter_begin_finalise(invocation->output);
}
bool vm_crawl_invocation_finish(VMCrawlInvocation *invocation, const char *error)
{
    if (!invocation) return false;
    size_t length = 0;
    if (error) {
        while (length <= VM_CRAWL_DIAGNOSTIC_BYTES && error[length]) length++;
        if (!length || length > VM_CRAWL_DIAGNOSTIC_BYTES || !utf8((const uint8_t *)error, length)) return false;
    }
    if (!vm_crawl_emitter_finish(invocation->output, !error)) return false;
    if (error) {
        memcpy(invocation->sink_error, error, length + 1);
        if (invocation->stop == CRAWL_STOP_NONE) invocation->stop = CRAWL_STOP_SINK;
    }
    return true;
}
VMCrawlStopReason vm_crawl_invocation_stop_reason(const VMCrawlInvocation *invocation)
{
    return invocation ? invocation->stop : CRAWL_STOP_NONE;
}
const char *vm_crawl_invocation_sink_error(const VMCrawlInvocation *invocation)
{
    return invocation && invocation->sink_error[0] ? invocation->sink_error : NULL;
}
VMCrawlDeliveryReport vm_crawl_invocation_report(const VMCrawlInvocation *invocation)
{
    return vm_crawl_emitter_report(invocation ? invocation->output : NULL);
}
size_t vm_crawl_invocation_context_bytes(const VMCrawlInvocation *invocation)
{
    return vm_snapshot_budget_used(invocation ? invocation->contexts : NULL);
}
size_t vm_crawl_invocation_context_workspace(const VMCrawlInvocation *invocation)
{
    return vm_snapshot_budget_workspace(invocation ? invocation->contexts : NULL);
}
bool vm_crawl_invocation_destroy(VMCrawlInvocation *invocation)
{
    if (!invocation) return true;
    if (!vm_crawl_emitter_destroy(invocation->output)) return false;
    vm_worker_group_destroy(invocation->group);
    vm_snapshot_budget_release(invocation->contexts);
    free(invocation);
    return true;
}

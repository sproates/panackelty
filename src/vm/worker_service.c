#include "worker_service.h"

#include <stdlib.h>
#include <string.h>

typedef struct {
    uint64_t generation;
    VMTaskId task;
    size_t group;
    uint8_t *grants;
} Invocation;

typedef struct {
    VMOperationId operation;
    VMWorkerOperation kind;
    Value *rejection; /* Borrows one of the service's preallocated errors. */
} SourceWait;

static uint64_t last_service;
static bool source_admit(void *, VMOperationId, VMWorkerOperation, Value *, Value *);

struct VMWorkerService {
    VMWorkerWaits **waits;
    VMWorkerQueue **queues;
    VMWorkerGroup **groups;
    Invocation *invocations;
    uint8_t *grants;
    uint64_t identity, generation;
    size_t invocation_capacity;
    size_t group_count, queue_count, outstanding;
    SourceWait *source_waits;
    bool *source_groups;
    size_t *completion_next;
    size_t source_capacity;
    Value *rejections[3];
};

VMWorkerService *vm_worker_service_create(VMWorkerGroup *const *groups, size_t group_count,
                                          size_t capacity, const VMWorkerQueueLimits *limits,
                                          size_t queue_count)
{
    return vm_worker_service_create_configured(groups, group_count, capacity, limits, NULL, queue_count);
}

VMWorkerService *vm_worker_service_create_configured(VMWorkerGroup *const *groups, size_t group_count,
    size_t capacity, const VMWorkerQueueLimits *limits, const VMWorkerQueueSchema *schemas,
    size_t queue_count)
{
    if (!groups || !limits || !group_count || !queue_count || !capacity ||
        group_count > SIZE_MAX / sizeof(VMWorkerWaits *) ||
        queue_count > SIZE_MAX / sizeof(VMWorkerQueue *) || capacity > SIZE_MAX / group_count ||
        capacity * group_count > SIZE_MAX / sizeof(Invocation) ||
        capacity * group_count > SIZE_MAX / queue_count || last_service == UINT64_MAX) {
        return NULL;
    }
    for (size_t i = 0; i < group_count; i++) {
        if (!groups[i]) {
            return NULL;
        }
        for (size_t j = 0; j < i; j++) {
            if (groups[i] == groups[j]) {
                return NULL;
            }
        }
    }
    VMWorkerService *service = calloc(1, sizeof(*service));
    if (!service) {
        return NULL;
    }
    service->waits = calloc(group_count, sizeof(*service->waits));
    service->queues = calloc(queue_count, sizeof(*service->queues));
    service->groups = calloc(group_count, sizeof(*service->groups));
    service->invocation_capacity = capacity * group_count;
    service->invocations = calloc(service->invocation_capacity, sizeof(*service->invocations));
    service->grants = calloc(service->invocation_capacity, queue_count);
    if (!service->waits || !service->queues || !service->groups || !service->invocations ||
        !service->grants) {
        goto fail;
    }
    for (size_t i = 0; i < group_count; i++) {
        service->waits[i] = vm_worker_waits_create(groups[i], capacity);
        if (!service->waits[i]) {
            goto fail;
        }
        service->group_count++;
        service->groups[i] = groups[i];
    }
    for (size_t i = 0; i < queue_count; i++) {
        const VMWorkerQueueLimits *limit = &limits[i];
        const VMWorkerQueueSchema *schema = schemas ? &schemas[i] : NULL;
        if (schema && !schema->type && (schema->max_nodes || schema->max_work)) goto fail;
        service->queues[i] = schema && schema->type
            ? vm_worker_queue_create_typed(limit->messages, limit->buffered, limit->receivers,
                limit->bytes, schema->type, schema->max_nodes, schema->max_work)
            : vm_worker_queue_create(limit->messages, limit->buffered, limit->receivers, limit->bytes);
        if (!service->queues[i]) {
            goto fail;
        }
        service->queue_count++;
    }
    for (size_t i = 0; i < service->invocation_capacity; i++) {
        service->invocations[i].grants = service->grants + i * queue_count;
    }
    for (size_t i = 0; i < group_count; i++) {
        size_t workers = vm_worker_group_capacity(groups[i]);
        if (workers > SIZE_MAX - service->source_capacity) {
            goto fail;
        }
        service->source_capacity += workers;
    }
    if (service->source_capacity > SIZE_MAX / sizeof(SourceWait)) {
        goto fail;
    }
    service->source_waits = calloc(service->source_capacity, sizeof(SourceWait));
    if (!service->source_waits) {
        goto fail;
    }
    service->completion_next = calloc(group_count, sizeof(size_t));
    if (!service->completion_next) {
        goto fail;
    }
    service->source_groups = calloc(group_count, sizeof(bool));
    if (!service->source_groups) {
        goto fail;
    }
    const char *errors[] = {"worker endpoint is inactive or belongs to another worker",
                            "worker endpoint permission revoked", "worker queue resource limit"};
    for (size_t i = 0; i < 3; i++) {
        Value *payload = value_data(V_STR, (const uint8_t *)errors[i], strlen(errors[i]));
        if (!payload) {
            goto fail;
        }
        service->rejections[i] = named_value(V_VARIANT, "Error", NULL, &payload, 1);
        release(payload);
        if (!service->rejections[i]) {
            goto fail;
        }
    }
    service->identity = ++last_service;
    return service;
fail:
    vm_worker_service_destroy(service);
    return NULL;
}

static bool same_task(VMTaskId left, VMTaskId right)
{
    return left.session == right.session && left.slot == right.slot;
}

static Invocation *task_invocation(VMWorkerService *service, VMTaskId task)
{
    for (size_t i = 0; i < service->invocation_capacity; i++) {
        Invocation *invocation = &service->invocations[i];
        if (invocation->generation && same_task(invocation->task, task)) {
            return invocation;
        }
    }
    return NULL;
}

static void expire(VMWorkerService *service, Invocation *invocation)
{
    for (size_t queue = 0; queue < service->queue_count; queue++) {
        vm_worker_waits_revoke(service->waits[invocation->group], invocation->task,
                               service->queues[queue], true, true);
        invocation->grants[queue] = 0;
    }
    invocation->generation = 0;
}

void vm_worker_service_poll(VMWorkerService *service)
{
    if (!service) {
        return;
    }
    for (size_t i = 0; i < service->invocation_capacity; i++) {
        Invocation *invocation = &service->invocations[i];
        if (!invocation->generation || !invocation->task.slot) {
            continue;
        }
        VMTaskStatus status =
            vm_worker_group_status(service->groups[invocation->group], invocation->task);
        if (status == TASK_INVALID || status >= TASK_COMPLETED) {
            expire(service, invocation);
        }
    }
    /* Queue matching reaches a fixed point on each operation. Cancelling pending
     * waits here cannot free a buffered slot or commit another pending waiter. */
    for (size_t i = 0; i < service->group_count; i++) {
        vm_worker_waits_reconcile(service->waits[i]);
    }
    /* Arbitrate every ready transfer and rejection in the same task order.
     * Other service entry points also poll, so none may bypass this cursor. */
    size_t index = 0;
    if (service->completion_next) {
        for (size_t group = 0; group < service->group_count; group++) {
            VMWorkerGroup *workers = service->groups[group];
            size_t capacity = vm_worker_group_capacity(workers);
            size_t start = service->completion_next[group];
            for (size_t offset = 0; offset < capacity; offset++) {
                size_t i = offset < capacity - start ? start + offset : offset - (capacity - start);
                VMTaskId task = vm_worker_group_at(workers, i);
                bool queued = vm_worker_waits_complete_task(service->waits[group], task);
                SourceWait *wait = &service->source_waits[index + i];
                if (!queued && wait->rejection) {
                    queued = vm_worker_group_complete_worker(workers, wait->operation, wait->kind,
                                                             wait->rejection);
                }
                if (queued) {
                    service->completion_next[group] = i + 1 == capacity ? 0 : i + 1;
                }
            }
            index += capacity;
        }
    }
}

static bool valid_queue(const VMWorkerService *service, size_t queue)
{
    return service && queue < service->queue_count;
}

static bool submit_send(VMWorkerService *service, size_t group, size_t queue,
                        VMOperationId operation, const uint8_t *bytes, size_t length)
{
    if (!valid_queue(service, queue) || group >= service->group_count) {
        return false;
    }
    vm_worker_service_poll(service);
    if (!vm_worker_waits_send(service->waits[group], operation, service->queues[queue], bytes,
                              length)) {
        return false;
    }
    service->outstanding++;
    return true;
}

static bool submit_receive(VMWorkerService *service, size_t group, size_t queue,
                           VMOperationId operation)
{
    if (!valid_queue(service, queue) || group >= service->group_count) {
        return false;
    }
    vm_worker_service_poll(service);
    if (!vm_worker_waits_receive_read(service->waits[group], operation, service->queues[queue])) {
        return false;
    }
    service->outstanding++;
    return true;
}

bool vm_worker_service_next(VMWorkerService *service, VMServiceOutcome *outcome)
{
    if (!service || !outcome) {
        return false;
    }
    vm_worker_service_poll(service);
    for (size_t i = 0; i < service->group_count; i++) {
        VMWorkerWaitOutcome found;
        if (!vm_worker_waits_next(service->waits[i], &found)) {
            continue;
        }
        size_t queue = 0;
        while (queue < service->queue_count && service->queues[queue] != found.queue) {
            queue++;
        }
        *outcome = (VMServiceOutcome){.group = i,
                                      .queue = queue,
                                      .operation = found.operation,
                                      .status = found.status,
                                      .message = found.message,
                                      .receive = found.receive,
                                      .wake_enqueued = found.wake_enqueued};
        service->outstanding--;
        return true;
    }
    return false;
}

bool vm_worker_service_close(VMWorkerService *service, size_t queue)
{
    if (!valid_queue(service, queue)) {
        return false;
    }
    vm_worker_service_poll(service);
    vm_worker_queue_close(service->queues[queue]);
    return true;
}

bool vm_worker_service_abort(VMWorkerService *service, size_t queue)
{
    if (!valid_queue(service, queue)) {
        return false;
    }
    vm_worker_service_poll(service);
    vm_worker_queue_abort(service->queues[queue]);
    return true;
}

bool vm_worker_service_discarded(VMWorkerService *service, size_t queue, VMQueueTicket *message)
{
    if (!valid_queue(service, queue)) {
        return false;
    }
    vm_worker_service_poll(service);
    return vm_worker_queue_discarded(service->queues[queue], message);
}

bool vm_worker_service_data(const VMWorkerService *service, size_t queue, VMQueueTicket message,
                            const uint8_t **bytes, size_t *length)
{
    return valid_queue(service, queue) &&
           vm_worker_queue_data(service->queues[queue], message, bytes, length);
}

bool vm_worker_service_release(VMWorkerService *service, size_t queue, VMQueueTicket message)
{
    if (!valid_queue(service, queue)) {
        return false;
    }
    vm_worker_service_poll(service);
    return vm_worker_queue_release(service->queues[queue], message);
}

VMQueueUsage vm_worker_service_usage(const VMWorkerService *service, size_t queue)
{
    return valid_queue(service, queue) ? vm_worker_queue_usage(service->queues[queue])
                                       : (VMQueueUsage){0};
}

bool vm_worker_service_destroy(VMWorkerService *service)
{
    if (!service) {
        return true;
    }
    if (service->outstanding) {
        return false;
    }
    if (service->source_groups) {
        for (size_t group = 0; group < service->group_count; group++) {
            if (!service->source_groups[group]) {
                continue;
            }
            VMWorkerGroup *workers = service->groups[group];
            for (size_t i = 0; i < vm_worker_group_capacity(workers); i++) {
                VMOperationId operation;
                Value *endpoint, *input;
                /* Includes requests not yet observed by source_poll and queued wakes. */
                if (vm_worker_group_request(workers, vm_worker_group_at(workers, i), &operation,
                                            &endpoint, &input)) {
                    return false;
                }
            }
        }
    }
    if (service->invocations) {
        for (size_t i = 0; i < service->invocation_capacity; i++) {
            if (service->invocations[i].generation) {
                return false;
            }
        }
    }
    for (size_t i = 0; i < service->queue_count; i++) {
        VMQueueUsage usage = vm_worker_queue_usage(service->queues[i]);
        if (usage.messages || usage.receivers) {
            return false;
        }
    }
    for (size_t i = 0; i < service->group_count; i++) {
        vm_worker_group_source_owner(service->groups[i], service->identity, false);
        vm_worker_waits_destroy(service->waits[i]);
    }
    for (size_t i = 0; i < service->queue_count; i++) {
        vm_worker_queue_destroy(service->queues[i]);
    }
    free(service->waits);
    free(service->queues);
    free(service->groups);
    free(service->invocations);
    free(service->grants);
    free(service->source_waits);
    free(service->source_groups);
    free(service->completion_next);
    for (size_t i = 0; i < 3; i++) {
        release(service->rejections[i]);
    }
    free(service);
    return true;
}

static Invocation *lookup_invocation(VMWorkerService *service, VMServiceInvocation token)
{
    if (!service || token.service != service->identity || !token.generation) {
        return NULL;
    }
    for (size_t i = 0; i < service->invocation_capacity; i++) {
        if (service->invocations[i].generation == token.generation) {
            return &service->invocations[i];
        }
    }
    return NULL;
}

bool vm_worker_service_begin(VMWorkerService *service, size_t group, VMOperationId current,
                             const uint8_t *grants, size_t count, VMServiceInvocation *out)
{
    if (out) {
        *out = (VMServiceInvocation){0};
    }
    if (!service || !out || !grants || count != service->queue_count ||
        group >= service->group_count || service->generation == UINT64_MAX) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        if (grants[i] & ~(VM_SERVICE_SEND | VM_SERVICE_RECEIVE)) {
            return false;
        }
    }
    vm_worker_service_poll(service);
    VMTaskWait state = vm_worker_group_wait(service->groups[group], current);
    if ((state != TASK_WAIT_VOID && state != TASK_WAIT_READ) ||
        task_invocation(service, current.task) ||
        vm_worker_waits_has_task(service->waits[group], current.task)) {
        return false;
    }
    for (size_t i = 0; i < service->invocation_capacity; i++) {
        Invocation *invocation = &service->invocations[i];
        if (invocation->generation) {
            continue;
        }
        invocation->generation = ++service->generation;
        invocation->task = current.task;
        invocation->group = group;
        memcpy(invocation->grants, grants, count);
        *out = (VMServiceInvocation){service->identity, invocation->generation};
        return true;
    }
    return false;
}

bool vm_worker_service_restrict(VMWorkerService *service, VMServiceInvocation token, size_t queue,
                                uint8_t grants)
{
    if (!valid_queue(service, queue)) {
        return false;
    }
    vm_worker_service_poll(service);
    Invocation *invocation = lookup_invocation(service, token);
    if (!invocation || (grants & ~invocation->grants[queue])) {
        return false;
    }
    uint8_t removed = invocation->grants[queue] & ~grants;
    invocation->grants[queue] = grants;
    vm_worker_waits_revoke(service->waits[invocation->group], invocation->task,
                           service->queues[queue], (removed & VM_SERVICE_SEND) != 0,
                           (removed & VM_SERVICE_RECEIVE) != 0);
    return true;
}

bool vm_worker_service_end(VMWorkerService *service, VMServiceInvocation token)
{
    vm_worker_service_poll(service);
    Invocation *invocation = lookup_invocation(service, token);
    if (!invocation) {
        return false;
    }
    expire(service, invocation);
    return true;
}

bool vm_worker_service_invoke_send(VMWorkerService *service, VMServiceInvocation token,
                                   VMOperationId caller, size_t queue, const uint8_t *bytes,
                                   size_t length)
{
    if (!valid_queue(service, queue)) {
        return false;
    }
    vm_worker_service_poll(service);
    Invocation *invocation = lookup_invocation(service, token);
    if (!invocation || !same_task(caller.task, invocation->task) ||
        !(invocation->grants[queue] & VM_SERVICE_SEND)) {
        return false;
    }
    return submit_send(service, invocation->group, queue, caller, bytes, length);
}

bool vm_worker_service_invoke_receive(VMWorkerService *service, VMServiceInvocation token,
                                      VMOperationId caller, size_t queue)
{
    if (!valid_queue(service, queue)) {
        return false;
    }
    vm_worker_service_poll(service);
    Invocation *invocation = lookup_invocation(service, token);
    if (!invocation || !same_task(caller.task, invocation->task) ||
        !(invocation->grants[queue] & VM_SERVICE_RECEIVE)) {
        return false;
    }
    return submit_receive(service, invocation->group, queue, caller);
}

bool vm_worker_service_send(VMWorkerService *service, size_t group, size_t queue,
                            VMOperationId caller, const uint8_t *bytes, size_t length)
{
    if (!service) {
        return false;
    }
    vm_worker_service_poll(service);
    return !task_invocation(service, caller.task) &&
           submit_send(service, group, queue, caller, bytes, length);
}

bool vm_worker_service_receive(VMWorkerService *service, size_t group, size_t queue,
                               VMOperationId caller)
{
    if (!service) {
        return false;
    }
    vm_worker_service_poll(service);
    return !task_invocation(service, caller.task) && submit_receive(service, group, queue, caller);
}

bool vm_worker_service_prepare(VMWorkerService *service, size_t group, const uint8_t *grants,
                               size_t count, VMServiceInvocation *out)
{
    if (out) {
        *out = (VMServiceInvocation){0};
    }
    if (!service || !out || !grants || count != service->queue_count ||
        group >= service->group_count || service->generation == UINT64_MAX) {
        return false;
    }
    for (size_t i = 0; i < count; i++) {
        if (grants[i] & ~(VM_SERVICE_SEND | VM_SERVICE_RECEIVE)) {
            return false;
        }
    }
    vm_worker_service_poll(service);
    for (size_t i = 0; i < service->invocation_capacity; i++) {
        Invocation *invocation = &service->invocations[i];
        if (invocation->generation) {
            continue;
        }
        if (!vm_worker_group_source_owner(service->groups[group], service->identity, true)) {
            return false;
        }
        if (!vm_worker_group_source_admission(service->groups[group], service->identity,
                                               source_admit, service)) return false;
        service->source_groups[group] = true;
        invocation->generation = ++service->generation;
        invocation->task = (VMTaskId){0};
        invocation->group = group;
        memcpy(invocation->grants, grants, count);
        *out = (VMServiceInvocation){service->identity, invocation->generation};
        return true;
    }
    return false;
}

bool vm_worker_service_bind(VMWorkerService *service, VMServiceInvocation token, VMTaskId task)
{
    vm_worker_service_poll(service);
    Invocation *invocation = lookup_invocation(service, token);
    if (!invocation || invocation->task.slot || task_invocation(service, task) ||
        vm_worker_group_status(service->groups[invocation->group], task) != TASK_READY ||
        vm_worker_waits_has_task(service->waits[invocation->group], task)) {
        return false;
    }
    invocation->task = task;
    return true;
}

Value *vm_worker_service_endpoint(VMWorkerService *service, VMServiceInvocation token, size_t queue)
{
    vm_worker_service_poll(service);
    if (!valid_queue(service, queue) || vm_worker_queue_is_typed(service->queues[queue]) ||
        !lookup_invocation(service, token)) {
        return NULL;
    }
    Value *endpoint = value_new(V_WORKER_ENDPOINT);
    if (endpoint) {
        endpoint->as.worker_endpoint.service = token.service;
        endpoint->as.worker_endpoint.generation = token.generation;
        endpoint->as.worker_endpoint.queue = queue;
    }
    return endpoint;
}

Value *vm_worker_service_endpoint_typed(VMWorkerService *service, VMServiceInvocation token,
                                       size_t queue, VMSchemaHandle *type)
{
    vm_worker_service_poll(service);
    if (!valid_queue(service, queue) || !lookup_invocation(service, token) ||
        vm_schema_handle_kind(type) != SCHEMA_ENDPOINT || vm_schema_handle_arity(type) != 1) return NULL;
    bool equal = false;
    if (vm_schema_handle_equal(vm_worker_queue_type(service->queues[queue]),
        vm_schema_handle_argument(type, 0), &equal) != SCHEMA_OK || !equal) return NULL;
    Value *value = NULL;
    if (vm_schema_endpoint_create(type, token.service, token.generation, queue, &value) != SCHEMA_OK) return NULL;
    return value;
}

static bool source_payload_matches(VMWorkerService *service, size_t queue, const Value *endpoint)
{
    if (!value_schema(endpoint)) return !vm_worker_queue_is_typed(service->queues[queue]);
    if (vm_schema_handle_kind(value_schema(endpoint)) != SCHEMA_ENDPOINT) return false;
    bool equal = false;
    return vm_schema_handle_equal(vm_worker_queue_type(service->queues[queue]),
        vm_schema_handle_argument(value_schema(endpoint), 0), &equal) == SCHEMA_OK && equal;
}

static void source_transfer(VMWorkerService *service, size_t group, SourceWait *wait,
                            VMOperationId operation, VMWorkerOperation kind,
                            Value *endpoint, Value *input)
{
    bool send = kind == VM_WORKER_SEND;
    *wait = (SourceWait){.operation = operation,
                         .kind = send ? VM_WORKER_SEND : VM_WORKER_RECEIVE};
    VMServiceInvocation token = {endpoint->as.worker_endpoint.service,
                                 endpoint->as.worker_endpoint.generation};
    Invocation *invocation = lookup_invocation(service, token);
    size_t queue = endpoint->as.worker_endpoint.queue;
    if (!invocation || invocation->group != group ||
        !same_task(invocation->task, operation.task) || !valid_queue(service, queue) ||
        !source_payload_matches(service, queue, endpoint)) {
        wait->rejection = service->rejections[0];
    } else if (!(invocation->grants[queue] &
                 (send ? VM_SERVICE_SEND : VM_SERVICE_RECEIVE))) {
        wait->rejection = service->rejections[1];
    } else if (!(value_schema(endpoint)
        ? vm_worker_waits_source_value(service->waits[group], operation, service->queues[queue], send, input)
        : vm_worker_waits_source(service->waits[group], operation, service->queues[queue], send,
            send ? input->as.bytes.data : NULL, send ? input->as.bytes.length : 0))) {
        wait->rejection = service->rejections[2];
    } else {
        service->outstanding++;
    }
}

static bool source_admit(void *context, VMOperationId operation, VMWorkerOperation kind,
                          Value *endpoint, Value *input)
{
    VMWorkerService *service = context;
    vm_worker_service_poll(service); /* Reconcile all groups before admission. */
    size_t index = 0;
    for (size_t group = 0; group < service->group_count; group++) {
        VMWorkerGroup *workers = service->groups[group];
        size_t capacity = vm_worker_group_capacity(workers);
        for (size_t i = 0; service->source_groups[group] && i < capacity; i++) {
            if (same_task(vm_worker_group_at(workers, i), operation.task)) {
                source_transfer(service, group, &service->source_waits[index + i],
                                operation, kind, endpoint, input);
                return true;
            }
        }
        index += capacity;
    }
    return false;
}

void vm_worker_service_source_poll(VMWorkerService *service)
{
    if (!service) {
        return;
    }
    vm_worker_service_poll(service); /* Reconcile every group before any queue mutation. */
    size_t index = 0;
    for (size_t group = 0; group < service->group_count; group++) {
        VMWorkerGroup *workers = service->groups[group];
        if (!service->source_groups[group]) {
            index += vm_worker_group_capacity(workers);
            continue;
        }
        size_t capacity = vm_worker_group_capacity(workers);
        for (size_t i = 0; i < capacity; i++) {
            SourceWait *wait = &service->source_waits[index + i];
            VMTaskId task = vm_worker_group_at(workers, i);
            VMOperationId operation;
            Value *endpoint, *input;
            if (!vm_worker_group_request(workers, task, &operation, &endpoint, &input)) {
                *wait = (SourceWait){0};
                continue;
            }
            VMTaskWait kind = vm_worker_group_wait(workers, operation);
            if (!same_task(wait->operation.task, task) ||
                wait->operation.generation != operation.generation) {
                if (kind != TASK_WAIT_WORKER_SEND && kind != TASK_WAIT_WORKER_RECEIVE) {
                    continue;
                }
                source_transfer(service, group, wait, operation,
                    kind == TASK_WAIT_WORKER_SEND ? VM_WORKER_SEND : VM_WORKER_RECEIVE,
                    endpoint, input);
            }
        }
        index += capacity;
    }
    vm_worker_service_poll(service); /* Publish newly committed transfer completions. */
}

/* Native typed transfers share authority checks and the cross-group cancellation
 * barrier with byte transfers. The bridge wakes Void waits; the owner obtains
 * the payload only through a received/discarded lease. */
static bool submit_value(VMWorkerService *service, size_t group, size_t queue,
                         VMOperationId operation, const Value *value, bool receive)
{
    if (!valid_queue(service, queue) || group >= service->group_count ||
        !vm_worker_queue_is_typed(service->queues[queue])) return false;
    vm_worker_service_poll(service);
    bool accepted = receive
        ? vm_worker_waits_receive(service->waits[group], operation, service->queues[queue])
        : vm_worker_waits_send_value(service->waits[group], operation, service->queues[queue], value);
    if (accepted) service->outstanding++;
    return accepted;
}

bool vm_worker_service_send_value(VMWorkerService *service, size_t group, size_t queue,
                                  VMOperationId caller, const Value *value)
{
    if (!service) return false;
    vm_worker_service_poll(service);
    return !task_invocation(service, caller.task) && submit_value(service, group, queue, caller, value, false);
}

bool vm_worker_service_receive_value(VMWorkerService *service, size_t group, size_t queue,
                                     VMOperationId caller)
{
    if (!service) return false;
    vm_worker_service_poll(service);
    return !task_invocation(service, caller.task) && submit_value(service, group, queue, caller, NULL, true);
}

static bool invoke_value(VMWorkerService *service, VMServiceInvocation token,
                         VMOperationId caller, size_t queue, const Value *value, bool receive)
{
    if (!valid_queue(service, queue)) return false;
    vm_worker_service_poll(service);
    Invocation *invocation = lookup_invocation(service, token);
    if (!invocation || !same_task(caller.task, invocation->task) ||
        !(invocation->grants[queue] & (receive ? VM_SERVICE_RECEIVE : VM_SERVICE_SEND))) return false;
    return submit_value(service, invocation->group, queue, caller, value, receive);
}

bool vm_worker_service_invoke_send_value(VMWorkerService *service, VMServiceInvocation token,
                                        VMOperationId caller, size_t queue, const Value *value)
{
    return invoke_value(service, token, caller, queue, value, false);
}

bool vm_worker_service_invoke_receive_value(VMWorkerService *service, VMServiceInvocation token,
                                           VMOperationId caller, size_t queue)
{
    return invoke_value(service, token, caller, queue, NULL, true);
}

bool vm_worker_service_value(const VMWorkerService *service, size_t queue,
                             VMQueueTicket message, Value **value)
{
    if (value) *value = NULL;
    return valid_queue(service, queue) && vm_worker_queue_value(service->queues[queue], message, value);
}

VMTaskId vm_worker_service_dispatch_received(VMWorkerService *service, size_t queue,
    VMQueueTicket message, size_t group, Function *function, uint64_t deadline, const char **error)
{
    return vm_worker_service_dispatch_received_typed(service, queue, message, group, function,
                                                     NULL, 0, deadline, error);
}

VMTaskId vm_worker_service_dispatch_received_typed(VMWorkerService *service, size_t queue,
    VMQueueTicket message, size_t group, Function *function, VMSchemaHandle *const *types,
    size_t type_count, uint64_t deadline, const char **error)
{
    *error = "typed worker admission rejected";
    if (!valid_queue(service, queue) || group >= service->group_count) return (VMTaskId){0};
    vm_worker_service_poll(service);
    return vm_worker_group_add_received_typed(service->groups[group], service->queues[queue], message,
                                               function, types, type_count, deadline, error);
}

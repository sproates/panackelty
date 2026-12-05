#include "worker_service.h"

#include <stdlib.h>

struct VMWorkerService {
    VMWorkerWaits **waits;
    VMWorkerQueue **queues;
    size_t group_count, queue_count, outstanding;
};

VMWorkerService *vm_worker_service_create(VMWorkerGroup *const *groups, size_t group_count,
                                          size_t capacity, const VMWorkerQueueLimits *limits,
                                          size_t queue_count)
{
    if (!groups || !limits || !group_count || !queue_count || !capacity ||
        group_count > SIZE_MAX / sizeof(VMWorkerWaits *) ||
        queue_count > SIZE_MAX / sizeof(VMWorkerQueue *) || capacity > SIZE_MAX / group_count) {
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
    if (!service->waits || !service->queues) {
        goto fail;
    }
    for (size_t i = 0; i < group_count; i++) {
        service->waits[i] = vm_worker_waits_create(groups[i], capacity);
        if (!service->waits[i]) {
            goto fail;
        }
        service->group_count++;
    }
    for (size_t i = 0; i < queue_count; i++) {
        const VMWorkerQueueLimits *limit = &limits[i];
        service->queues[i] = vm_worker_queue_create(limit->messages, limit->buffered,
                                                    limit->receivers, limit->bytes);
        if (!service->queues[i]) {
            goto fail;
        }
        service->queue_count++;
    }
    return service;
fail:
    vm_worker_service_destroy(service);
    return NULL;
}

void vm_worker_service_poll(VMWorkerService *service)
{
    if (!service) {
        return;
    }
    /* Queue matching reaches a fixed point on each operation. Cancelling pending
     * waits here cannot free a buffered slot or commit another pending waiter. */
    for (size_t i = 0; i < service->group_count; i++) {
        vm_worker_waits_poll(service->waits[i]);
    }
}

static bool valid_queue(const VMWorkerService *service, size_t queue)
{
    return service && queue < service->queue_count;
}

bool vm_worker_service_send(VMWorkerService *service, size_t group, size_t queue,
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

bool vm_worker_service_receive(VMWorkerService *service, size_t group, size_t queue,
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
    for (size_t i = 0; i < service->queue_count; i++) {
        VMQueueUsage usage = vm_worker_queue_usage(service->queues[i]);
        if (usage.messages || usage.receivers || usage.bytes) {
            return false;
        }
    }
    for (size_t i = 0; i < service->group_count; i++) {
        vm_worker_waits_destroy(service->waits[i]);
    }
    for (size_t i = 0; i < service->queue_count; i++) {
        vm_worker_queue_destroy(service->queues[i]);
    }
    free(service->waits);
    free(service->queues);
    free(service);
    return true;
}

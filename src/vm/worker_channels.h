#ifndef PANACKELTY_WORKER_CHANNELS_H
#define PANACKELTY_WORKER_CHANNELS_H
#include "worker_queue.h"

/* Trusted single-owner registry foundation for PW2. Not source capabilities or
 * an embedding ABI. One registry per unique scope identity. Root snapshot charges
 * outlive retired channels while received immutable aliases remain alive. */
typedef struct VMWorkerChannels VMWorkerChannels;
typedef struct { uint64_t owner,generation; size_t slot; } VMChannelId;
typedef enum { CHANNEL_OK,CHANNEL_INVALID,CHANNEL_FOREIGN,CHANNEL_RELEASED,
    CHANNEL_SCOPE_CLOSED,CHANNEL_CAPACITY,CHANNEL_BUSY,CHANNEL_NO_MEMORY } VMChannelStatus;
typedef struct { size_t bytes,value_bytes,nodes,work,depth; } VMChannelOptions;
VMWorkerChannels *vm_worker_channels_create(uint64_t owner,VMSnapshotBudget *root,
    size_t channels,size_t capacity,size_t operations);
VMChannelStatus vm_worker_channels_open(VMWorkerChannels *,VMSchemaHandle *,size_t capacity,
    VMChannelOptions,VMChannelId *);
/* Borrowed transport for polling, cancellation, acknowledgement and leases only.
 * New operations must use send/receive below to preserve aggregate admission.
 * Never retain this pointer across release/destroy or expose it to source code. */
VMChannelStatus vm_worker_channels_resolve(VMWorkerChannels *,VMChannelId,VMWorkerQueue **);
VMChannelStatus vm_worker_channels_send(VMWorkerChannels *,VMChannelId,const Value *,VMQueueStatus *,VMQueueTicket *);
VMChannelStatus vm_worker_channels_receive(VMWorkerChannels *,VMChannelId,VMQueueStatus *,VMQueueTicket *);
VMChannelStatus vm_worker_channels_close(VMWorkerChannels *,VMChannelId);
VMChannelStatus vm_worker_channels_release(VMWorkerChannels *,VMChannelId);
size_t vm_worker_channels_operations(const VMWorkerChannels *);
size_t vm_worker_channels_count(const VMWorkerChannels *);
size_t vm_worker_channels_capacity(const VMWorkerChannels *);
void vm_worker_channels_abort(VMWorkerChannels *);
void vm_worker_channels_destroy(VMWorkerChannels *);
#ifdef PANACK_TEST_INJECT
typedef struct { VMQueueTestStats queues; size_t channels, full, capacity; } VMChannelTestStats;
VMChannelTestStats vm_worker_channels_test_stats(const VMWorkerChannels *);
#endif
#endif

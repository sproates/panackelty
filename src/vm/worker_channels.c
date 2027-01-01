#include "worker_channels.h"
#include <stdlib.h>

typedef struct { VMWorkerQueue *queue; uint64_t generation; size_t capacity; bool closed; } Channel;
struct VMWorkerChannels {
    uint64_t owner;
    VMSnapshotBudget *root;
    Channel *slots;
    size_t limit,capacity_limit,operation_limit,count,capacity;
    bool closed;
};
#ifdef PANACK_TEST_INJECT
VMChannelTestStats vm_worker_channels_test_stats(const VMWorkerChannels *r)
{
    VMChannelTestStats stats={0};
    if(!r) return stats;
    stats.channels=r->count; stats.capacity=r->capacity;
    for(size_t i=0;i<r->limit;i++) if(r->slots[i].queue) {
        VMQueueTestStats q=vm_worker_queue_test_stats(r->slots[i].queue);
        stats.queues.buffered+=q.buffered; stats.queues.sends+=q.sends;
        stats.queues.receives+=q.receives; stats.queues.leases+=q.leases;
        stats.full+=q.buffered==r->slots[i].capacity;
    }
    return stats;
}
#endif
VMWorkerChannels *vm_worker_channels_create(uint64_t owner,VMSnapshotBudget *root,
    size_t channels,size_t capacity,size_t operations)
{
    if(!owner || !root || !channels || channels>4096 || !capacity || capacity>65536 ||
       !operations || operations>4096) return NULL;
    VMWorkerChannels *registry=calloc(1,sizeof(*registry));
    if(!registry) return NULL;
    registry->slots=calloc(channels,sizeof(Channel));
    if(!registry->slots || !vm_snapshot_budget_retain(root)) {
        free(registry->slots); free(registry); return NULL;
    }
    registry->owner=owner; registry->root=root; registry->limit=channels;
    registry->capacity_limit=capacity; registry->operation_limit=operations;
    return registry;
}
static VMChannelStatus resolve(VMWorkerChannels *r,VMChannelId id,Channel **out)
{
    *out=NULL;
    if(!r) return CHANNEL_INVALID;
    if(r->closed) return CHANNEL_SCOPE_CLOSED;
    if(id.owner!=r->owner) return CHANNEL_FOREIGN;
    if(!id.slot || id.slot>r->limit || !id.generation) return CHANNEL_INVALID;
    Channel *slot=&r->slots[id.slot-1];
    if(id.generation<slot->generation || (id.generation==slot->generation && !slot->queue)) return CHANNEL_RELEASED;
    if(id.generation!=slot->generation) return CHANNEL_INVALID;
    *out=slot; return CHANNEL_OK;
}
VMChannelStatus vm_worker_channels_resolve(VMWorkerChannels *r,VMChannelId id,VMWorkerQueue **out)
{
    if(!out) return CHANNEL_INVALID;
    *out=NULL; Channel *slot=NULL; VMChannelStatus result=resolve(r,id,&slot);
    if(result==CHANNEL_OK) *out=slot->queue;
    return result;
}
VMChannelStatus vm_worker_channels_open(VMWorkerChannels *r,VMSchemaHandle *type,size_t capacity,
    VMChannelOptions options,VMChannelId *out)
{
    if(out) *out=(VMChannelId){0};
    if(!r || !out || !type || !capacity || !vm_schema_channel_snapshot_eligible(type)) return CHANNEL_INVALID;
    if(r->closed) return CHANNEL_SCOPE_CLOSED;
    VMSnapshotStatus checked=vm_snapshot_budget_child_check(r->root,options.bytes,options.nodes,
        options.work,options.value_bytes,options.depth);
    if(checked!=SNAPSHOT_OK) return checked==SNAPSHOT_CLOSED?CHANNEL_SCOPE_CLOSED:
        checked==SNAPSHOT_LIMIT?CHANNEL_CAPACITY:CHANNEL_INVALID;
    if(r->count==r->limit || capacity>r->capacity_limit-r->capacity) return CHANNEL_CAPACITY;
    size_t index=0;
    while(index<r->limit && (r->slots[index].queue || r->slots[index].generation==UINT64_MAX)) index++;
    if(index==r->limit) return CHANNEL_CAPACITY;
    VMWorkerQueue *queue=vm_worker_queue_create_shared(capacity+r->operation_limit,capacity,
        r->operation_limit,r->root,options.bytes,type,options.nodes,options.work,options.value_bytes,options.depth);
    if(!queue) return CHANNEL_NO_MEMORY;
    if(!vm_worker_queue_scope(queue,r->owner)) { vm_worker_queue_destroy(queue); return CHANNEL_INVALID; }
    Channel *slot=&r->slots[index];
    slot->queue=queue; slot->generation++; slot->capacity=capacity; slot->closed=false;
    r->count++; r->capacity+=capacity;
    *out=(VMChannelId){r->owner,slot->generation,index+1}; return CHANNEL_OK;
}
size_t vm_worker_channels_operations(const VMWorkerChannels *r)
{
    size_t count=0; if(!r) return 0;
    for(size_t i=0;i<r->limit;i++) if(r->slots[i].queue)
        count+=vm_worker_queue_usage(r->slots[i].queue).operations;
    return count;
}
static VMChannelStatus begin(VMWorkerChannels *r,VMChannelId id,const Value *value,
    bool receive,VMQueueStatus *status,VMQueueTicket *ticket)
{
    if(status) *status=QUEUE_INVALID;
    if(ticket) *ticket=(VMQueueTicket){0};
    if(!status || !ticket || (!receive && !value)) return CHANNEL_INVALID;
    Channel *slot=NULL; VMChannelStatus result=resolve(r,id,&slot);
    if(result!=CHANNEL_OK) return result;
    if(!receive && slot->closed) { *status=QUEUE_CLOSED; return CHANNEL_OK; }
    if(vm_worker_channels_operations(r)>=r->operation_limit) return CHANNEL_CAPACITY;
    *status=receive?vm_worker_queue_receive(slot->queue,ticket):vm_worker_queue_send_value(slot->queue,value,ticket);
    return CHANNEL_OK;
}
VMChannelStatus vm_worker_channels_send(VMWorkerChannels *r,VMChannelId id,const Value *value,VMQueueStatus *status,VMQueueTicket *ticket)
{ return begin(r,id,value,false,status,ticket); }
VMChannelStatus vm_worker_channels_receive(VMWorkerChannels *r,VMChannelId id,VMQueueStatus *status,VMQueueTicket *ticket)
{ return begin(r,id,NULL,true,status,ticket); }
VMChannelStatus vm_worker_channels_close(VMWorkerChannels *r,VMChannelId id)
{
    Channel *slot=NULL; VMChannelStatus result=resolve(r,id,&slot);
    if(result!=CHANNEL_OK) return result;
    slot->closed=true; vm_worker_queue_close(slot->queue); return CHANNEL_OK;
}
VMChannelStatus vm_worker_channels_release(VMWorkerChannels *r,VMChannelId id)
{
    Channel *slot=NULL; VMChannelStatus result=resolve(r,id,&slot);
    if(result!=CHANNEL_OK) return result;
    VMQueueUsage usage=vm_worker_queue_usage(slot->queue);
    if(!slot->closed || usage.messages || usage.receivers) return CHANNEL_BUSY;
    vm_worker_queue_destroy(slot->queue); slot->queue=NULL;
    r->count--; r->capacity-=slot->capacity; slot->capacity=0;
    return CHANNEL_OK;
}
size_t vm_worker_channels_count(const VMWorkerChannels *r) { return r?r->count:0; }
size_t vm_worker_channels_capacity(const VMWorkerChannels *r) { return r?r->capacity:0; }
void vm_worker_channels_abort(VMWorkerChannels *r)
{
    if(!r) return;
    r->closed=true;
    for(size_t i=0;i<r->limit;i++) vm_worker_queue_abort(r->slots[i].queue);
}
void vm_worker_channels_destroy(VMWorkerChannels *r)
{
    if(!r) return;
    for(size_t i=0;i<r->limit;i++) vm_worker_queue_destroy(r->slots[i].queue);
    vm_snapshot_budget_release(r->root); free(r->slots); free(r);
}

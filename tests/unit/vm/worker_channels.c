#ifdef NDEBUG
#undef NDEBUG
#endif
#include "worker_channels.h"
#include "scoped_worker_fixture.h"
#include "render.h"
#ifdef PANACK_TEST_INJECT
#include "fault_injection.h"
#endif
#include <assert.h>
#include <stdlib.h>

static VMChannelOptions options(size_t bytes)
{ return (VMChannelOptions){bytes,bytes,16,256,32}; }
static VMWorkerQueue *queue(VMWorkerChannels *r,VMChannelId id)
{
    VMWorkerQueue *q=NULL; assert(vm_worker_channels_resolve(r,id,&q)==CHANNEL_OK && q); return q;
}
static VMQueueTicket send_value(VMWorkerChannels *r,VMChannelId id,Value *value,VMQueueStatus expected)
{
    VMQueueTicket ticket; VMQueueStatus status;
    assert(vm_worker_channels_send(r,id,value,&status,&ticket)==CHANNEL_OK && status==expected);
    return ticket;
}
static Value *receive(VMWorkerChannels *r,VMChannelId id)
{
    VMWorkerQueue *q=queue(r,id); VMQueueStatus status; VMQueueTicket receiver,message;
    assert(vm_worker_channels_receive(r,id,&status,&receiver)==CHANNEL_OK && status==QUEUE_RECEIVED);
    assert(vm_worker_queue_receive_status(q,receiver,&message)==QUEUE_RECEIVED);
    assert(!vm_worker_queue_cancel_receive(q,receiver)); /* Handoff is committed; never requeue it. */
    Value *value=NULL; assert(vm_worker_queue_value(q,message,&value)); value=retain(value);
    assert(vm_worker_queue_finish_receive(q,receiver));
    assert(vm_worker_queue_release(q,message));
    assert(!vm_worker_queue_release(q,message)); return value;
}
static void endpoint_authority(void)
{
    VMSchemaType types[]={{SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_SCOPED,SCHEMA_SENDER,VM_SCHEMA_CLOSED,0,1},
        {SCHEMA_SCOPED,SCHEMA_RECEIVER,VM_SCHEMA_CLOSED,0,1},
        {SCHEMA_SCOPED,SCHEMA_CHANNEL_CONTROL,VM_SCHEMA_CLOSED,0,1}};
    uint32_t argument=0;
    VMSchemaInput input={NULL,0,types,4,&argument,1,NULL,0,NULL,0};
    VMSchemaBudget *budget=vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status; VMSchemaOwner *owner=vm_schema_owner_create(budget,&input,&status);
    assert(owner && status==SCHEMA_OK); VMSchemaHandle *sender=NULL,*receiver=NULL,*control=NULL;
    assert(vm_schema_resolve(owner,1,VM_SCHEMA_CLOSED,NULL,0,&sender)==SCHEMA_OK);
    assert(vm_schema_resolve(owner,2,VM_SCHEMA_CLOSED,NULL,0,&receiver)==SCHEMA_OK);
    assert(vm_schema_resolve(owner,3,VM_SCHEMA_CLOSED,NULL,0,&control)==SCHEMA_OK);
    assert(vm_schema_channel_snapshot_eligible(sender) && !vm_schema_snapshot_eligible(sender));
    assert(!vm_schema_channel_snapshot_eligible(control));
    VMSnapshotBudget *root=vm_snapshot_budget_create(4096,16,256); assert(root);
    VMWorkerChannels *r=vm_worker_channels_create(20,root,2,2,2); assert(r); VMChannelId id;
    assert(vm_worker_channels_open(r,control,1,options(4096),&id)==CHANNEL_INVALID);
    assert(vm_worker_channels_open(r,sender,1,options(4096),&id)==CHANNEL_OK);
    Value *foreign=NULL,*wrong=NULL,*valid=NULL,*copy=NULL;
    assert(vm_schema_scoped_create(sender,21,1,1,&foreign)==SCHEMA_OK);
    assert(!send_value(r,id,foreign,QUEUE_INVALID).id);
    assert(vm_worker_queue_transfer_reason(queue(r,id))==SNAPSHOT_REASON_CAPABILITY);
    assert(!vm_snapshot_budget_used(root));
    assert(vm_schema_scoped_create(receiver,20,1,1,&wrong)==SCHEMA_OK);
    assert(!send_value(r,id,wrong,QUEUE_INVALID).id && !vm_snapshot_budget_used(root));
    assert(vm_schema_scoped_create(sender,20,1,1,&valid)==SCHEMA_OK);
    Buffer rendered={0}; assert(render(&rendered,valid,false) && !strcmp(rendered.data,"<Sender>")); free(rendered.data);
    rendered=(Buffer){0}; assert(render(&rendered,wrong,false) && !strcmp(rendered.data,"<Receiver>")); free(rendered.data);
    assert(vm_snapshot_create(root,sender,valid,&copy)==SNAPSHOT_INVALID && !copy);
    VMQueueTicket ticket=send_value(r,id,valid,QUEUE_COMMITTED);
    assert(vm_worker_queue_finish_send(queue(r,id),ticket)); copy=receive(r,id);
    assert(copy!=valid && copy->as.scoped.owner==20 && copy->as.scoped.family==SCHEMA_SENDER);
    release(foreign); release(wrong); release(valid); vm_worker_channels_destroy(r);
    vm_snapshot_budget_release(root); vm_schema_handle_release(sender); vm_schema_handle_release(receiver);
    vm_schema_handle_release(control); vm_schema_owner_release(owner); vm_schema_budget_release(budget);
    assert(copy->as.scoped.generation==1); release(copy);
}
static void shared_quota_and_retirement(ScopedWorkerFixture *f,Value *value)
{
    VMSnapshotBudget *probe=vm_snapshot_budget_create(4096,16,256); assert(probe);
    Value *copy=NULL; assert(vm_snapshot_create(probe,f->nat,value,&copy)==SNAPSHOT_OK);
    size_t charge=vm_snapshot_budget_used(probe); assert(charge>0); release(copy); vm_snapshot_budget_release(probe);
    size_t limit=2*charge-1;
    VMSnapshotBudget *root=vm_snapshot_budget_create(limit,16,256); assert(root);
    VMWorkerChannels *r=vm_worker_channels_create(11,root,2,2,4); assert(r);
    VMChannelId a,b,replacement; VMWorkerQueue *ignored=NULL;
    assert(vm_worker_channels_open(r,f->nat,1,options(limit),&a)==CHANNEL_OK);
    assert(vm_worker_channels_open(r,f->nat,1,options(limit),&b)==CHANNEL_OK);
    assert(vm_worker_channels_open(r,f->nat,1,options(limit),&replacement)==CHANNEL_CAPACITY);
    assert(vm_worker_queue_snapshot_workspace(queue(r,a))<vm_snapshot_budget_workspace(root));
    VMQueueTicket ticket=send_value(r,a,value,QUEUE_COMMITTED);
    assert(vm_worker_queue_finish_send(queue(r,a),ticket));
    assert(!send_value(r,b,value,QUEUE_LIMIT).id && vm_snapshot_budget_used(root)==charge);
    copy=NULL; assert(vm_snapshot_create(root,f->nat,value,&copy)==SNAPSHOT_LIMIT && !copy);
    Value *saved=receive(r,a);
    assert(vm_worker_channels_release(r,a)==CHANNEL_BUSY);
    assert(vm_worker_channels_close(r,a)==CHANNEL_OK && vm_worker_channels_close(r,a)==CHANNEL_OK);
    assert(vm_worker_channels_release(r,a)==CHANNEL_OK);
    assert(vm_worker_channels_count(r)==1 && vm_worker_channels_capacity(r)==1);
    assert(vm_worker_channels_open(r,f->nat,1,options(limit),&replacement)==CHANNEL_OK);
    assert(replacement.slot==a.slot && replacement.generation>a.generation);
    assert(vm_worker_channels_resolve(r,a,&ignored)==CHANNEL_RELEASED && !ignored);
    VMChannelId foreign=replacement; foreign.owner++;
    assert(vm_worker_channels_resolve(r,foreign,&ignored)==CHANNEL_FOREIGN);
    assert(!send_value(r,b,value,QUEUE_LIMIT).id); /* Retiring a channel did not erase its alias charge. */
    release(saved); assert(!vm_snapshot_budget_used(root));
    ticket=send_value(r,b,value,QUEUE_COMMITTED); assert(vm_worker_queue_finish_send(queue(r,b),ticket));
    saved=receive(r,b);
    vm_worker_channels_destroy(r); vm_snapshot_budget_close(root); vm_snapshot_budget_release(root);
    size_t answer=0; assert(pn_big_fits_size(&saved->as.integer,&answer) && answer==42); release(saved);
}
static void closure_and_operation_pressure(ScopedWorkerFixture *f,Value *value)
{
    VMSnapshotBudget *root=vm_snapshot_budget_create(4096,16,256); assert(root);
    VMWorkerChannels *r=vm_worker_channels_create(12,root,2,2,2); assert(r);
    VMChannelId a,b; assert(vm_worker_channels_open(r,f->nat,1,options(4096),&a)==CHANNEL_OK);
    assert(vm_worker_channels_open(r,f->nat,1,options(4096),&b)==CHANNEL_OK);
    VMWorkerQueue *q=queue(r,a); VMQueueStatus status; VMQueueTicket receiver;
    VMQueueTicket first=send_value(r,a,value,QUEUE_COMMITTED), second=send_value(r,a,value,QUEUE_PENDING);
    assert(!vm_worker_queue_cancel_send(q,first));
    assert(vm_worker_channels_receive(r,b,&status,&receiver)==CHANNEL_CAPACITY && !receiver.id);
    assert(vm_worker_channels_close(r,a)==CHANNEL_OK); /* Control never waits for operation space. */
    assert(vm_worker_queue_send_status(q,second)==QUEUE_CLOSED);
    assert(vm_worker_channels_release(r,a)==CHANNEL_BUSY);
    assert(vm_worker_queue_finish_send(q,first) && vm_worker_queue_finish_send(q,second));
    Value *saved=receive(r,a); release(saved);
    assert(vm_worker_channels_receive(r,a,&status,&receiver)==CHANNEL_OK && status==QUEUE_CLOSED);
    assert(vm_worker_channels_release(r,a)==CHANNEL_BUSY);
    assert(vm_worker_queue_finish_receive(q,receiver));
    assert(vm_worker_channels_release(r,a)==CHANNEL_OK);
    for(size_t i=0;i<256;i++) {
        VMChannelId next; assert(vm_worker_channels_open(r,f->nat,1,options(4096),&next)==CHANNEL_OK);
        assert(vm_worker_channels_close(r,next)==CHANNEL_OK && vm_worker_channels_release(r,next)==CHANNEL_OK);
    }
    assert(vm_worker_channels_receive(r,b,&status,&receiver)==CHANNEL_OK && status==QUEUE_PENDING);
    assert(vm_worker_queue_cancel_receive(queue(r,b),receiver));
    assert(vm_worker_queue_finish_receive(queue(r,b),receiver));
    first=send_value(r,b,value,QUEUE_COMMITTED); assert(vm_worker_queue_finish_send(queue(r,b),first));
    saved=receive(r,b); release(saved);
    vm_worker_channels_abort(r);
    assert(vm_worker_channels_close(r,b)==CHANNEL_SCOPE_CLOSED);
    vm_worker_channels_destroy(r); assert(!vm_snapshot_budget_used(root)); vm_snapshot_budget_release(root);
}
static void child_limits(ScopedWorkerFixture *f,Value *value)
{
    VMSnapshotBudget *root=vm_snapshot_budget_create(4096,16,256); assert(root);
    assert(vm_snapshot_budget_value_limits(root,1024,4));
    assert(!vm_snapshot_budget_child(root,4097,16,256,1024,4));
    assert(!vm_snapshot_budget_child(root,4096,17,256,1024,4));
    assert(!vm_snapshot_budget_child(root,4096,16,257,1024,4));
    assert(!vm_snapshot_budget_child(root,4096,16,256,1025,4));
    assert(!vm_snapshot_budget_child(root,4096,16,256,1024,5));
    VMSnapshotBudget *a=vm_snapshot_budget_child(root,4096,16,256,1024,4);
    VMSnapshotBudget *b=vm_snapshot_budget_child(root,4096,16,256,1024,4); assert(a && b);
    assert(!vm_snapshot_budget_value_limits(root,1,1));
    assert(!vm_snapshot_budget_value_limits(a,1025,4));
    assert(!vm_snapshot_budget_value_limits(a,1024,5));
    VMSnapshotBudget *nested=vm_snapshot_budget_child(a,1024,1,1,1,1); assert(nested);
    vm_snapshot_budget_release(nested);
    vm_snapshot_budget_close(a);
    Value *copy=NULL; assert(vm_snapshot_create(a,f->nat,value,&copy)==SNAPSHOT_CLOSED);
    assert(vm_snapshot_create(b,f->nat,value,&copy)==SNAPSHOT_OK); release(copy);
    vm_snapshot_budget_close(root);
    assert(vm_snapshot_create(b,f->nat,value,&copy)==SNAPSHOT_CLOSED);
    vm_snapshot_budget_release(a); vm_snapshot_budget_release(b); vm_snapshot_budget_release(root);
}
/* PW3's accounting prerequisite: local ceilings and every ancestor remain
 * authoritative, including after intermediate owners retire. */
static void nested_budgets(ScopedWorkerFixture *f,Value *value)
{
    VMSnapshotBudget *probe=vm_snapshot_budget_create(4096,16,256); assert(probe);
    Value *copy=NULL;
    assert(vm_snapshot_create(probe,f->nat,value,&copy)==SNAPSHOT_OK);
    size_t charge=vm_snapshot_budget_used(probe); release(copy); vm_snapshot_budget_release(probe);
    VMSnapshotBudget *root=vm_snapshot_budget_create(charge*3,16,256); assert(root);
    VMSnapshotBudget *branch=vm_snapshot_budget_child(root,charge*2,16,256,charge*2,4);
    VMSnapshotBudget *leaf=vm_snapshot_budget_child(branch,charge*2,16,256,charge*2,4);
    VMSnapshotBudget *peer=vm_snapshot_budget_child(root,charge*3,16,256,charge*3,4);
    VMSnapshotBudget *cousin=vm_snapshot_budget_child(branch,charge*2,16,256,charge*2,4);
    assert(branch && leaf && peer && cousin);
    assert(!vm_snapshot_budget_value_limits(branch,charge,1));
    assert(!vm_snapshot_budget_child(leaf,charge*3,16,256,charge*2,4));
    assert(!vm_snapshot_budget_child(leaf,charge*2,17,256,charge*2,4));
    assert(!vm_snapshot_budget_child(leaf,charge*2,16,257,charge*2,4));
    assert(!vm_snapshot_budget_child(leaf,charge*2,16,256,charge*2,5));
    Value *a=NULL,*b=NULL,*c=NULL;
    assert(vm_snapshot_create(leaf,f->nat,value,&a)==SNAPSHOT_OK);
    assert(vm_snapshot_create(leaf,f->nat,value,&b)==SNAPSHOT_OK);
    assert(vm_snapshot_budget_used(root)==charge*2 && vm_snapshot_budget_used(branch)==charge*2);
    assert(vm_snapshot_budget_used(leaf)==charge*2 && !vm_snapshot_budget_used(peer));
    assert(vm_snapshot_create(leaf,f->nat,value,&copy)==SNAPSHOT_LIMIT && !copy);
    assert(vm_snapshot_reason(leaf)==SNAPSHOT_REASON_BYTES);
    assert(vm_snapshot_create(cousin,f->nat,value,&copy)==SNAPSHOT_LIMIT && !copy);
    assert(!vm_snapshot_budget_used(cousin)); /* Only the intermediate ceiling is full. */
    assert(vm_snapshot_create(peer,f->nat,value,&c)==SNAPSHOT_OK);
    assert(vm_snapshot_create(peer,f->nat,value,&copy)==SNAPSHOT_LIMIT && !copy);
    assert(vm_snapshot_budget_used(root)==charge*3);
    release(a); release(b);
    assert(!vm_snapshot_budget_used(branch) && !vm_snapshot_budget_used(leaf));
    assert(vm_snapshot_budget_used(root)==charge && vm_snapshot_budget_used(peer)==charge);
    vm_snapshot_budget_close(branch);
    assert(vm_snapshot_create(leaf,f->nat,value,&copy)==SNAPSHOT_CLOSED && !copy);
    assert(vm_snapshot_budget_child_check(leaf,charge,16,256,charge,4)==SNAPSHOT_CLOSED);
    assert(!vm_snapshot_budget_value_limits(leaf,charge,4));
    /* A closed branch does not stop a sibling. */
    assert(vm_snapshot_create(peer,f->nat,value,&a)==SNAPSHOT_OK); release(a);
    vm_snapshot_budget_close(root);
    assert(vm_snapshot_create(peer,f->nat,value,&copy)==SNAPSHOT_CLOSED && !copy);
    vm_snapshot_budget_release(root); vm_snapshot_budget_release(branch);
    vm_snapshot_budget_release(leaf); vm_snapshot_budget_release(peer); vm_snapshot_budget_release(cousin);
    /* c retains peer and root after all native owner references are gone. */
    size_t number=0; assert(pn_big_fits_size(&c->as.integer,&number) && number==42); release(c);

    VMSnapshotBudget *chain[VM_SNAPSHOT_MAX_BUDGET_DEPTH];
    chain[0]=vm_snapshot_budget_create(4096,16,256); assert(chain[0]);
    for(size_t i=1;i<VM_SNAPSHOT_MAX_BUDGET_DEPTH;i++) {
        chain[i]=vm_snapshot_budget_child(chain[i-1],4096,16,256,4096,4); assert(chain[i]);
    }
    leaf=chain[VM_SNAPSHOT_MAX_BUDGET_DEPTH-1];
    assert(vm_snapshot_budget_child_check(leaf,4096,16,256,4096,4)==SNAPSHOT_LIMIT);
    assert(!vm_snapshot_budget_child(leaf,4096,16,256,4096,4));
    assert(vm_snapshot_create(leaf,f->nat,value,&copy)==SNAPSHOT_OK);
    for(size_t i=0;i<VM_SNAPSHOT_MAX_BUDGET_DEPTH;i++) assert(vm_snapshot_budget_used(chain[i])==charge);
    vm_snapshot_budget_close(chain[0]);
    assert(vm_snapshot_create(leaf,f->nat,value,&a)==SNAPSHOT_CLOSED && !a);
    for(size_t i=0;i<VM_SNAPSHOT_MAX_BUDGET_DEPTH;i++) vm_snapshot_budget_release(chain[i]);
    assert(pn_big_fits_size(&copy->as.integer,&number) && number==42); release(copy);
}
#ifdef PANACK_TEST_INJECT
static void nested_budget_allocation_failures(ScopedWorkerFixture *f,Value *value)
{
    size_t baseline=fault_live(),bytes=fault_live_bytes();
    bool completed=false;
    for(size_t fail=1;fail<128;fail++) {
        fault_reset(fail);
        VMSnapshotBudget *root=vm_snapshot_budget_create(4096,16,256);
        VMSnapshotBudget *branch=root?vm_snapshot_budget_child(root,4096,16,256,4096,4):NULL;
        VMSnapshotBudget *leaf=branch?vm_snapshot_budget_child(branch,4096,16,256,4096,4):NULL;
        Value *copy=NULL;
        if(leaf) {
            VMSnapshotStatus status=vm_snapshot_create(leaf,f->nat,value,&copy);
            assert(status==SNAPSHOT_OK || (status==SNAPSHOT_NO_MEMORY && fault_triggered()));
        }
        bool injected=fault_triggered();
        assert(injected || (root && branch && leaf && copy));
        vm_snapshot_budget_release(root); vm_snapshot_budget_release(branch); vm_snapshot_budget_release(leaf);
        release(copy);
        assert(fault_live()==baseline && fault_live_bytes()==bytes);
        if(!injected) { completed=true; break; }
    }
    fault_reset(0); assert(completed);
}
#endif

static void nested_channel_quotas(ScopedWorkerFixture *f,Value *value)
{
    VMSnapshotBudget *root=vm_snapshot_budget_create(4096,16,256); assert(root);
    Value *copy=NULL; assert(vm_snapshot_create(root,f->nat,value,&copy)==SNAPSHOT_OK);
    size_t charge=vm_snapshot_budget_used(root); release(copy); vm_snapshot_budget_release(root);
    root=vm_snapshot_budget_create(charge*3,16,256); assert(root);
    VMSnapshotBudget *branch=vm_snapshot_budget_child(root,charge*2,16,256,charge*2,4);
    VMSnapshotBudget *peer=vm_snapshot_budget_child(root,charge*2,16,256,charge*2,4); assert(branch && peer);
    VMWorkerChannels *a=vm_worker_channels_create(51,branch,2,2,4);
    VMWorkerChannels *b=vm_worker_channels_create(52,peer,1,1,2); assert(a && b);
    VMChannelOptions limits=options(charge*2); limits.nodes=16; limits.work=256; limits.depth=4;
    VMChannelId first,second,sibling;
    assert(vm_worker_channels_open(a,f->nat,1,limits,&first)==CHANNEL_OK);
    assert(vm_worker_channels_open(a,f->nat,1,limits,&second)==CHANNEL_OK);
    assert(vm_worker_channels_open(b,f->nat,1,limits,&sibling)==CHANNEL_OK);
    VMQueueTicket one=send_value(a,first,value,QUEUE_COMMITTED);
    VMQueueTicket two=send_value(a,first,value,QUEUE_PENDING);
    assert(!send_value(a,second,value,QUEUE_LIMIT).id); /* Branch, not root/channel ceiling. */
    VMQueueTicket other=send_value(b,sibling,value,QUEUE_COMMITTED);
    assert(vm_snapshot_budget_used(root)==charge*3);
    assert(!send_value(b,sibling,value,QUEUE_LIMIT).id); /* Root ceiling. */
    (void)one; (void)two;
    vm_worker_channels_abort(a); vm_worker_channels_destroy(a);
    assert(!vm_snapshot_budget_used(branch) && vm_snapshot_budget_used(root)==charge);
    VMWorkerQueue *q=queue(b,sibling); assert(vm_worker_queue_finish_send(q,other));
    VMQueueTicket receiver={0},message={0}; VMQueueStatus status=vm_worker_queue_receive(q,&receiver);
    assert(status==QUEUE_RECEIVED && vm_worker_queue_receive_status(q,receiver,&message)==QUEUE_RECEIVED);
    assert(vm_worker_queue_finish_receive(q,receiver));
    assert(vm_worker_queue_value(q,message,&copy));
    size_t n=0; assert(pn_big_fits_size(&copy->as.integer,&n) && n==42);
    assert(vm_worker_queue_release(q,message));
    vm_worker_channels_destroy(b);
    assert(!vm_snapshot_budget_used(root) && !vm_snapshot_budget_used(peer));
    vm_snapshot_budget_release(branch); vm_snapshot_budget_release(peer); vm_snapshot_budget_release(root);
}

static void child_quota_and_cancel(ScopedWorkerFixture *f,Value *value)
{
    VMSnapshotBudget *root=vm_snapshot_budget_create(4096,16,256); assert(root);
    Value *copy=NULL; assert(vm_snapshot_create(root,f->nat,value,&copy)==SNAPSHOT_OK);
    size_t charge=vm_snapshot_budget_used(root); release(copy);
    VMWorkerChannels *r=vm_worker_channels_create(14,root,2,2,4); assert(r);
    VMChannelId a,b; assert(vm_worker_channels_open(r,f->nat,1,options(charge*2),&a)==CHANNEL_OK);
    assert(vm_worker_channels_open(r,f->nat,1,options(charge*2),&b)==CHANNEL_OK);
    VMQueueTicket first=send_value(r,a,value,QUEUE_COMMITTED), pending=send_value(r,a,value,QUEUE_PENDING);
    assert(vm_snapshot_budget_used(root)==charge*2);
    assert(!send_value(r,a,value,QUEUE_LIMIT).id); /* Per-channel bound, not the larger root ceiling. */
    VMQueueTicket sibling=send_value(r,b,value,QUEUE_COMMITTED);
    assert(vm_snapshot_budget_used(root)==charge*3);
    VMWorkerQueue *q=queue(r,a);
    assert(vm_worker_queue_cancel_send(q,pending));
    assert(vm_snapshot_budget_used(root)==charge*2);
    assert(vm_worker_queue_finish_send(q,pending) && vm_worker_queue_finish_send(q,first));
    assert(vm_worker_queue_finish_send(queue(r,b),sibling));
    Value *wrong=value_bool(true); assert(wrong);
    assert(!send_value(r,a,wrong,QUEUE_INVALID).id); release(wrong);
    vm_worker_channels_abort(r); vm_worker_channels_destroy(r);
    assert(!vm_snapshot_budget_used(root)); vm_snapshot_budget_release(root);
}
#ifdef PANACK_TEST_INJECT
static void allocation_attempt(ScopedWorkerFixture *f,Value *value)
{
    VMSnapshotBudget *root=vm_snapshot_budget_create(4096,16,256);
    if(!root) { assert(fault_triggered()); return; }
    VMWorkerChannels *r=vm_worker_channels_create(13,root,2,2,4);
    if(!r) { assert(fault_triggered()); vm_snapshot_budget_release(root); return; }
    VMChannelId a; VMChannelStatus opened=vm_worker_channels_open(r,f->nat,1,options(4096),&a);
    if(opened==CHANNEL_OK) {
        VMQueueStatus status; VMQueueTicket sent;
        assert(vm_worker_channels_send(r,a,value,&status,&sent)==CHANNEL_OK);
        assert(status==QUEUE_COMMITTED || (status==QUEUE_NO_MEMORY && fault_triggered()));
        if(status==QUEUE_COMMITTED) {
            VMChannelId b; opened=vm_worker_channels_open(r,f->nat,1,options(4096),&b);
            if(opened==CHANNEL_OK) {
                assert(vm_worker_channels_send(r,b,value,&status,&sent)==CHANNEL_OK);
                assert(status==QUEUE_COMMITTED || (status==QUEUE_NO_MEMORY && fault_triggered()));
            } else assert(opened==CHANNEL_NO_MEMORY && fault_triggered());
        }
    } else assert(opened==CHANNEL_NO_MEMORY && fault_triggered());
    vm_worker_channels_abort(r); vm_worker_channels_destroy(r);
    assert(!vm_snapshot_budget_used(root)); vm_snapshot_budget_release(root);
}
#endif
static void workspace_scaling(ScopedWorkerFixture *f)
{
    VMSnapshotBudget *root=vm_snapshot_budget_create(16777216,4096,65536); assert(root);
    assert(vm_snapshot_budget_value_limits(root,1048576,32));
    VMWorkerChannels *r=vm_worker_channels_create(15,root,32,32,32); assert(r);
    size_t child_bytes=0;
    for(size_t i=0;i<32;i++) {
        VMChannelId id;
        VMChannelOptions configured={4194304,1048576,4096,65536,32};
        assert(vm_worker_channels_open(r,f->nat,1,configured,&id)==CHANNEL_OK);
        child_bytes+=vm_worker_queue_snapshot_workspace(queue(r,id));
    }
    size_t root_bytes=vm_snapshot_budget_workspace(root);
    assert(child_bytes<root_bytes);
    printf("32 channels: shared workspace=%zu child budget headers=%zu independent workspace comparison=%zu bytes\n",
           root_bytes,child_bytes,32*root_bytes);
    vm_worker_channels_destroy(r); vm_snapshot_budget_release(root);
}
static VMWorkerScope *started_owner(ScopedWorkerFixture *f)
{
    VM vm={.program=&f->program}; const char *error=NULL;
    VMScopedLimits limits={2,3,65536,16,256,UINT64_MAX};
    VMWorkerScope *s=vm_worker_scope_create(&vm,limits,SCOPE_ISOLATE,&error);
    assert(s && !error && !vm_worker_scope_channels(s));
    assert(vm_worker_scope_channel_limits(s,1,1,2));
    Value *input=scoped_fixture_value(f,false); assert(input); VMScopedTask body;
    assert(vm_worker_scope_start(s,&f->functions[0],input,NULL,0,&body)==SCOPED_OK);
    release(input); assert(!vm_worker_scope_channels(s));
    assert(!vm_worker_scope_channel_limits(s,2,2,2)); return s;
}
static void owner_lifetime(ScopedWorkerFixture *f,Value *value)
{
    for(size_t cancelled=0;cancelled<2;cancelled++) {
        VMWorkerScope *s=started_owner(f); VMChannelId id,extra;
        assert(vm_worker_scope_channel_open(s,f->nat,1,options(4096),&id)==CHANNEL_OK);
        assert(vm_worker_scope_channel_open(s,f->nat,1,options(4096),&extra)==CHANNEL_CAPACITY);
        VMWorkerChannels *r=vm_worker_scope_channels(s); assert(r);
        size_t before=vm_worker_scope_stats(s).snapshot_bytes;
        VMQueueTicket sent=send_value(r,id,value,QUEUE_COMMITTED);
        assert(vm_worker_scope_stats(s).snapshot_bytes>before);
        assert(vm_worker_queue_finish_send(queue(r,id),sent));
        Value *saved=receive(r,id);
        if(cancelled) vm_worker_scope_cancel(s);
        else assert(vm_worker_scope_pump(s,0,SCOPED_BODY_STEPS*2));
        assert(vm_worker_scope_status(s)==(cancelled?SCOPE_CANCELLED:SCOPE_SUCCEEDED));
        assert(vm_worker_channels_close(r,id)==CHANNEL_SCOPE_CLOSED);
        assert(vm_worker_scope_channel_open(s,f->nat,1,options(4096),&extra)==CHANNEL_SCOPE_CLOSED);
        vm_worker_scope_destroy(s);
        size_t answer=0; assert(pn_big_fits_size(&saved->as.integer,&answer) && answer==42); release(saved);
    }
}
#ifdef PANACK_TEST_INJECT
static void owner_allocation_failures(ScopedWorkerFixture *f)
{
    size_t attempts=0,baseline=fault_live(),bytes=fault_live_bytes();
    for(size_t failure=0;failure<=attempts;failure++) {
        fault_reset(0); VMWorkerScope *s=started_owner(f); VMChannelId id;
        fault_reset(failure);
        VMChannelStatus status=vm_worker_scope_channel_open(s,f->nat,1,options(4096),&id);
        if(!failure) { assert(status==CHANNEL_OK); attempts=fault_attempts(); }
        else {
            assert(fault_triggered() && status==CHANNEL_NO_MEMORY);
            assert(vm_worker_scope_status(s)==SCOPE_FAULT);
            assert(vm_worker_scope_stats(s).fault==SCOPED_FAULT_ALLOCATION);
        }
        fault_reset(0); vm_worker_scope_destroy(s);
        assert(fault_live()==baseline && fault_live_bytes()==bytes);
    }
    printf("scope channel allocation failures: %zu checked\n",attempts);
}
#endif
int main(void)
{
    endpoint_authority();
    ScopedWorkerFixture fixture; assert(scoped_fixture_init(&fixture));
    Value *wrapped=scoped_fixture_value(&fixture,false); assert(wrapped);
    Value *value=retain(wrapped->as.named.values[0]); release(wrapped);
    shared_quota_and_retirement(&fixture,value);
    closure_and_operation_pressure(&fixture,value); child_limits(&fixture,value);
    child_quota_and_cancel(&fixture,value); nested_budgets(&fixture,value); nested_channel_quotas(&fixture,value);
#ifdef PANACK_TEST_INJECT
    nested_budget_allocation_failures(&fixture,value);
#endif
    workspace_scaling(&fixture);
    owner_lifetime(&fixture,value);
#ifdef PANACK_TEST_INJECT
    owner_allocation_failures(&fixture);
    size_t baseline=fault_live(),bytes=fault_live_bytes();
    fault_reset(0); allocation_attempt(&fixture,value); size_t attempts=fault_attempts();
    for(size_t i=1;i<=attempts;i++) {
        fault_reset(i); allocation_attempt(&fixture,value); assert(fault_triggered());
        assert(fault_live()==baseline && fault_live_bytes()==bytes);
    }
    fault_reset(0); printf("channel allocation failures: %zu checked\n",attempts);
#endif
    release(value); scoped_fixture_destroy(&fixture);
#ifdef PANACK_TEST_INJECT
    assert(!fault_live() && !fault_live_bytes());
#endif
    puts("typed channel registry and shared quotas: ok"); return 0;
}

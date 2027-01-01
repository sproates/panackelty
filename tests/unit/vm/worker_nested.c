#ifdef NDEBUG
#undef NDEBUG
#endif
#include "scoped_worker_fixture.h"
#ifdef PANACK_TEST_INJECT
#include "fault_injection.h"
#endif
#include <assert.h>

static VMScopedLimits limits(size_t active,size_t records,uint64_t deadline)
{ return (VMScopedLimits){active,records,1048576,64,256,deadline}; }
static VMWorkerScope *root(ScopedWorkerFixture *f,size_t active,size_t records,size_t scopes,uint64_t deadline)
{
    VM vm={.program=&f->program}; const char *error=NULL;
    VMWorkerScope *s=vm_worker_scope_create(&vm,limits(active,records,deadline),SCOPE_ISOLATE,&error);
    assert(s && !error && vm_worker_scope_scope_limit(s,scopes)); return s;
}
static VMScopedTask task(ScopedWorkerFixture *f,VMWorkerScope *s,Value *value,size_t fn,bool body)
{
    VMSchemaHandle *types[]={f->nat,f->nat}; VMScopedTask out;
    VMScopedResult status=body?vm_worker_scope_start(s,&f->functions[fn],value,fn==1?types:NULL,fn==1?2:0,&out):
        vm_worker_scope_spawn(s,&f->functions[fn],value,fn==1?types:NULL,fn==1?2:0,&out);
    assert(status==SCOPED_OK); return out;
}
static VMWorkerScope *child(VMWorkerScope *s,VMScopedTask owner,uint64_t deadline)
{
    const char *error=NULL; VMWorkerScope *out=NULL;
    assert(vm_worker_scope_child(s,owner,limits(8,8,deadline),SCOPE_ISOLATE,&out,&error)==SCOPED_OK && out && !error);
    return out;
}
static void tree_lifecycle(ScopedWorkerFixture *f,Value *ok)
{
    VMWorkerScope *s=root(f,8,8,8,UINT64_MAX);
    VMScopedTask body=task(f,s,ok,0,true),owner=task(f,s,ok,2,false),peer=task(f,s,ok,2,false);
    VMWorkerScope *a=child(s,owner,UINT64_MAX); VMScopedTask a_body=task(f,a,ok,2,true);
    VMWorkerScope *b=child(a,a_body,UINT64_MAX); task(f,b,ok,2,true);
    VMWorkerScope *sibling=child(s,body,UINT64_MAX); task(f,sibling,ok,1,true);
    assert(vm_worker_scope_tree_stats(s).active==6 && vm_worker_scope_tree_stats(s).scopes==4);
    assert(!vm_worker_scope_pump(a,0,1));
    assert(vm_worker_scope_pump(s,0,16));
    assert(vm_worker_scope_status(sibling)==SCOPE_SUCCEEDED); /* Runnable sibling is not starved by loops. */
    Value *scope=NULL; assert(vm_worker_scope_capability(s,f->scope,&scope)==SCOPED_OK);
    assert(vm_worker_scope_check_capability(a,scope)==SCOPED_FOREIGN); release(scope);
    assert(vm_worker_scope_cancel_task(s,owner)==SCOPED_OK);
    assert(vm_worker_scope_status(a)==SCOPE_CANCELLED && vm_worker_scope_status(b)==SCOPE_CANCELLED);
    assert(vm_worker_scope_tree_stats(s).active==2); /* Root body and unrelated peer. */
    VMScopedJoin join; Value *value=NULL;
    assert(vm_worker_scope_join_begin(s,body,owner,&join)==SCOPED_OK);
    assert(vm_worker_scope_join_take(s,join,&value)==SCOPED_CANCELLED && !value);
    vm_worker_scope_destroy(a); vm_worker_scope_destroy(sibling);
    assert(vm_worker_scope_tree_stats(s).scopes==1);
    assert(vm_worker_scope_cancel_task(s,peer)==SCOPED_OK);
    assert(vm_worker_scope_pump(s,0,10000) && vm_worker_scope_status(s)==SCOPE_SUCCEEDED);
    vm_worker_scope_destroy(s);
}
static void retirement_and_capacity(ScopedWorkerFixture *f,Value *ok)
{
    VMWorkerScope *s=root(f,2,2,2,UINT64_MAX); VMScopedTask body=task(f,s,ok,0,true);
    for(size_t i=0;i<128;i++) {
        VMWorkerScope *a=child(s,body,UINT64_MAX),*refused=NULL; const char *error=NULL;
        assert(vm_worker_scope_child(s,body,limits(2,2,UINT64_MAX),SCOPE_ISOLATE,&refused,&error)==SCOPED_SCOPE_LIMIT && !refused);
        task(f,a,ok,1,true);
        assert(vm_worker_scope_pump(s,0,8) && vm_worker_scope_status(a)==SCOPE_SUCCEEDED);
        Value *saved=retain(vm_worker_scope_result(a)); assert(saved);
        vm_worker_scope_destroy(a);
        assert(vm_worker_scope_tree_stats(s).scopes==1 && vm_worker_scope_tree_stats(s).records==1);
        size_t n=0; assert(pn_big_fits_size(&saved->as.integer,&n) && n==42); release(saved);
    }
    vm_worker_scope_cancel(s); vm_worker_scope_destroy(s);
    s=root(f,3,3,4,UINT64_MAX); body=task(f,s,ok,0,true); task(f,s,ok,2,false);
    VMWorkerScope *a=child(s,body,UINT64_MAX); task(f,a,ok,1,true);
    VMScopedTask refused; VMSchemaHandle *types[]={f->nat,f->nat};
    assert(vm_worker_scope_spawn(s,&f->functions[1],ok,types,2,&refused)==SCOPED_ACTIVE_LIMIT);
    assert(vm_worker_scope_pump(s,0,8) && vm_worker_scope_status(a)==SCOPE_SUCCEEDED);
    assert(vm_worker_scope_spawn(s,&f->functions[1],ok,types,2,&refused)==SCOPED_RECORD_LIMIT);
    vm_worker_scope_destroy(a); task(f,s,ok,1,false);
    vm_worker_scope_destroy(s);
}
static void deadlines_and_isolation(ScopedWorkerFixture *f,Value *ok)
{
    for(size_t early=0;early<2;early++) {
        VMWorkerScope *s=root(f,8,8,8,10); VMScopedTask body=task(f,s,ok,2,true);
        VMWorkerScope *a=child(s,body,early?5:20); task(f,a,ok,2,true);
        VMWorkerScope *peer=child(s,body,20); task(f,peer,ok,2,true);
        assert(vm_worker_scope_pump(s,early?5:10,0));
        assert(vm_worker_scope_status(a)==SCOPE_DEADLINE);
        if(early) {
            assert(vm_worker_scope_status(s)==SCOPE_RUNNING && vm_worker_scope_status(peer)==SCOPE_RUNNING);
            assert(vm_worker_scope_tree_stats(s).active==2);
            assert(vm_worker_scope_pump(s,10,0));
        }
        assert(vm_worker_scope_status(s)==SCOPE_DEADLINE && vm_worker_scope_status(peer)==SCOPE_DEADLINE);
        assert(!vm_worker_scope_tree_stats(s).active); vm_worker_scope_destroy(s);
    }
    VMWorkerScope *s=root(f,8,8,8,UINT64_MAX); VMScopedTask body=task(f,s,ok,2,true);
    VMWorkerScope *a=child(s,body,UINT64_MAX); task(f,a,ok,3,true);
    assert(vm_worker_scope_pump(s,0,8));
    assert(vm_worker_scope_status(a)==SCOPE_FAULT && vm_worker_scope_status(s)==SCOPE_RUNNING);
    vm_worker_scope_destroy(s);
}
static void aggregate_channels_and_waits(ScopedWorkerFixture *f,Value *ok)
{
    VMWorkerScope *s=root(f,8,8,8,UINT64_MAX);
    assert(vm_worker_scope_channel_limits(s,2,2,8));
    VMScopedTask body=task(f,s,ok,2,true);
    VMWorkerScope *a=child(s,body,UINT64_MAX),*b=child(s,body,UINT64_MAX);
    task(f,a,ok,2,true); task(f,b,ok,2,true);
    VMChannelOptions options={4096,4096,16,256,4}; VMChannelId first,second,refused;
    assert(vm_worker_scope_channel_open(a,f->nat,1,options,&first)==CHANNEL_OK);
    assert(vm_worker_scope_channel_open(b,f->nat,1,options,&second)==CHANNEL_OK);
    assert(vm_worker_scope_channel_open(s,f->nat,1,options,&refused)==CHANNEL_CAPACITY);
    assert(vm_worker_scope_tree_stats(s).channels==2 && vm_worker_scope_tree_stats(s).capacity==2);
    assert(vm_worker_channels_close(vm_worker_scope_channels(a),first)==CHANNEL_OK);
    assert(vm_worker_channels_release(vm_worker_scope_channels(a),first)==CHANNEL_OK);
    assert(vm_worker_scope_channel_open(s,f->nat,1,options,&first)==CHANNEL_OK);
    VMQueueStatus sent; VMQueueTicket ticket;
    assert(vm_worker_channels_send(vm_worker_scope_channels(s),first,ok->as.named.values[0],&sent,&ticket)==CHANNEL_OK && sent==QUEUE_COMMITTED);
    VMWorkerQueue *queue=NULL; assert(vm_worker_channels_resolve(vm_worker_scope_channels(s),first,&queue)==CHANNEL_OK);
    assert(vm_worker_queue_finish_send(queue,ticket));
    vm_worker_scope_cancel(a);
    VMQueueTicket receiver,message; Value *received=NULL;
    assert(vm_worker_queue_receive(queue,&receiver)==QUEUE_RECEIVED);
    assert(vm_worker_queue_receive_status(queue,receiver,&message)==QUEUE_RECEIVED);
    assert(vm_worker_queue_value(queue,message,&received));
    size_t n=0; assert(pn_big_fits_size(&received->as.integer,&n) && n==42);
    assert(vm_worker_queue_finish_receive(queue,receiver) && vm_worker_queue_release(queue,message));
    assert(vm_worker_scope_status(b)==SCOPE_RUNNING && vm_worker_scope_status(s)==SCOPE_RUNNING);
    vm_worker_scope_destroy(s);

    s=root(f,4,4,4,UINT64_MAX); assert(vm_worker_scope_channel_limits(s,2,2,1));
    body=task(f,s,ok,2,true); a=child(s,body,UINT64_MAX);
    const char *error=NULL; b=NULL;
    assert(vm_worker_scope_child(s,body,limits(4,4,UINT64_MAX),SCOPE_ISOLATE,&b,&error)==SCOPED_OPERATION_LIMIT && !b);
    assert(vm_worker_scope_tree_stats(s).operations==1);
    vm_worker_scope_destroy(a);
    a=child(s,body,UINT64_MAX); assert(vm_worker_scope_tree_stats(s).operations==1);
    vm_worker_scope_destroy(s);
}
static void narrower_ancestor(ScopedWorkerFixture *f,Value *ok)
{
    VMWorkerScope *s=root(f,8,8,8,UINT64_MAX),*a=NULL,*b=NULL,*refused=NULL; const char *error=NULL;
    VMScopedTask body=task(f,s,ok,2,true);
    assert(vm_worker_scope_child(s,body,limits(2,2,UINT64_MAX),SCOPE_ISOLATE,&a,&error)==SCOPED_OK);
    assert(vm_worker_scope_scope_limit(a,2));
    VMScopedTask inner=task(f,a,ok,2,true);
    b=child(a,inner,UINT64_MAX); VMScopedTask last=task(f,b,ok,2,true),ignored;
    assert(vm_worker_scope_tree_stats(s).active==3); /* Root still has five spare slots. */
    assert(vm_worker_scope_spawn(b,&f->functions[2],ok,NULL,0,&ignored)==SCOPED_ACTIVE_LIMIT);
    assert(vm_worker_scope_child(b,last,limits(8,8,UINT64_MAX),SCOPE_ISOLATE,&refused,&error)==SCOPED_SCOPE_LIMIT);
    vm_worker_scope_destroy(s);
}

static void bounds_and_claims(ScopedWorkerFixture *f,Value *ok)
{
    VMWorkerScope *s=root(f,64,64,64,UINT64_MAX);
    assert(!vm_worker_scope_scope_limit(s,0) && !vm_worker_scope_scope_limit(s,65));
    VMScopedTask owner=task(f,s,ok,2,true),root_body=owner;
    VMWorkerScope *last=s;
    for(size_t i=1;i<64;i++) {
        const char *error=NULL; VMWorkerScope *next=NULL;
        assert(vm_worker_scope_child(last,owner,limits(64,64,UINT64_MAX),SCOPE_ISOLATE,&next,&error)==SCOPED_OK);
        assert(vm_worker_scope_scope_limit(next,64));
        owner=task(f,next,ok,2,true); last=next;
    }
    VMWorkerScope *refused=NULL; const char *error=NULL;
    assert(vm_worker_scope_tree_stats(s).scopes==64 && vm_worker_scope_tree_stats(s).active==64);
    assert(vm_worker_scope_child(last,owner,limits(64,64,UINT64_MAX),SCOPE_ISOLATE,&refused,&error)==SCOPED_SCOPE_LIMIT);
    assert(vm_worker_scope_pump(s,0,128));
    assert(vm_worker_scope_cancel_task(s,root_body)==SCOPED_OK);
    assert(vm_worker_scope_status(s)==SCOPE_CANCELLED && !vm_worker_scope_tree_stats(s).active);
    vm_worker_scope_destroy(s);

    s=root(f,3,3,3,UINT64_MAX); assert(vm_worker_scope_channel_limits(s,2,2,1));
    owner=task(f,s,ok,0,true); VMScopedTask target=task(f,s,ok,1,false),foreign=owner;
    foreign.owner++;
    assert(vm_worker_scope_child(s,foreign,limits(3,3,UINT64_MAX),SCOPE_ISOLATE,&refused,&error)==SCOPED_FOREIGN);
    VMScopedJoin join; Value *result=NULL;
    assert(vm_worker_scope_join_begin(s,owner,target,&join)==SCOPED_WAITING);
    assert(vm_worker_scope_pump(s,0,8));
    assert(vm_worker_scope_tree_stats(s).operations==1);
    assert(vm_worker_scope_child(s,owner,limits(3,3,UINT64_MAX),SCOPE_ISOLATE,&refused,&error)==SCOPED_OPERATION_LIMIT);
    assert(vm_worker_scope_join_take(s,join,&result)==SCOPED_OK); release(result);
    assert(!vm_worker_scope_tree_stats(s).operations);
    assert(vm_worker_scope_child(s,target,limits(3,3,UINT64_MAX),SCOPE_ISOLATE,&refused,&error)==SCOPED_ALREADY_JOINED);
    last=child(s,owner,UINT64_MAX); task(f,last,ok,2,true);
    vm_worker_scope_cancel(s); assert(vm_worker_scope_status(last)==SCOPE_CANCELLED);
    vm_worker_scope_destroy(s);
}

#ifdef PANACK_TEST_INJECT
static bool allocation_attempt(ScopedWorkerFixture *f,Value *ok)
{
    VM vm={.program=&f->program}; const char *error=NULL;
    VMWorkerScope *s=vm_worker_scope_create(&vm,limits(8,8,UINT64_MAX),SCOPE_ISOLATE,&error),*a=NULL,*b=NULL;
    bool completed=false; VMScopedTask body,inner;
    if(!s) return false;
    if(vm_worker_scope_start(s,&f->functions[0],ok,NULL,0,&body)!=SCOPED_OK) goto done;
    if(vm_worker_scope_child(s,body,limits(8,8,UINT64_MAX),SCOPE_ISOLATE,&a,&error)!=SCOPED_OK) goto done;
    if(vm_worker_scope_start(a,&f->functions[0],ok,NULL,0,&inner)!=SCOPED_OK) goto done;
    if(vm_worker_scope_child(a,inner,limits(8,8,UINT64_MAX),SCOPE_ISOLATE,&b,&error)!=SCOPED_OK) goto done;
    if(vm_worker_scope_start(b,&f->functions[0],ok,NULL,0,&inner)!=SCOPED_OK) goto done;
    if(!vm_worker_scope_pump(s,0,16)) goto done;
    vm_worker_scope_cancel_task(s,body);
    completed=true;
 done:
    vm_worker_scope_destroy(s); return completed;
}
static void allocation_failures(ScopedWorkerFixture *f,Value *ok)
{
    size_t baseline=fault_live(),bytes=fault_live_bytes(); bool completed=false;
    for(size_t fail=1;fail<2048;fail++) {
        fault_reset(fail); bool success=allocation_attempt(f,ok),injected=fault_triggered();
        assert(fault_live()==baseline && fault_live_bytes()==bytes);
        assert(success || injected);
        if(!injected) { completed=true; printf("nested owner allocation sites: %zu\n",fail-1); break; }
    }
    fault_reset(0); assert(completed);
}
#endif
int main(void)
{
    ScopedWorkerFixture f; assert(scoped_fixture_init(&f)); Value *ok=scoped_fixture_value(&f,false); assert(ok);
    tree_lifecycle(&f,ok); retirement_and_capacity(&f,ok); deadlines_and_isolation(&f,ok); aggregate_channels_and_waits(&f,ok); bounds_and_claims(&f,ok); narrower_ancestor(&f,ok);
#ifdef PANACK_TEST_INJECT
    allocation_failures(&f,ok);
#endif
    release(ok); scoped_fixture_destroy(&f);
#ifdef PANACK_TEST_INJECT
    assert(!fault_live() && !fault_live_bytes());
#endif
    puts("nested owner contracts: ok"); return 0;
}

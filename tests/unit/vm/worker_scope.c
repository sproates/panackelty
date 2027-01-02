#ifdef NDEBUG
#undef NDEBUG
#endif
#include "scoped_worker_fixture.h"
#include "typed_native.h"
#include "decode.h"
#include "render.h"
#include "scoped_preview.h"
#include <stdlib.h>
#include <assert.h>

static VMScopedLimits limits(size_t active, size_t records)
{ return (VMScopedLimits){active, records, 1048576, 64, 256, UINT64_MAX}; }
static VMWorkerScope *owner(ScopedWorkerFixture *f, VMScopedPolicy policy, VMScopedLimits capacity)
{
    const char *error=NULL; VM vm={.program=&f->program};
    VMWorkerScope *s=vm_worker_scope_create(&vm,capacity,policy,&error);
    assert(s && !error); return s;
}
static VMScopedTask start(ScopedWorkerFixture *f, VMWorkerScope *s, Value *value)
{
    VMScopedTask body;
    assert(vm_worker_scope_start(s,&f->functions[0],value,NULL,0,&body)==SCOPED_OK);
    return body;
}
static VMScopedTask child(ScopedWorkerFixture *f, VMWorkerScope *s, Value *value)
{
    VMSchemaHandle *types[]={f->nat,f->nat}; VMScopedTask task;
    assert(vm_worker_scope_spawn(s,&f->functions[1],value,types,2,&task)==SCOPED_OK);
    return task;
}
static void reuse_and_join(ScopedWorkerFixture *f, Value *ok)
{
    VMWorkerScope *s=owner(f,SCOPE_ISOLATE,limits(2,3));
    VMScopedTask body=start(f,s,ok), previous={0};
    for(size_t i=0;i<512;i++) {
        VMScopedTask task=child(f,s,ok);
        assert(task.slot==2 && task.generation==i+1);
        VMScopedJoin claim, duplicate; Value *value=NULL;
        assert(vm_worker_scope_join_begin(s,body,task,&claim)==SCOPED_WAITING);
        assert(vm_worker_scope_join_begin(s,body,task,&duplicate)==SCOPED_ALREADY_JOINED);
        assert(vm_worker_scope_join_take(s,claim,&value)==SCOPED_WAITING && !value);
        assert(vm_worker_scope_pump(s,0,4));
        assert(vm_worker_scope_stats(s).active==1);
        assert(vm_worker_scope_join_take(s,claim,&value)==SCOPED_OK && value);
        assert(value!=ok->as.named.values[0]); /* Data crosses an actual snapshot boundary. */
        release(value);
        assert(vm_worker_scope_join_take(s,claim,&value)==SCOPED_ALREADY_JOINED && !value);
        if(previous.slot) assert(vm_worker_scope_cancel_task(s,previous)==SCOPED_ALREADY_JOINED);
        previous=task;
    }
    assert(vm_worker_scope_pump(s,0,SCOPED_BODY_STEPS*2));
    assert(vm_worker_scope_status(s)==SCOPE_SUCCEEDED);
    Value *saved=retain(vm_worker_scope_result(s)); assert(saved && saved->kind==V_NAT);
    assert(vm_worker_scope_cancel_task(s,previous)==SCOPED_CLOSED);
    vm_worker_scope_destroy(s);
    size_t n=0; assert(pn_big_fits_size(&saved->as.integer,&n) && n==42); release(saved);
}
static void limits_and_identity(ScopedWorkerFixture *f, Value *ok)
{
    VMWorkerScope *s=owner(f,SCOPE_ISOLATE,limits(2,3)), *other=owner(f,SCOPE_ISOLATE,limits(2,3));
    VMScopedTask body=start(f,s,ok), foreign=start(f,other,ok), first=child(f,s,ok), ignored;
    VMSchemaHandle *types[]={f->nat,f->nat};
    assert(vm_worker_scope_spawn(s,&f->functions[1],ok,types,2,&ignored)==SCOPED_ACTIVE_LIMIT);
    VMScopedJoin claim;
    assert(vm_worker_scope_join_begin(s,body,body,&claim)==SCOPED_SELF_JOIN);
    assert(vm_worker_scope_join_begin(s,foreign,first,&claim)==SCOPED_FOREIGN);
    assert(vm_worker_scope_pump(s,0,4));
    VMScopedTask second=child(f,s,ok);
    assert(vm_worker_scope_pump(s,0,4));
    assert(vm_worker_scope_stats(s).active==1 && vm_worker_scope_stats(s).records==3);
    assert(vm_worker_scope_spawn(s,&f->functions[1],ok,types,2,&ignored)==SCOPED_RECORD_LIMIT);
    assert(vm_worker_scope_join_begin(s,body,first,&claim)==SCOPED_OK);
    Value *value=NULL; assert(vm_worker_scope_join_take(s,claim,&value)==SCOPED_OK); release(value);
    VMScopedTask reused=child(f,s,ok); assert(reused.slot==first.slot && reused.generation!=first.generation);
    assert(vm_worker_scope_join_begin(s,body,first,&claim)==SCOPED_ALREADY_JOINED);
    assert(vm_worker_scope_cancel_task(s,reused)==SCOPED_OK);
    assert(vm_worker_scope_cancel_task(s,reused)==SCOPED_OK);
    assert(vm_worker_scope_join_begin(s,body,reused,&claim)==SCOPED_OK);
    assert(vm_worker_scope_join_take(s,claim,&value)==SCOPED_CANCELLED && !value);
    assert(vm_worker_scope_join_begin(s,body,second,&claim)==SCOPED_OK);
    assert(vm_worker_scope_join_take(s,claim,&value)==SCOPED_OK); release(value);
    vm_worker_scope_cancel(s); assert(vm_worker_scope_status(s)==SCOPE_CANCELLED);
    vm_worker_scope_destroy(other); vm_worker_scope_destroy(s);
}
static void cancellation_commit_order(ScopedWorkerFixture *f, Value *ok)
{
    for(size_t committed=0; committed<2; committed++) {
        VMWorkerScope *s=owner(f,SCOPE_ISOLATE,limits(2,3));
        VMScopedTask body=start(f,s,ok), task=child(f,s,ok);
        if(committed) {
            size_t steps=0;
            while(vm_worker_scope_stats(s).active==2) {
                assert(vm_worker_scope_pump(s,0,1)); assert(++steps<32);
            }
        }
        assert(vm_worker_scope_cancel_task(s,task)==SCOPED_OK);
        VMScopedJoin claim; Value *value=NULL;
        assert(vm_worker_scope_join_begin(s,body,task,&claim)==SCOPED_OK);
        assert(vm_worker_scope_join_take(s,claim,&value)==(committed?SCOPED_OK:SCOPED_CANCELLED));
        assert((value!=NULL)==(committed!=0)); release(value);
        vm_worker_scope_cancel(s); assert(!vm_worker_scope_stats(s).active);
        vm_worker_scope_destroy(s);
    }
}
static void supervision(ScopedWorkerFixture *f, Value *ok, Value *error)
{
    for(size_t mode=0;mode<6;mode++) {
        VMWorkerScope *s=owner(f,mode==0?SCOPE_CANCEL_ON_ERROR:SCOPE_ISOLATE,limits(3,4));
        VMScopedTask body=start(f,s,mode==3?error:ok), task=child(f,s,error), peer={0};
        VMScopedJoin claim;
        if(mode==0 || mode==3) assert(vm_worker_scope_spawn(s,&f->functions[2],ok,NULL,0,&peer)==SCOPED_OK);
        if(mode==1 || mode==4) assert(vm_worker_scope_join_begin(s,body,task,&claim)==SCOPED_WAITING);
        if(mode==5) {
            assert(vm_worker_scope_spawn(s,&f->functions[2],ok,NULL,0,&peer)==SCOPED_OK);
            assert(vm_worker_scope_join_begin(s,peer,task,&claim)==SCOPED_WAITING);
            assert(vm_worker_scope_cancel_task(s,peer)==SCOPED_OK);
        }
        assert(vm_worker_scope_pump(s,0,8));
        if(mode==1) {
            Value *failed=NULL; assert(vm_worker_scope_join_take(s,claim,&failed)==SCOPED_FAILED);
            assert(failed && failed->kind==V_NAT); release(failed);
        }
        if(mode==5) { Value *failed=NULL; assert(vm_worker_scope_join_take(s,claim,&failed)==SCOPED_INVALID && !failed); }
        assert(vm_worker_scope_pump(s,0,SCOPED_BODY_STEPS*3));
        VMScopedStatus expected=mode==0?SCOPE_TASK_FAILED:mode==1?SCOPE_SUCCEEDED:mode==3?SCOPE_BODY_FAILED:SCOPE_UNOBSERVED_FAILURE;
        assert(vm_worker_scope_status(s)==expected && vm_worker_scope_stats(s).active==0);
        assert(vm_worker_scope_stats(s).failed==1);
        assert(vm_worker_scope_stats(s).unobserved==(mode==1?0:1));
        vm_worker_scope_destroy(s);
    }
}
static void deadlines_faults_and_rejection(ScopedWorkerFixture *f, Value *ok)
{
    for(size_t mode=0;mode<3;mode++) {
        VMScopedLimits capacity=limits(2,3); if(mode==0) capacity.deadline=2;
        VMWorkerScope *s=owner(f,SCOPE_ISOLATE,capacity); start(f,s,ok);
        VMScopedTask task;
        assert(vm_worker_scope_spawn(s,&f->functions[mode==1?3:2],ok,NULL,0,&task)==SCOPED_OK);
        assert(vm_worker_scope_pump(s,mode==0?2:0,mode==2?0:8));
        if(mode==2) { vm_worker_scope_cancel(s); vm_worker_scope_cancel(s); }
        assert(vm_worker_scope_status(s)==(mode==0?SCOPE_DEADLINE:mode==1?SCOPE_FAULT:SCOPE_CANCELLED));
        assert(vm_worker_scope_stats(s).active==0); vm_worker_scope_destroy(s);
    }
    VMWorkerScope *s=owner(f,SCOPE_ISOLATE,limits(2,3)); VMScopedTask body, task;
    Value *wrong=value_size(42);
    assert(vm_worker_scope_start(s,&f->functions[0],wrong,NULL,0,&body)==SCOPED_TRANSFER);
    assert(vm_worker_scope_stats(s).records==0);
    body=start(f,s,ok);
    assert(vm_worker_scope_spawn(s,&f->functions[1],ok,NULL,0,&task)==SCOPED_INVALID_HANDLER);
    VMSchemaHandle *wrong_types[]={f->str,f->nat};
    assert(vm_worker_scope_spawn(s,&f->functions[1],ok,wrong_types,2,&task)==SCOPED_TRANSFER);
    assert(vm_worker_scope_stats(s).active==1 && vm_worker_scope_stats(s).records==1);
    assert(vm_worker_scope_pump(s,2,0));
    assert(!vm_worker_scope_pump(s,1,1));
    release(wrong); vm_worker_scope_destroy(s);
}
static void transfer_limits_and_draining(ScopedWorkerFixture *f, Value *ok)
{
    for (size_t mode=0;mode<3;mode++) {
        VMScopedLimits capacity=limits(2,3);
        if(mode==0) capacity.snapshot_bytes=1;
        if(mode==1) capacity.value_nodes=1;
        if(mode==2) capacity.value_work=1;
        VMWorkerScope *s=owner(f,SCOPE_ISOLATE,capacity); VMScopedTask body;
        assert(vm_worker_scope_start(s,&f->functions[0],ok,NULL,0,&body)==SCOPED_TRANSFER);
        assert(vm_worker_scope_status(s)==SCOPE_NEW && !vm_worker_scope_stats(s).snapshot_bytes);
        assert(!vm_worker_scope_stats(s).active && !vm_worker_scope_stats(s).records);
        vm_worker_scope_destroy(s);
    }
    VM vm={.program=&f->program}; const char *error=NULL;
    VMScopedLimits invalid=limits(0,1);
    assert(!vm_worker_scope_create(&vm,invalid,SCOPE_ISOLATE,&error) && error);
    invalid=limits(2,1);
    assert(!vm_worker_scope_create(&vm,invalid,SCOPE_ISOLATE,&error) && error);
    invalid=limits(1,SIZE_MAX);
    assert(!vm_worker_scope_create(&vm,invalid,SCOPE_ISOLATE,&error) && error);
    assert(!vm_worker_scope_create(&vm,limits(1,1),(VMScopedPolicy)99,&error) && error);
    VMWorkerScope *s=owner(f,SCOPE_ISOLATE,limits(2,4)); start(f,s,ok);
    VMScopedTask running;
    assert(vm_worker_scope_spawn(s,&f->functions[2],ok,NULL,0,&running)==SCOPED_OK);
    assert(vm_worker_scope_pump(s,0,SCOPED_BODY_STEPS*3));
    assert(vm_worker_scope_status(s)==SCOPE_DRAINING && vm_worker_scope_stats(s).active==1);
    VMScopedTask late=child(f,s,ok); VMScopedJoin claim;
    assert(vm_worker_scope_join_begin(s,running,late,&claim)==SCOPED_WAITING);
    assert(vm_worker_scope_pump(s,0,8));
    Value *value=NULL; assert(vm_worker_scope_join_take(s,claim,&value)==SCOPED_OK); release(value);
    assert(vm_worker_scope_cancel_task(s,running)==SCOPED_OK);
    assert(vm_worker_scope_status(s)==SCOPE_SUCCEEDED);
    vm_worker_scope_destroy(s);
}
/* Capabilities remain opaque after their native owner disappears. Their schema
 * is independent of source record names; authority still requires owner lookup. */
static void owner_capability_contracts(ScopedWorkerFixture *f, Value *ok)
{
    VMWorkerScope *s=owner(f,SCOPE_ISOLATE,limits(2,3)), *other=owner(f,SCOPE_ISOLATE,limits(2,3));
    Value *scope=NULL,*task=NULL,*invalid=NULL;
    VMScopedTask body=start(f,s,ok), target=child(f,s,ok), decoded;
    assert(vm_worker_scope_capability(s,f->scope,&scope)==SCOPED_OK);
    assert(vm_worker_scope_check_capability(s,scope)==SCOPED_OK);
    assert(vm_worker_scope_check_capability(other,scope)==SCOPED_FOREIGN);
    assert(vm_worker_scope_task_capability(s,target,f->task,&task)==SCOPED_OK);
    assert(vm_worker_scope_task_capability(s,body,f->task,&invalid)==SCOPED_INVALID && !invalid);
    assert(vm_worker_scope_task_capability(s,target,f->wrong_task,&invalid)==SCOPED_INVALID && !invalid);
    assert(vm_worker_scope_task_identity(s,scope,&decoded)==SCOPED_INVALID);
    assert(vm_worker_scope_check_capability(s,task)==SCOPED_INVALID);
    assert(vm_worker_scope_task_identity(other,task,&decoded)==SCOPED_FOREIGN);
    assert(vm_worker_scope_task_identity(s,task,&decoded)==SCOPED_OK && decoded.owner==target.owner &&
        decoded.generation==target.generation && decoded.slot==target.slot);
    assert(vm_worker_scope_cancel_task(s,decoded)==SCOPED_OK);
    assert(vm_worker_scope_task_identity(s,task,&decoded)==SCOPED_OK);
    VMScopedJoin claim; assert(vm_worker_scope_join_begin(s,body,decoded,&claim)==SCOPED_OK);
    Value *payload=NULL; assert(vm_worker_scope_join_take(s,claim,&payload)==SCOPED_CANCELLED && !payload);
    assert(vm_worker_scope_task_identity(s,task,&decoded)==SCOPED_ALREADY_JOINED);
    VMScopedTask reused=child(f,s,ok); assert(reused.slot==target.slot && reused.generation!=target.generation);
    assert(vm_worker_scope_task_identity(s,task,&decoded)==SCOPED_ALREADY_JOINED);
    vm_worker_scope_cancel(s);
    assert(vm_worker_scope_task_identity(s,task,&decoded)==SCOPED_CLOSED);
    assert(vm_worker_scope_check_capability(s,scope)==SCOPED_CLOSED);
    vm_worker_scope_destroy(s); vm_worker_scope_destroy(other);
    assert(task->as.scoped.owner==target.owner); release(scope); release(task);
}

static void capability_contracts(void)
{
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_SCOPED,SCHEMA_SCOPE,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_SCOPED,SCHEMA_TASK,VM_SCHEMA_CLOSED,0,2},
        {SCHEMA_SCOPED,SCHEMA_TASK,VM_SCHEMA_CLOSED,2,2},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,4,1},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,0}};
    uint32_t args[]={0,1,1,0,3}, binders[]={0};
    VMSchemaRecord record={SCHEMA_TOOLCHAIN,"","","workers.panack","Scope",0,0,0,true};
    VMSchemaInput input={&record,1,types,7,args,5,NULL,0,binders,1};
    VMSchemaBudget *budget=vm_schema_budget_create(SIZE_MAX); assert(budget);
    VMSchemaStatus status;
    VMSchemaOwner *owner=vm_schema_owner_create(budget,&input,&status); assert(owner && status==SCHEMA_OK);
    VMSchemaHandle *scope=NULL,*task=NULL,*other=NULL,*array=NULL,*nominal=NULL;
    assert(vm_schema_resolve(owner,2,VM_SCHEMA_CLOSED,NULL,0,&scope)==SCHEMA_OK);
    assert(vm_schema_resolve(owner,3,VM_SCHEMA_CLOSED,NULL,0,&task)==SCHEMA_OK);
    assert(vm_schema_resolve(owner,4,VM_SCHEMA_CLOSED,NULL,0,&other)==SCHEMA_OK);
    assert(vm_schema_resolve(owner,5,VM_SCHEMA_CLOSED,NULL,0,&array)==SCHEMA_OK);
    assert(vm_schema_resolve(owner,6,VM_SCHEMA_CLOSED,NULL,0,&nominal)==SCHEMA_OK);
    Value *s=NULL,*t=NULL,*wrong=NULL,*copy=NULL;
    assert(vm_schema_scoped_create(scope,7,0,1,&s)==SCHEMA_OK);
    assert(vm_schema_scoped_create(task,7,2,1,&t)==SCHEMA_OK);
    assert(vm_schema_scoped_create(scope,7,1,1,&wrong)==SCHEMA_INVALID && !wrong);
    assert(vm_schema_scoped_create(task,7,0,1,&wrong)==SCHEMA_INVALID && !wrong);
    assert(vm_schema_scoped_create(task,0,2,1,&wrong)==SCHEMA_INVALID && !wrong);
    assert(vm_schema_scoped_create(task,7,2,0,&wrong)==SCHEMA_INVALID && !wrong);
    assert(vm_schema_scoped_create(nominal,7,0,1,&wrong)==SCHEMA_INVALID && !wrong);
    Buffer rendered={0};
    assert(render(&rendered,s,false) && !strcmp(rendered.data,"<Scope>")); free(rendered.data);
    rendered=(Buffer){0}; assert(render(&rendered,t,false) && !strcmp(rendered.data,"<Task>")); free(rendered.data);
    bool matches=false;
    assert(vm_schema_runtime_check(scope,s,&matches)==SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(task,t,&matches)==SCHEMA_OK && matches);
    assert(vm_schema_runtime_check(other,t,&matches)==SCHEMA_OK && !matches);
    assert(vm_schema_runtime_check(scope,t,&matches)==SCHEMA_OK && !matches);
    assert(vm_schema_record_create(nominal,NULL,0,&wrong)==SCHEMA_OK);
    assert(vm_schema_runtime_check(scope,wrong,&matches)==SCHEMA_OK && !matches);
    release(wrong); wrong=NULL;
    assert(s->key_forbidden && s->worker_endpoint_contained && t->key_forbidden && t->worker_endpoint_contained);
    assert(value_state_payload_check(s)==CAPTURE_REJECTED);
    assert(value_equal(t,t)==VALUE_EQUALITY_ERROR);
    assert(!vm_schema_snapshot_eligible(scope) && !vm_schema_snapshot_eligible(task) && !vm_schema_snapshot_eligible(array));
    assert(vm_schema_scoped_snapshot_eligible(scope) && vm_schema_scoped_snapshot_eligible(array));
    VMSnapshotBudget *snapshots=vm_snapshot_budget_create(65536,16,256); assert(snapshots);
    assert(vm_snapshot_create(snapshots,task,t,&copy)==SNAPSHOT_INVALID && !copy);
    assert(vm_snapshot_create_scoped(snapshots,task,t,8,&copy)==SNAPSHOT_INVALID && !copy);
    assert(vm_snapshot_create_scoped(snapshots,task,t,0,&copy)==SNAPSHOT_INVALID && !copy);
    assert(!vm_snapshot_budget_used(snapshots));
    assert(vm_snapshot_create_scoped(snapshots,task,t,7,&copy)==SNAPSHOT_OK && copy!=t);
    assert(copy->as.scoped.owner==7 && copy->as.scoped.slot==2 && copy->as.scoped.generation==1);
    assert(copy->key_forbidden && copy->worker_endpoint_contained);
    release(copy); copy=NULL;
    Value *items[]={t}; Value *values=value_sequence(V_ARRAY,items,1); assert(values);
    assert(vm_snapshot_create_scoped(snapshots,array,values,7,&copy)==SNAPSHOT_OK);
    assert(copy->as.sequence.items[0]!=t && copy->worker_endpoint_contained && copy->key_forbidden);
    assert(value_state_payload_check(copy)==CAPTURE_REJECTED);
    assert(vm_snapshot_create(snapshots,array,copy,&wrong)==SNAPSHOT_INVALID && !wrong);
    release(copy); copy=NULL;
    t->as.scoped.owner=8;
    assert(vm_snapshot_create_scoped(snapshots,array,values,7,&copy)==SNAPSHOT_INVALID && !copy);
    t->as.scoped.owner=7; t->as.scoped.slot=0;
    assert(vm_schema_runtime_check(task,t,&matches)==SCHEMA_OK && !matches);
    assert(vm_snapshot_create_scoped(snapshots,array,values,7,&copy)==SNAPSHOT_INVALID && !copy);
    t->as.scoped.slot=2;
    assert(!vm_snapshot_budget_used(snapshots));
    release(values); release(t);
    vm_schema_handle_release(scope); vm_schema_handle_release(task); vm_schema_handle_release(other);
    vm_schema_handle_release(array); vm_schema_handle_release(nominal);
    vm_schema_owner_release(owner);
    vm_schema_budget_release(budget);
    assert(s->as.scoped.owner==7); release(s);
    vm_snapshot_budget_release(snapshots);
    /* Invalid family/arity are rejected before any capability can be minted. */
    for(size_t i=0;i<3;i++) {
        budget=vm_schema_budget_create(SIZE_MAX); assert(budget);
        types[2].target=i==0?2:SCHEMA_SCOPE;
        types[2].argument_count=i==1?1:0;
        types[3].argument_count=i==2?1:2;
        owner=vm_schema_owner_create(budget,&input,&status);
        assert(!owner && status==SCHEMA_INVALID); vm_schema_budget_release(budget);
    }
}

static void preview_contracts(void)
{
    Value *values[]={value_size(0),value_size(1234567890123ULL),
        value_data(V_STR,(const uint8_t *)"aé中z",7),value_data(V_BYTES,(const uint8_t *)"abc",3)};
    char output[128]; bool cut;
    for(size_t i=0;i<sizeof(values)/sizeof(values[0]);i++) {
        Buffer expected={0}; assert(values[i] && render(&expected,values[i],false));
        size_t length=vm_scoped_preview(values[i],output,sizeof(output)-1,&cut);
        assert(!cut && length==expected.length && !strcmp(output,expected.data));
        free(expected.data);
    }
    assert(vm_scoped_preview(values[2],output,2,&cut)==1 && cut && !strcmp(output,"a"));
    assert(vm_scoped_preview(values[2],output,5,&cut)==3 && cut && !strcmp(output,"aé"));
    assert(vm_scoped_preview(values[1],output,4,&cut)==4 && cut && !strcmp(output,"1234"));
    assert(vm_scoped_preview(values[0],output,0,&cut)==0 && cut);
    for(size_t i=0;i<sizeof(values)/sizeof(values[0]);i++) release(values[i]);
}

void worker_scope_contracts(void)
{
    preview_contracts();
    capability_contracts();
    ScopedWorkerFixture f; assert(scoped_fixture_init(&f));
    Value *ok=scoped_fixture_value(&f,false), *error=scoped_fixture_value(&f,true); assert(ok && error);
    const char *version_error=NULL;
    f.program.typed_version=10; assert(!verify(&f.program,&version_error));
    f.program.typed_version=11; assert(verify(&f.program,&version_error));
    owner_capability_contracts(&f,ok);
    transfer_limits_and_draining(&f,ok);
    reuse_and_join(&f,ok); limits_and_identity(&f,ok); cancellation_commit_order(&f,ok);
    supervision(&f,ok,error); deadlines_faults_and_rejection(&f,ok);
    release(ok); release(error); scoped_fixture_destroy(&f);
}

/* Replay compiler-produced bytecode without source access. The native owner is
 * deliberately explicit until the public scope operation is connected. */
void worker_scope_artifact(const char *path)
{
    FILE *file=fopen(path,"rb"); assert(file && !fseek(file,0,SEEK_END));
    long size=ftell(file); assert(size>0 && !fseek(file,0,SEEK_SET));
    uint8_t *bytes=malloc((size_t)size); assert(bytes);
    assert(fread(bytes,1,(size_t)size,file)==(size_t)size && !fclose(file));
    Program program={0}; const char *error=NULL;
    assert(decode(bytes,(size_t)size,&program,&error)); free(bytes);
    assert(verify(&program,&error));
    Function *body=NULL,*echo=NULL,*unsupported=NULL;
    for(size_t i=0;i<program.count;i++) {
        if(strstr(program.functions[i].name,"coordinator")) { assert(!body); body=&program.functions[i]; }
        if(strstr(program.functions[i].name,"echo")) { assert(!echo); echo=&program.functions[i]; }
        if(strstr(program.functions[i].name,"unsupported")) { assert(!unsupported); unsupported=&program.functions[i]; }
    }
    assert(body && echo && unsupported);
    VMSchemaCall *call=NULL;
    assert(vm_schema_call_create(program.schema_owner,(uint32_t)(body-program.functions),NULL,0,&call)==SCHEMA_OK);
    VMSchemaHandle *result=vm_schema_call_parameter(call,0), *nat=vm_schema_handle_argument(result,0);
    Value *number=value_size(42), *context=NULL;
    assert(number && vm_schema_variant_create(result,0,&number,1,&context)==SCHEMA_OK); release(number);
    VM vm={.program=&program}; VMScopedTask coordinator, task;
    VMWorkerScope *scope=vm_worker_scope_create(&vm,limits(2,3),SCOPE_ISOLATE,&error); assert(scope);
    assert(vm_worker_scope_start(scope,body,context,NULL,0,&coordinator)==SCOPED_OK);
    VMSchemaHandle *types[]={nat,nat};
    assert(vm_worker_scope_spawn(scope,echo,context,types,2,&task)==SCOPED_OK);
    vm_schema_call_release(call);
    VMScopedJoin claim; assert(vm_worker_scope_join_begin(scope,coordinator,task,&claim)==SCOPED_WAITING);
    assert(vm_worker_scope_pump(scope,0,16));
    Value *joined=NULL; assert(vm_worker_scope_join_take(scope,claim,&joined)==SCOPED_OK);
    assert(vm_worker_scope_pump(scope,0,100000));
    assert(vm_worker_scope_status(scope)==SCOPE_SUCCEEDED);
    vm_worker_scope_destroy(scope);
    scope=vm_worker_scope_create(&vm,limits(2,3),SCOPE_ISOLATE,&error); assert(scope);
    assert(vm_worker_scope_start(scope,body,context,NULL,0,&coordinator)==SCOPED_OK);
    assert(vm_worker_scope_spawn(scope,unsupported,context,NULL,0,&task)==SCOPED_OK);
    assert(vm_worker_scope_pump(scope,0,128));
    assert(vm_worker_scope_status(scope)==SCOPE_FAULT && !vm_worker_scope_stats(scope).active);
    vm_worker_scope_destroy(scope); release(context); free_program(&program);
    size_t n=0; assert(pn_big_fits_size(&joined->as.integer,&n) && n==42); release(joined);
    puts("scoped typed async artifact: 42");
}

void public_worker_host_artifact(const char *path)
{
    FILE *file=fopen(path,"rb"); assert(file && !fseek(file,0,SEEK_END));
    long size=ftell(file); assert(size>0 && !fseek(file,0,SEEK_SET));
    uint8_t *bytes=malloc((size_t)size); assert(bytes);
    assert(fread(bytes,1,(size_t)size,file)==(size_t)size && !fclose(file));
    Program program={0}; const char *error=NULL;
    assert(decode(bytes,(size_t)size,&program,&error)); free(bytes);
    assert(verify(&program,&error)); Function *main=program_function(&program,"main"); assert(main);
    for(size_t granted=0;granted<2;granted++) {
        VM vm={.program=&program};
        VMExecution *run=vm_execution_create_async(&vm,main,NULL,NULL,NULL,&error); assert(run && !error);
        assert(!vm_execution_process_grant(run));
        if(granted) assert(vm_execution_enable_process(run));
        VMExecutionStatus status;
        do {status=vm_execution_advance(run,1024);} while(status==VM_YIELDED);
        assert(status==VM_TRAPPED && vm.error && !strcmp(vm.error,"VM trap: scoped workers require an invocation owner"));
        assert(vm_execution_destroy(run));
    }
    free_program(&program); puts("unbridged callback scope refusal: ok");
}

void public_worker_artifact(const char *path)
{
    FILE *file=fopen(path,"rb"); assert(file && !fseek(file,0,SEEK_END));
    long size=ftell(file); assert(size>0 && !fseek(file,0,SEEK_SET));
    uint8_t *bytes=malloc((size_t)size); assert(bytes);
    assert(fread(bytes,1,(size_t)size,file)==(size_t)size && !fclose(file));
    Program program={0}; const char *error=NULL;
    assert(decode(bytes,(size_t)size,&program,&error)); free(bytes);
    assert(verify(&program,&error));
    size_t checked=0;
    for(size_t i=0;i<program.count;i++) for(size_t j=0;j<program.functions[i].ins_count;j++) {
        Instruction *in=&program.functions[i].ins[j];
        if(in->op!=OP_SCOPED_CALL) continue;
        Instruction original=*in;
        in->name="scoped_unknown"; assert(!verify(&program,&error)); *in=original;
        in->arity++; assert(!verify(&program,&error)); *in=original;
        in->target=UINT32_MAX; assert(!verify(&program,&error)); *in=original;
        assert(in->count); uint32_t type=in->type_arguments[0];
        in->type_arguments[0]=in->target; assert(!verify(&program,&error)); in->type_arguments[0]=type;
        in->op=OP_CALL; in->count=0; in->type_arguments=NULL;
        assert(!verify(&program,&error)); *in=original;
        assert(verify(&program,&error)); checked++;
    }
    assert(checked>=3); free_program(&program);
    puts("public scoped operation contracts: ok");
}

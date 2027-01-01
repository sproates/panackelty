#ifdef NDEBUG
#undef NDEBUG
#endif
#include "scoped_worker_fixture.h"
#include "typed_native.h"
#include "decode.h"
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
void worker_scope_contracts(void)
{
    ScopedWorkerFixture f; assert(scoped_fixture_init(&f));
    Value *ok=scoped_fixture_value(&f,false), *error=scoped_fixture_value(&f,true); assert(ok && error);
    transfer_limits_and_draining(&f,ok);
    reuse_and_join(&f,ok); limits_and_identity(&f,ok); supervision(&f,ok,error); deadlines_faults_and_rejection(&f,ok);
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

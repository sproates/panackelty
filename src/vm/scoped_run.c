#define _POSIX_C_SOURCE 200809L
#include "scoped_run.h"
#include "worker_scope.h"
#include "scoped_preview.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>
struct VMScopedRun {
    VMWorkerScope *owner;
    VMSchemaHandle *result;
    size_t records, preview_bytes, special, admission_fault;
    char *preview;
    const char *option,*reason,*error;
};
#ifdef PANACK_TEST_INJECT
VMWorkerScope *vm_scoped_run_test_owner(VMScopedRun *run) { return run?run->owner:NULL; }
#endif
static bool clock_ticks(uint64_t *now)
{
    struct timespec t;
    if(clock_gettime(CLOCK_MONOTONIC,&t) || t.tv_sec<0 || (uint64_t)t.tv_sec>UINT64_MAX/1000000000-1) return false;
    *now=(uint64_t)t.tv_sec*1000000000+(uint64_t)t.tv_nsec; return true;
}
static Value *text(const char *s) { return value_data(V_STR,(const uint8_t *)s,strlen(s)); }
static Value *wrapped(VMSchemaHandle *type,size_t variant,Value *payload)
{
    Value *out=NULL; if(payload) vm_schema_variant_create(type,variant,&payload,1,&out); return out;
}
static VMScopedRun *create(VM *vm,VMWorkerScope *parent,VMScopedTask caller,const VMScopedRequest *r,const char **error)
{
    *error=NULL;
    if(r->operation!=SCOPED_RUN) { *error="VM trap: scoped control requires an active scope"; return NULL; }
    VMScopedRun *run=calloc(1,sizeof(*run));
    if(!run || !vm_schema_handle_retain(r->result)) { free(run); *error="native VM out of memory"; return NULL; }
    run->result=r->result;
    size_t policy=0, n[12]={0};
    static const size_t maxima[]={4096,64,4096,4096,65536,4096,1073741824,16777216,4096,1048576,32,65536};
    static const char *const names[]={"active_tasks","scopes","task_records","channels","queued_messages","pending_operations","snapshot_bytes","value_bytes","value_nodes","value_work","value_depth","failure_preview_bytes"};
    Value *options=r->arguments[2];
    if(!value_index(r->arguments[1],&policy) || policy>1) { *error="VM trap: invalid worker failure policy"; goto failed; }
    for(size_t i=0;i<12;i++) if(!value_index(options->as.named.values[i],&n[i]) || !n[i] || n[i]>maxima[i]) {
        run->special=100; run->option=names[i]; run->reason="limit is zero or exceeds the supported maximum"; return run;
    }
    if(n[2]<n[0] || n[5]<n[0] || n[7]>n[6]) {
        run->special=100; run->option="limits"; run->reason="task records and pending operations must cover active tasks; value bytes must fit snapshot bytes"; return run;
    }
    uint64_t now,deadline=UINT64_MAX;
    if(!clock_ticks(&now)) { *error="VM trap: worker clock unavailable"; goto failed; }
    Value *duration=options->as.named.values[12];
    if(duration->as.named.variant_index) {
        size_t nanos=0;
        if(!pn_big_fits_size(&duration->as.named.values[0]->as.integer,&nanos) || !nanos || nanos>UINT64_MAX-now) {
            run->special=100; run->option="deadline"; run->reason="deadline must be a positive representable duration"; return run;
        }
        deadline=now+nanos;
    }
    run->records=n[2]; run->preview_bytes=n[11];
    /* Reserve diagnostic storage before any handler can run. */
    if(n[2]>SIZE_MAX/(n[11]+1) || !(run->preview=calloc(n[2],n[11]+1))) { *error="native VM out of memory"; goto failed; }
    VMScopedLimits limits={n[0],n[2],n[6],n[8],n[9],deadline};
    VMScopedPolicy failure=policy?SCOPE_ISOLATE:SCOPE_CANCEL_ON_ERROR;
    if(parent) {
        VMScopedResult admission=vm_worker_scope_child(parent,caller,limits,failure,&run->owner,error);
        if(admission==SCOPED_ACTIVE_LIMIT || admission==SCOPED_RECORD_LIMIT ||
           admission==SCOPED_SCOPE_LIMIT || admission==SCOPED_OPERATION_LIMIT) {
            run->special=102; run->admission_fault=admission; return run;
        }
    } else {
        VM template=*vm; template.execution=NULL; template.failure=NULL; template.coverage=NULL; template.coverage_run=NULL;
        run->owner=vm_worker_scope_create(&template,limits,failure,error);
    }
    if(!run->owner) goto failed;
    if(!parent && vm_execution_process_grant(vm->execution) && !vm_worker_scope_enable_process(run->owner)) {
        *error="VM trap: invalid worker process grant"; goto failed;
    }
    if(!parent && !vm_worker_scope_enable_io(run->owner,vm_execution_io_grants(vm->execution))) {
        *error="VM trap: invalid worker I/O grant"; goto failed;
    }
    if(!vm_worker_scope_scope_limit(run->owner,n[1])) { *error="VM trap: invalid worker scope limit"; goto failed; }
    if(!vm_worker_scope_value_limits(run->owner,n[7],n[10])) { *error="VM trap: invalid worker transfer limits"; goto failed; }
    if(!vm_worker_scope_channel_limits(run->owner,n[3],n[4],n[5])) { *error="VM trap: invalid worker channel limits"; goto failed; }
    Value *scope=NULL; VMScopedTask body;
    VMScopedResult admitted=vm_worker_scope_capability(run->owner,vm_schema_handle_argument(r->types[0],0),&scope);
    if(admitted==SCOPED_OK) admitted=vm_worker_scope_admit_callable(run->owner,r->arguments[0],scope,true,&body);
    release(scope);
    if(admitted!=SCOPED_OK) {
        if(admitted==SCOPED_NO_MEMORY) { *error="native VM out of memory"; goto failed; }
        run->special=SCOPE_FAULT; run->admission_fault=SCOPED_FAULT_TRANSFER;
        return run;
    }
    if(!clock_ticks(&now)) { *error="VM trap: worker clock unavailable"; goto failed; }
    if(deadline!=UINT64_MAX && now>=deadline) { run->special=101; vm_worker_scope_cancel(run->owner); }
    return run;
failed:
    vm_scoped_run_destroy(run); return NULL;
}
VMScopedRun *vm_scoped_run_create(VM *vm,const VMScopedRequest *r,const char **error)
{ return create(vm,NULL,(VMScopedTask){0},r,error); }
VMScopedRun *vm_scoped_run_child(VMWorkerScope *parent,VMScopedTask caller,const VMScopedRequest *r,const char **error)
{ return create(NULL,parent,caller,r,error); }
bool vm_scoped_run_idle(const VMScopedRun *run)
{ return run && !run->special && !run->error && vm_worker_scope_idle(run->owner); }
bool vm_scoped_run_ready(const VMScopedRun *run)
{ return run && (run->special || run->error || vm_worker_scope_status(run->owner)>=SCOPE_SUCCEEDED); }
bool vm_scoped_run_poll(VMScopedRun *run)
{
    if(run->special || run->error) return true;
    uint64_t now;
    /* Fault builds also exercise every public continuation with one owner step. */
#ifdef PANACK_TEST_INJECT
    const size_t steps=1;
#else
    const size_t steps=1024;
#endif
    if(!clock_ticks(&now) || !vm_worker_scope_pump(run->owner,now,steps)) { run->error="VM trap: worker owner failed"; return true; }
    return vm_worker_scope_status(run->owner)>=SCOPE_SUCCEEDED;
}
Value *vm_scoped_run_result(VMScopedRun *run,const char **error)
{
    *error=run->error;
    if(*error) return NULL;
    VMScopedStatus status=vm_worker_scope_status(run->owner);
    VMScopedStats stats=vm_worker_scope_stats(run->owner);
    if(!run->special && stats.fault==SCOPED_FAULT_ALLOCATION) { *error="native VM out of memory"; return NULL; }
    if(!run->special && (status==SCOPE_SUCCEEDED || status==SCOPE_BODY_FAILED)) {
        Value *inner=wrapped(vm_schema_handle_argument(run->result,0),status==SCOPE_BODY_FAILED?1:0,vm_worker_scope_result(run->owner));
        Value *out=wrapped(run->result,0,inner); release(inner); return out;
    }
    Value *label=NULL,*payload=NULL; VMScopedTask first={0};
    Value **ids=run->records?calloc(run->records,sizeof(Value *)):NULL;
    if(run->records && !ids) { *error="native VM out of memory"; return NULL; }
    size_t count=0; bool allocation_ok=true;
    for(size_t i=0;i<run->records;i++) {
        VMScopedTask id; Value *l,*p;
        if(vm_worker_scope_diagnostic(run->owner,i,&id,&l,&p)) {
            ids[count]=value_size(id.slot); if(!ids[count++]) allocation_ok=false;
            if(!first.slot || id.slot==stats.first_failure.slot) { first=id; label=l; payload=p; }
        }
    }
    bool truncated=false; size_t length=0;
    if(payload) length=vm_scoped_preview(payload,run->preview,run->preview_bytes,&truncated);
    bool has_label=label && label->as.named.variant_index==1;
    Value *fields[10]={value_size(run->special?run->special:status),value_size(status==SCOPE_FAULT?stats.fault_task.slot:first.slot),
        has_label?retain(label->as.named.values[0]):text(run->special==100?run->option:""),value_bool(has_label),
        run->special==100?text(run->reason):value_data(V_STR,(uint8_t *)(run->preview?run->preview:""),length),value_bool(truncated),
        value_size(stats.unobserved),allocation_ok?value_sequence(V_ARRAY,ids,count):NULL,value_size(stats.exit_status),value_size(run->admission_fault?run->admission_fault:stats.fault)};
    for(size_t i=0;i<count;i++) release(ids[i]);
    free(ids);
    Value *failure=NULL,*out=NULL;
    for(size_t i=0;i<10;i++) if(!fields[i]) allocation_ok=false;
    if(allocation_ok && vm_schema_record_create(vm_schema_handle_argument(run->result,1),fields,10,&failure)==SCHEMA_OK) out=wrapped(run->result,1,failure);
    for(size_t i=0;i<10;i++) release(fields[i]);
    release(failure);
    if(!out) *error="native VM out of memory";
    return out;
}
void vm_scoped_run_destroy(VMScopedRun *run)
{
    if(!run) return;
    vm_worker_scope_destroy(run->owner); vm_schema_handle_release(run->result); free(run->preview); free(run);
}

/* Fixed saved workload. Normal timing and instrumented lifetime observations
 * are separate binaries; neither measures compilation or process startup. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "verify.h"
#include "vm.h"
#include "worker_scope.h"
#include "scoped_run.h"
#include "fault_injection.h"
#include <assert.h>
#include <stdio.h>
#undef clock_gettime
static uint64_t ticks(void)
{
    struct timespec now; assert(!clock_gettime(CLOCK_MONOTONIC,&now));
    return (uint64_t)now.tv_sec*1000000000+(uint64_t)now.tv_nsec;
}
int main(int argc,char **argv)
{
    assert(argc==4); size_t capacity=(size_t)strtoul(argv[3],NULL,10); assert(capacity>0 && capacity<=16);
    fault_reset(0); uint64_t started=ticks();
    FILE *file=fopen(argv[2],"rb"); assert(file && !fseek(file,0,SEEK_END));
    long length=ftell(file); assert(length>0); rewind(file);
    uint8_t *bytes=malloc((size_t)length); assert(bytes && fread(bytes,1,(size_t)length,file)==(size_t)length); fclose(file);
    Program program={0}; const char *error=NULL;
    assert(decode(bytes,(size_t)length,&program,&error) && verify(&program,&error)); free(bytes);
    printf("decode_verify_ns=%llu\n",(unsigned long long)(ticks()-started));
    size_t baseline=fault_live(),baseline_bytes=fault_live_bytes();
    for(size_t sample=0;sample<7;sample++) {
        fault_reset(0); fault_monotonic_time(1000000000);
        VM vm={.program=&program}; started=ticks();
#ifndef PANACK_TEST_INJECT
        assert(!strcmp(argv[1],"timing"));
        Value *answer=execute(&vm,program_function(&program,"entry"),NULL); size_t value=0;
        assert(answer && pn_big_fits_size(&answer->as.integer,&value) && value==42); release(answer);
        printf("sample=%zu execute_destroy_ns=%llu\n",sample,(unsigned long long)(ticks()-started));
#else
        VMExecution *execution=vm_execution_create_async(&vm,program_function(&program,"entry"),NULL,NULL,NULL,&error);
        assert(execution && !error); VMScopedRun *scope=NULL;
        size_t turns=0,polls=0,high_channels=0,high_buffered=0,high_sends=0,high_receives=0,high_bytes=0,full_polls=0;
        size_t final_channels=SIZE_MAX; bool expired=false;
        VMExecutionStatus state;
        do {
            state=vm_execution_advance(execution,1); assert(++turns<10000000);
            if(state==VM_WAITING) {
                const VMScopedRequest *request=vm_execution_scoped_request(execution); assert(request);
                if(!scope) scope=vm_scoped_run_create(&vm,request,&error);
                assert(scope && !error);
                bool complete=vm_scoped_run_poll(scope); polls++;
                VMWorkerScope *owner=vm_scoped_run_test_owner(scope);
                VMChannelTestStats channels=vm_worker_channels_test_stats(vm_worker_scope_channels(owner));
                size_t retained=vm_worker_scope_stats(owner).snapshot_bytes;
                assert(channels.channels<=2 && channels.queues.buffered<=capacity*2 && channels.capacity<=capacity*2);
                if(channels.channels>high_channels) high_channels=channels.channels;
                if(channels.queues.buffered>high_buffered) high_buffered=channels.queues.buffered;
                if(channels.queues.sends>high_sends) high_sends=channels.queues.sends;
                if(channels.queues.receives>high_receives) high_receives=channels.queues.receives;
                if(retained>high_bytes) high_bytes=retained;
                if(channels.full) full_polls++;
                if((!strcmp(argv[1],"deadline") || !strcmp(argv[1],"cancel")) && channels.queues.sends && !expired) {
                    if(!strcmp(argv[1],"cancel")) vm_worker_scope_cancel(owner);
                    else fault_monotonic_time(2000000000);
                    expired=true;
                }
                if(complete) {
                    final_channels=channels.channels;
                    Value *result=vm_scoped_run_result(scope,&error); assert(result && !error);
                    assert(vm_execution_complete_scoped(execution,result,NULL)); release(result);
                    vm_scoped_run_destroy(scope); scope=NULL;
                }
            }
        } while(state==VM_YIELDED || state==VM_WAITING);
        assert(state==VM_COMPLETED && !vm.error && !scope);
        Value *answer=vm_execution_result(execution); size_t value=0;
        assert(answer && pn_big_fits_size(&answer->as.integer,&value) && value==42);
        if(!strcmp(argv[1],"drain")) assert(final_channels==0);
        if(!strcmp(argv[1],"saturated") || !strcmp(argv[1],"deadline") || !strcmp(argv[1],"cancel") || !strcmp(argv[1],"failure")) assert(full_polls && high_sends);
        if(!strcmp(argv[1],"saturated")) assert(final_channels==0);
        if(!strcmp(argv[1],"deadline") || !strcmp(argv[1],"cancel")) assert(expired);
        size_t peak=fault_peak_bytes()-baseline_bytes,allocations=fault_attempts();
        assert(vm_execution_destroy(execution));
        printf("sample=%zu allocations=%zu peak_extra_bytes=%zu channels=%zu buffered=%zu pending_sends=%zu pending_receives=%zu snapshot_bytes=%zu full_polls=%zu polls=%zu retained_allocations=%zu retained_bytes=%zu\n",
            sample,allocations,peak,high_channels,high_buffered,high_sends,high_receives,high_bytes,full_polls,polls,
            fault_live()-baseline,fault_live_bytes()-baseline_bytes);
#endif
        assert(fault_live()==baseline && fault_live_bytes()==baseline_bytes);
    }
    free_program(&program); assert(!fault_live() && !fault_live_bytes()); return 0;
}

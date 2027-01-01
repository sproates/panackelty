/* Saved public programs, one-event progression, deterministic clock boundaries
 * and allocation accounting. Test instrumentation is not a timing benchmark. */
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "decode.h"
#include "verify.h"
#include "vm.h"
#include "scoped_run.h"
#ifdef PANACK_TEST_INJECT
#include "scoped_worker_fixture.h"
#endif
#include "fault_injection.h"
#include <assert.h>
#include <stdio.h>
#undef clock_gettime
static uint64_t ticks(void) {
    struct timespec now; assert(!clock_gettime(CLOCK_MONOTONIC,&now));
    return (uint64_t)now.tv_sec*1000000000+(uint64_t)now.tv_nsec;
}

int main(int argc, char **argv)
{
    assert(argc==3);
    uint64_t cold=ticks();
    fault_reset(0);
    FILE *file=fopen(argv[2],"rb"); assert(file);
    assert(!fseek(file,0,SEEK_END)); long length=ftell(file); assert(length>0);
    rewind(file); uint8_t *bytes=malloc((size_t)length); assert(bytes);
    assert(fread(bytes,1,(size_t)length,file)==(size_t)length); fclose(file);
    Program program={0}; const char *error=NULL;
    assert(decode(bytes,(size_t)length,&program,&error) && verify(&program,&error)); free(bytes);
    printf("decode_verify_ns=%llu\n",(unsigned long long)(ticks()-cold));
    size_t baseline=fault_live(), baseline_bytes=fault_live_bytes();
    bool before=!strcmp(argv[1],"before"), during=!strcmp(argv[1],"during"), timing=!strcmp(argv[1],"timing");
#ifdef PANACK_TEST_INJECT
    ScopedWorkerFixture fixture; assert(scoped_fixture_init(&fixture));
    Value *probe=scoped_fixture_value(&fixture,false); assert(probe); release(probe);
    size_t setup_base=fault_live_bytes(); const char *setup_error=NULL;
    VM template={.program=&fixture.program};
    VMScopedLimits limits={32,64,16777216,4096,65536,UINT64_MAX};
    VMWorkerScope *owner=vm_worker_scope_create(&template,limits,SCOPE_ISOLATE,&setup_error);
    assert(owner && !setup_error);
    size_t owner_bytes=fault_live_bytes()-setup_base;
    VMSnapshotBudget *workspace=vm_snapshot_budget_create(16777216,4096,65536); assert(workspace);
    size_t workspace_bytes=vm_snapshot_budget_workspace(workspace);
    printf("owner_setup_bytes=%zu traversal_workspace_bytes=%zu other_owner_setup_bytes=%zu public_preview_bytes=%zu\n",
           owner_bytes,workspace_bytes,owner_bytes-workspace_bytes,(size_t)64*4097);
    vm_snapshot_budget_release(workspace); vm_worker_scope_destroy(owner); scoped_fixture_destroy(&fixture);
    assert(fault_live()==baseline && fault_live_bytes()==baseline_bytes);
#endif
    for(size_t sample=0;sample<7;sample++) {
        fault_reset(0);
        uint64_t started=ticks();
        fault_monotonic_time(1000000000);
        if(before) fault_monotonic_step(2000000);
        VM vm={.program=&program};
        if(timing) {
            Value *answer=execute(&vm,program_function(&program,"entry"),NULL); size_t number=0;
            assert(answer && pn_big_fits_size(&answer->as.integer,&number) && number==42);
            release(answer);
            printf("sample=%zu execute_destroy_ns=%llu\n",sample,(unsigned long long)(ticks()-started));
            continue;
        }
        VMExecution *run=vm_execution_create_async(&vm,program_function(&program,"entry"),NULL,NULL,NULL,&error);
        assert(run && !error);
        size_t turns=0,polls=0;
        VMScopedRun *scope=NULL;
        VMExecutionStatus status;
        do {
            status=vm_execution_advance(run,1); assert(++turns<1000000);
            if(status==VM_WAITING) {
                /* First poll admits and starts the body at a frozen clock. */
                if(during && polls) fault_monotonic_time(1010000000);
                const VMScopedRequest *request=vm_execution_scoped_request(run); assert(request);
                if(!scope) scope=vm_scoped_run_create(&vm,request,&error);
                assert(scope && !error);
                if(vm_scoped_run_poll(scope)) {
                    Value *result=vm_scoped_run_result(scope,&error); assert(result && !error);
                    assert(vm_execution_complete_scoped(run,result,NULL)); release(result);
                    vm_scoped_run_destroy(scope); scope=NULL;
                }
                polls++;
            }
        } while(status==VM_YIELDED || status==VM_WAITING);
        if(status!=VM_COMPLETED) fprintf(stderr,"execution failed: %s\n",vm.error?vm.error:"unknown");
        assert(status==VM_COMPLETED && !vm.error);
        Value *result=vm_execution_result(run); size_t answer=0;
        assert(result && result->kind==V_NAT && pn_big_fits_size(&result->as.integer,&answer));
        assert(answer==(before?1:during?2:42));
        size_t attempts=fault_attempts(), peak=fault_peak_bytes()-baseline_bytes;
        assert(vm_execution_destroy(run));
        assert(fault_live()==baseline && fault_live_bytes()==baseline_bytes);
        if(timing) printf("sample=%zu execute_destroy_ns=%llu\n",sample,(unsigned long long)(ticks()-started));
        else printf("sample=%zu allocations=%zu peak_extra_bytes=%zu retained_allocations=0 retained_bytes=0 polls=%zu\n",
                    sample,attempts,peak,polls);
    }
    free_program(&program); assert(!fault_live() && !fault_live_bytes());
    return 0;
}

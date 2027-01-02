#include "platform.h"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "process_async.h"
#include "tasks.h"
#include "numeric.h"
#include "verify.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/wait.h>
#ifdef PANACK_TEST_INJECT
#include "fault_injection.h"
#endif

static void inputs(Value **args, const char *command)
{
    Value *words[] = {value_data(V_STR, (const uint8_t *)"-c", 2),
                      value_data(V_STR, (const uint8_t *)command, strlen(command))};
    args[0] = value_data(V_PATH, (const uint8_t *)"/bin/sh", 7);
    args[1] = value_sequence(V_ARRAY, words, 2);
    release(words[0]); release(words[1]);
    args[2] = value_data(V_BYTES, (const uint8_t *)"", 0);
    args[3] = value_data(V_PATH, (const uint8_t *)"/", 1);
    args[4] = value_sequence(V_ARRAY, NULL, 0);
    args[5] = value_size(3000000000ULL); args[5]->kind = V_DURATION;
    args[6] = value_size(1024);
    for (size_t i = 0; i < 7; i++) assert(args[i]);
}
static void release_inputs(Value **args) { for (size_t i = 0; i < 7; i++) release(args[i]); }
static void finish(VMProcess *process)
{
    if (process) { process_async_wait(process); process_async_destroy(process); }
    process_async_drain();
}

#ifndef PANACK_TEST_INJECT
static void owned_process_contracts(void)
{
    VMProcessOwner *owners[2]={process_owner_create(),process_owner_create()};
    assert(owners[0] && owners[1]);
    VMProcess *processes[2]={0};
    char paths[2][64]={"/tmp/panack-owner-a-XXXXXX","/tmp/panack-owner-b-XXXXXX"};
    pid_t children[2]={0};
    VM vm={0};
    for(size_t i=0;i<2;i++) {
        int fd=mkstemp(paths[i]); assert(fd>=0 && !close(fd));
        char command[256];
        snprintf(command,sizeof(command),"echo $$ > '%s'; while :; do :; done",paths[i]);
        Value *args[7]; inputs(args,command);
        release(args[5]); args[5]=value_size(15000000000ULL); args[5]->kind=V_DURATION;
        processes[i]=process_async_start_owned(&vm,args,true,owners[i]);
        release_inputs(args); assert(processes[i] && !vm.error);
    }
    struct timespec delay={.tv_nsec=1000000};
    for(size_t attempt=0;attempt<5000 && (!children[0] || !children[1]);attempt++) {
        for(size_t i=0;i<2;i++) if(!children[i]) {
            FILE *ready=fopen(paths[i],"r"); assert(ready);
            int pid=0; if(fscanf(ready,"%d",&pid)==1) children[i]=(pid_t)pid;
            fclose(ready);
        }
        if(!children[0] || !children[1]) nanosleep(&delay,NULL);
    }
    bool started=children[0]>0 && children[1]>0;
    assert(process_owner_active(owners[0])==1 && process_owner_active(owners[1])==1);
    process_async_destroy(processes[0]);
    for(size_t attempt=0;attempt<5000 && process_owner_active(owners[0]);attempt++) nanosleep(&delay,NULL);
    bool first_quiet=!process_owner_active(owners[0]);
    bool second_live=started && !process_async_poll(processes[1]) && kill(children[1],0)==0;
    bool first_reaped=started && kill(children[0],0)==-1 && errno==ESRCH;
    /* Cleanup occurs even if a timing or launch assertion would fail. The
     * owner-specific observation above deliberately does not use global drain. */
    process_async_destroy(processes[1]); process_async_drain();
    assert(!process_owner_active(owners[0]) && !process_owner_active(owners[1]));
    for(size_t i=0;i<2;i++) { process_owner_release(owners[i]); assert(!unlink(paths[i])); }
    assert(started && first_quiet && second_live && first_reaped);

    VMProcessOwner *owner=process_owner_create(); assert(owner);
    Value *args[7]; inputs(args,"printf ok");
    VMProcess *p=process_async_start_owned(&vm,args,true,owner); assert(p);
    process_async_wait(p);
    assert(process_owner_active(owner)==1); /* A retained completed result is not retired. */
    process_async_destroy(p); assert(!process_owner_active(owner));
    release_inputs(args); process_owner_release(owner);
    assert(!process_owner_active(NULL)); process_owner_release(NULL);
    /* The enclosing module runner owns its success transcript. */
}
/* A descendant holds the FIFO reader open. Keeping our writer open prevents EOF
 * from making it exit independently; ENXIO then proves cleanup closed its reader.
 * This also avoids depending on how quickly init reaps orphaned zombies. */
static void descendant_cleanup_contracts(void)
{
    for (size_t mode = 0; mode < 3; mode++) {
        char directory[] = "/tmp/panack-process-tree-XXXXXX";
        assert(mkdtemp(directory));
        char fifo[256], ready[256], command[2048];
        assert(snprintf(fifo, sizeof(fifo), "%s/input", directory) > 0);
        assert(snprintf(ready, sizeof(ready), "%s/ready", directory) > 0);
        assert(mkfifo(fifo, 0600) == 0);
        int bootstrap = open(fifo, O_RDWR | O_NONBLOCK | O_CLOEXEC);
        assert(bootstrap >= 0);
        int writer = open(fifo, O_WRONLY | O_NONBLOCK | O_CLOEXEC);
        assert(writer >= 0 && close(bootstrap) == 0);
        assert(snprintf(command, sizeof(command),
            "/bin/sh -c 'exec 3< \"$1\"; printf \"%%s\" \"$$\" > \"$2\"; "
            "IFS= read -r line <&3' descendant '%s' '%s' & "
            "while [ ! -s '%s' ]; do :; done; %s wait",
            fifo, ready, ready, mode == 2 ? "printf overflow;" : "") > 0);
        VM vm = {0};
        Value *args[7]; inputs(args, command);
        if (mode == 2) { release(args[6]); args[6] = value_size(0); }
        VMProcess *process = process_async_start(&vm, args, true);
        assert(process && !vm.error); release_inputs(args);
        pid_t descendant = 0;
        struct timespec delay = {.tv_nsec = 1000000};
        for (size_t i = 0; i < 2000 && !descendant; i++) {
            FILE *input = fopen(ready, "r");
            if (input) {
                int pid = 0;
                if (fscanf(input, "%d", &pid) == 1) descendant = (pid_t)pid;
                fclose(input);
            }
            if (!descendant) nanosleep(&delay, NULL);
        }
        if (!descendant) {
            process_async_destroy(process); process_async_drain();
            close(writer); unlink(fifo); unlink(ready); rmdir(directory);
            assert(descendant > 0);
        }
        if (mode) {
            process_async_wait(process);
            Value *result = process_async_result(process);
            assert(result && !strcmp(result->as.named.name, "Error"));
            Value *problem = result->as.named.values[0];
            assert(!strcmp((char *)problem->as.named.values[1]->as.bytes.data,
                           mode == 1 ? "timeout" : "output_limit"));
        }
        process_async_destroy(process); process_async_drain();
        bool reader_alive = true;
        for (size_t i = 0; i < 2000; i++) {
            int probe = open(fifo, O_WRONLY | O_NONBLOCK | O_CLOEXEC);
            if (probe < 0) { assert(errno == ENXIO); reader_alive = false; break; }
            assert(close(probe) == 0);
            nanosleep(&delay, NULL);
        }
        /* Even a failing implementation must not leave the fixture running. */
        if (reader_alive) assert(kill(descendant, SIGKILL) == 0);
        assert(close(writer) == 0 && unlink(fifo) == 0 && unlink(ready) == 0);
        assert(rmdir(directory) == 0 && !process_async_active_count());
        assert(!reader_alive);
    }
}

static void execution_contracts(void)
{
    char *names[] = {"exe", "args", "input", "cwd", "env", "timeout", "limit"};
    Instruction main_code[] = {{.op = OP_RETURN}};
    Instruction code[9] = {0};
    for (size_t i = 0; i < 7; i++) code[i] = (Instruction){.op = OP_LOAD, .name = names[i]};
    code[7] = (Instruction){.op = OP_AWAIT_CALL, .name = "process_run_isolated_async", .arity = 7};
    code[8] = (Instruction){.op = OP_RETURN};
    Function functions[] = {{.name = "main", .ins = main_code, .ins_count = 1},
                            {.name = "run", .is_async = true, .params = names, .param_count = 7, .ins = code, .ins_count = 9}};
    Program program = {.functions = functions, .count = 2};
    const char *error = NULL;
    assert(verify(&program, &error));
    for (size_t mode = 0; mode < 3; mode++) {
        VM vm = {.program = &program};
        Value *args[7]; inputs(args, "printf ok");
        VMExecution *run = vm_execution_create_async(&vm, &functions[1], args, NULL, NULL, &error);
        assert(run && !error);
        if (mode) assert(vm_execution_enable_process(run));
        VMExecutionStatus status = vm_execution_advance(run, 30);
        release_inputs(args);
        if (!mode) {
            assert(status == VM_TRAPPED && vm.error);
            assert(!strcmp(vm.error, "VM trap: subprocess service is unavailable in this execution"));
        } else {
            assert(status == VM_WAITING);
            assert(!vm_execution_complete_print(run, NULL));
            Value *fake = vm_fake_read_result(false);
            assert(!vm_execution_complete_read(run, fake)); release(fake);
            if (mode == 2) {
                struct timespec delay = {.tv_nsec = 1000000};
                for (size_t i = 0; i < 3000 && status == VM_WAITING; i++) {
                    assert(vm_execution_poll_network(run, 0));
                    status = vm_execution_advance(run, 30);
                    if (status == VM_WAITING) nanosleep(&delay, NULL);
                }
                assert(status == VM_COMPLETED && !vm.error);
                assert(!strcmp(vm_execution_result(run)->as.named.name, "Ok"));
            }
        }
        assert(vm_execution_destroy(run));
        process_async_drain();
    }
    functions[1].is_async = false;
    assert(!verify(&program, &error));
}

void process_async_contracts(void)
{
    owned_process_contracts();
    descendant_cleanup_contracts();
    execution_contracts();
    VM vm = {0};
    Value *args[7];
    inputs(args, "printf '%s' \"$PANACK_PROCESS_VALUE\"; exit 7");
    char entry[] = "PANACK_PROCESS_VALUE=before";
    char *environment[] = {entry};
    vm.environment = environment; vm.env_count = 1;
    VMProcess *process = process_async_start(&vm, args, false);
    assert(process && !vm.error);
    strcpy(entry, "PANACK_PROCESS_VALUE=after");
    release_inputs(args);
    process_async_wait(process);
    Value *result = process_async_result(process);
    assert(result && !strcmp(result->as.named.name, "Ok"));
    Value *output = result->as.named.values[0];
    size_t status;
    assert(value_index(output->as.named.values[0], &status) && status == 7);
    assert(output->as.named.values[2]->as.bytes.length == 6 &&
           !memcmp(output->as.named.values[2]->as.bytes.data, "before", 6));
    finish(process);

    inputs(args, "exit 0");
    VMProcess *retained[4];
    for (size_t i = 0; i < 4; i++) {
        retained[i] = process_async_start(&vm, args, true);
        assert(retained[i]);
    }
    /* Launch all workers before waiting: inherited setup descriptors must not
     * make concurrent process admission depend on another child's exec. */
    for (size_t i = 0; i < 4; i++) {
        process_async_wait(retained[i]);
        result = process_async_result(retained[i]);
        assert(result && !strcmp(result->as.named.name, "Ok"));
    }
    VMProcessOwner *rejected_owner=process_owner_create(); assert(rejected_owner);
    process = process_async_start_owned(&vm, args, true,rejected_owner);
    assert(process && process_async_poll(process));
    assert(!process_owner_active(rejected_owner));
    result = process_async_result(process);
    assert(result && !strcmp(result->as.named.name, "Error"));
    assert(!strcmp((char *)result->as.named.values[0]->as.named.values[1]->as.bytes.data, "resource_limit"));
    process_async_destroy(process);
    process_owner_release(rejected_owner);
    for (size_t i = 0; i < 4; i++) process_async_destroy(retained[i]);
    process_async_drain(); release_inputs(args);

    char path[] = "/tmp/panack-process-cancel-XXXXXX";
    int file = mkstemp(path); assert(file >= 0); close(file);
    char command[256];
    snprintf(command, sizeof(command), "echo $$ > '%s'; while :; do :; done", path);
    inputs(args, command);
    process = process_async_start(&vm, args, true);
    assert(process);
    release_inputs(args);
    pid_t child = 0;
    struct timespec delay = {.tv_nsec = 1000000};
    for (size_t i = 0; i < 2000 && !child; i++) {
        FILE *input = fopen(path, "r");
        assert(input);
        int pid = 0;
        if (fscanf(input, "%d", &pid) == 1) child = (pid_t)pid;
        fclose(input);
        if (!child) nanosleep(&delay, NULL);
    }
    assert(child > 0 && !process_async_poll(process));
    process_async_destroy(process); // cancellation never waits for the child
    process_async_drain();
    assert(kill(child, 0) == -1 && errno == ESRCH);
    int child_status;
    assert(waitpid(child, &child_status, WNOHANG) == -1 && errno == ECHILD);
    assert(unlink(path) == 0 && process_async_active_count() == 0);

    inputs(args, "while :; do :; done");
    release(args[5]); args[5] = value_size(1000000); args[5]->kind = V_DURATION;
    process = process_async_start(&vm, args, true);
    assert(process); process_async_wait(process);
    result = process_async_result(process);
    assert(result && !strcmp(result->as.named.name, "Error"));
    assert(!strcmp((char *)result->as.named.values[0]->as.named.values[1]->as.bytes.data, "timeout"));
    finish(process); release_inputs(args);
}
#else
static void process_task_admission_faults(void)
{
    char *names[]={"exe","args","input","cwd","env","timeout","limit"};
    Instruction code[9]={0};
    for(size_t i=0;i<7;i++) code[i]=(Instruction){.op=OP_LOAD,.name=names[i]};
    code[7]=(Instruction){.op=OP_AWAIT_CALL,.name="process_run_isolated_async",.arity=7};
    code[8]=(Instruction){.op=OP_RETURN};
    Function entry={.name="run",.is_async=true,.params=names,.param_count=7,.ins=code,.ins_count=9};
    fault_reset(0); Value *args[7]; inputs(args,"printf ok");
    Program program={.functions=&entry,.count=1}; VM vm={.program=&program};
    size_t baseline=fault_live(), bytes=fault_live_bytes(), attempt;
    for(attempt=1;attempt<250;attempt++) {
        fault_reset(attempt); const char *error=NULL;
        VMTasks *tasks=vm_tasks_create_reusable(&vm,2,2,&error);
        if(tasks) {
            assert(vm_tasks_enable_process(tasks));
            VMTaskId id=vm_tasks_spawn(tasks,(VMTaskId){0},&entry,args,UINT64_MAX,&error);
            if(id.slot) {
                assert(vm_tasks_pump(tasks,0,16));
                assert(vm_tasks_cancel(tasks,id));
                if(vm_tasks_status(tasks,id)==TASK_JOINING) assert(!vm_tasks_retire(tasks,id));
            }
            assert(vm_tasks_destroy(tasks));
        }
        process_async_drain();
        assert(fault_live()==baseline && fault_live_bytes()==bytes && !fault_children() && !fault_descriptors());
        if(!fault_triggered()) break;
    }
    assert(attempt>20 && attempt<250); fault_reset(0); release_inputs(args);
}
void process_async_faults(void)
{
    process_task_admission_faults();
    fault_reset(0);
    Value *args[7]; inputs(args, "printf ok");
    size_t baseline = fault_live();
    size_t baseline_bytes = fault_live_bytes();
    size_t attempted;
    for (attempted = 1; attempted < 250; attempted++) {
        fault_reset(attempted);
        VM vm = {0};
        VMProcess *process = process_async_start(&vm, args, true);
        finish(process);
        assert(fault_live() == baseline && !fault_descriptors() && !fault_children());
        if (!fault_triggered()) break;
    }
    assert(attempted > 10 && attempted < 250);
    for(size_t early=0;early<2;early++) {
        for(attempted=1;attempted<250;attempted++) {
            fault_reset(attempted);
            VM vm={0}; VMProcessOwner *owner=process_owner_create();
            VMProcess *owned=owner?process_async_start_owned(&vm,args,true,owner):NULL;
            if(early) {process_owner_release(owner); owner=NULL;}
            finish(owned);
            assert(!process_owner_active(owner)); process_owner_release(owner);
            assert(fault_live()==baseline && fault_live_bytes()==baseline_bytes && !fault_descriptors() && !fault_children());
            if(!fault_triggered()) break;
        }
        assert(attempted>10 && attempted<250);
    }
    const char *calls[] = {"pthread_create", "pipe", "fork", "poll", "read"};
    for (size_t i = 0; i < sizeof(calls) / sizeof(*calls); i++) {
        fault_reset(0);
        VMProcessOwner *owner=process_owner_create(); assert(owner);
        fault_syscall(calls[i], 1, EIO);
        VM vm = {0};
        finish(process_async_start_owned(&vm, args, true,owner));
        assert(!process_owner_active(owner)); process_owner_release(owner);
        assert(fault_triggered() && fault_live() == baseline && !fault_descriptors() && !fault_children());
    }
    fault_reset(0);
    VM vm = {0};
    VMProcess *process = process_async_start(&vm, args, true);
    assert(process);
    process_async_destroy(process); process_async_drain();
    assert(fault_live() == baseline && !fault_descriptors() && !fault_children());
    release_inputs(args); fault_reset(0);
}
#endif

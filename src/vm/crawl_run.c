#include "platform.h"
#include "crawl_run.h"
#include "crawl_invocation.h"
#include "typed_native.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

struct VMCrawlRun {
    VM template, callback_vm;
    VMCrawlInvocation *invocation;
    VMExecution *callback;
    Value *sink, *finish, *result;
    VMSchemaHandle *result_type;
    VMQueueTicket ticket;
    uint64_t deadline, final_deadline;
    size_t timeout_ms;
    bool submitted, finalising, network, filesystem, console, idle;
    const char *error;
};

static bool clock_ms(uint64_t *now)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) || t.tv_sec < 0 || (uint64_t)t.tv_sec > UINT64_MAX / 1000 - 120)
        return false;
    *now = (uint64_t)t.tv_sec * 1000 + (uint64_t)t.tv_nsec / 1000000;
    return true;
}
static Value *text(const char *s)
{ return value_data(V_STR, (const uint8_t *)s, strlen(s)); }
static void callback_clear(VMCrawlRun *run)
{
    vm_execution_destroy(run->callback);
    run->callback = NULL;
    if (!vm_coverage_run_close(run->callback_vm.coverage_run)) vm_coverage_gap(run->template.coverage);
    run->callback_vm.coverage_run = NULL;
    run->callback_vm.coverage = NULL;
}
static bool callback_start(VMCrawlRun *run, Value *callable, Value **args, size_t count)
{
    run->callback_vm = run->template;
    run->callback_vm.coverage_run = vm_coverage_child(run->template.coverage_run,
        run->template.program, NULL, 0, "crawl sink\n");
    run->callback_vm.coverage = vm_coverage_run_collector(run->callback_vm.coverage_run);
    run->callback = vm_execution_create_callable_async(&run->callback_vm,
        vm_resolve_callable(&run->callback_vm, callable, count), args, count, NULL, NULL, &run->error);
    if (!run->callback) return false;
    if (run->network) vm_execution_enable_tcp(run->callback);
    if (run->filesystem) vm_execution_enable_filesystem(run->callback);
    if (run->console) vm_execution_enable_console(run->callback);
    return true;
}
static void finish_sink(VMCrawlRun *run, const Value *problem, const char *fallback)
{
    char diagnostic[VM_CRAWL_DIAGNOSTIC_BYTES + 1];
    const char *error = fallback;
    if (problem) {
        size_t n = problem->as.bytes.length;
        if (n && n <= VM_CRAWL_DIAGNOSTIC_BYTES && !memchr(problem->as.bytes.data, 0, n)) {
            memcpy(diagnostic, problem->as.bytes.data, n); diagnostic[n] = 0; error = diagnostic;
        } else error = "sink finalisation diagnostic is empty, contains NUL or exceeds 1024 bytes";
    }
    if (!vm_crawl_invocation_finish(run->invocation, error)) run->error = "crawl sink finalisation failed";
}
static void build_result(VMCrawlRun *run)
{
    VMCrawlDeliveryReport report = vm_crawl_invocation_report(run->invocation);
    VMTaskStatus status = vm_crawl_invocation_status(run->invocation);
    Value *outcome = vm_crawl_invocation_result(run->invocation);
    size_t handler = status == TASK_CANCELLED ? 3 : status == TASK_TRAPPED || status == TASK_EXITED ? 2 :
        outcome && !strcmp(outcome->as.named.name, "Error") ? 1 : 0;
    const char *trap = status == TASK_EXITED ? "crawl handler exited" : vm_crawl_invocation_error(run->invocation);
    const char *sink = vm_crawl_invocation_sink_error(run->invocation);
    Value *fields[] = {value_size(handler), handler == 1 ? retain(outcome->as.named.values[0]) : text(handler == 2 && trap ? trap : ""),
        value_size(vm_crawl_invocation_stop_reason(run->invocation)), value_size(report.accepted),
        value_size(report.acknowledged), value_size(report.rejected), value_size(report.failed), value_size(report.unknown),
        value_bool(report.sink == CRAWL_SINK_FAILED), text(sink ? sink : "")};
    Value *summary = NULL;
    for (size_t i = 0; i < 10; i++) if (!fields[i]) run->error = "native VM out of memory";
    if (!run->error && (vm_schema_record_create(vm_schema_handle_argument(run->result_type, 0), fields, 10, &summary) != SCHEMA_OK ||
        vm_schema_variant_create(run->result_type, 0, &summary, 1, &run->result) != SCHEMA_OK))
        run->error = "crawl report construction failed";
    release(summary);
    for (size_t i = 0; i < 10; i++) release(fields[i]);
}
VMCrawlRun *vm_crawl_run_create(const VM *vm, Value **a, VMSchemaHandle *result,
    bool network, bool filesystem, bool console, const char **error)
{
    *error = "invalid crawl invocation contract";
    if (!typed_crawl_arguments(a, result) || !vm || !vm->program || a[4]->kind != V_RECORD || a[4]->as.named.count != 5)
        return NULL;
    VMCallable handler = vm_resolve_callable(vm, a[0], 2);
    VMCallable sink = vm_resolve_callable(vm, a[2], 1), finish = vm_resolve_callable(vm, a[3], 0);
    if (!handler.function || !handler.closure || handler.closure->as.named.count ||
        handler.closure->as.named.schema_call || !sink.function || !finish.function) {
        *error = "crawl requires a named non-generic handler and valid sink callbacks"; return NULL;
    }
    size_t limits[5];
    for (size_t i = 0; i < 5; i++) if (!value_index(a[4]->as.named.values[i], &limits[i]) || !limits[i]) {
        *error = "crawl limits must be positive bounded integers"; return NULL;
    }
    if (limits[0] > 16777216 || limits[1] > 16777216 || limits[2] > 65536 || limits[3] > 1048576 || limits[4] > 60000) {
        *error = "crawl limits exceed runtime bounds"; return NULL;
    }
    uint64_t now;
    if (!clock_ms(&now)) { *error = "crawl clock unavailable"; return NULL; }
    VMCrawlRun *run = calloc(1, sizeof(*run));
    if (!run) { *error = "native VM out of memory"; return NULL; }
    run->template = (VM){.program=vm->program, .argc=vm->argc, .argv=vm->argv,
        .env_count=vm->env_count, .environment=vm->environment, .http_runtime=vm->http_runtime,
        .coverage=vm->coverage, .coverage_run=vm->coverage_run};
    run->network = network; run->filesystem = filesystem; run->console = console;
    run->timeout_ms = limits[4]; run->deadline = now + limits[4];
    run->invocation = vm_crawl_invocation_create(&run->template, handler.function, a[1],
        (VMCrawlInvocationLimits){limits[0],limits[1],limits[2],limits[3],run->deadline,network}, error);
    if (!run->invocation || !vm_schema_handle_retain(result)) goto fail;
    run->result_type = result;
    run->sink = retain(a[2]); run->finish = retain(a[3]);
    if (!run->sink || !run->finish || !vm_crawl_invocation_start(run->invocation)) goto fail;
    *error = NULL;
    return run;
fail:
    if (!*error) *error = "crawl setup failed";
    vm_crawl_run_destroy(run);
    return NULL;
}
bool vm_crawl_run_poll(VMCrawlRun *run)
{
    if (!run || run->result || run->error) return true;
    run->idle = false;
    uint64_t now;
    if (!clock_ms(&now)) { run->error = "crawl clock unavailable"; return true; }
    if (!run->finalising && !vm_crawl_invocation_pump(run->invocation, now, 2048)) {
        run->error = "crawl worker progress failed"; return true;
    }
    if (run->callback) {
        bool expired = now >= (run->finalising ? run->final_deadline : run->deadline);
        if (expired) {
            callback_clear(run); /* Quiesce before resolving an uncertain external write. */
            if (run->finalising) finish_sink(run, NULL, "sink finalisation deadline expired");
            else {
                vm_crawl_invocation_resolve(run->invocation, run->ticket, CRAWL_ITEM_UNKNOWN);
                run->submitted = false;
            }
        } else {
            vm_execution_poll_network(run->callback, 0);
            vm_execution_poll_filesystem(run->callback);
            vm_execution_poll_console(run->callback);
            VMExecutionStatus status = vm_execution_advance(run->callback, 2048);
            if (status != VM_COMPLETED && status != VM_TRAPPED && status != VM_EXITED) {
                run->idle = status == VM_WAITING && (run->finalising || vm_crawl_invocation_done(run->invocation) ||
                    vm_crawl_invocation_status(run->invocation) == TASK_WAITING);
                return false;
            }
            Value *result = vm_execution_result(run->callback);
            bool ok = status == VM_COMPLETED && result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Ok");
            if (run->finalising) {
                Value *problem = status == VM_COMPLETED && !ok ? result->as.named.values[0] : NULL;
                finish_sink(run, problem, ok ? NULL : "sink finalisation trapped or exited");
            }
            callback_clear(run);
            if (!run->finalising) {
                vm_crawl_invocation_resolve(run->invocation, run->ticket, ok ? CRAWL_ITEM_ACKNOWLEDGED : CRAWL_ITEM_UNKNOWN);
                run->submitted = false;
            }
        }
        if (run->finalising) { if (!run->error) build_result(run); return true; }
    }
    Value *item = NULL;
    if (vm_crawl_invocation_take(run->invocation, &run->ticket, &item)) {
        run->submitted = true;
        if (!callback_start(run, run->sink, &item, 1)) {
            callback_clear(run);
            vm_crawl_invocation_resolve(run->invocation, run->ticket, CRAWL_ITEM_FAILED);
            run->submitted = false;
            return true;
        }
        return false;
    }
    if (vm_crawl_invocation_done(run->invocation)) {
        if (!vm_crawl_invocation_begin_finalise(run->invocation)) { run->error = "crawl finalisation unavailable"; return true; }
        run->finalising = true; run->final_deadline = now + run->timeout_ms;
        if (!callback_start(run, run->finish, NULL, 0)) return true;
    }
    run->idle = !run->callback && vm_crawl_invocation_status(run->invocation) == TASK_WAITING;
    return false;
}
bool vm_crawl_run_idle(const VMCrawlRun *run) { return run && run->idle; }
Value *vm_crawl_run_result(const VMCrawlRun *run) { return run ? run->result : NULL; }
const char *vm_crawl_run_error(const VMCrawlRun *run) { return run ? run->error : "crawl setup failed"; }
void vm_crawl_run_destroy(VMCrawlRun *run)
{
    if (!run) return;
    if (run->invocation) vm_crawl_invocation_stop(run->invocation, CRAWL_STOP_REQUESTED);
    callback_clear(run);
    if (run->invocation) {
        if (run->submitted) vm_crawl_invocation_resolve(run->invocation, run->ticket, CRAWL_ITEM_UNKNOWN);
        vm_crawl_invocation_begin_finalise(run->invocation);
        vm_crawl_invocation_finish(run->invocation, "crawl caller cancelled");
        vm_crawl_invocation_destroy(run->invocation);
    }
    release(run->sink); release(run->finish); release(run->result);
    vm_schema_handle_release(run->result_type);
    free(run);
}

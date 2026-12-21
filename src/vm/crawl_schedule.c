#include "platform.h"
#include "crawl_schedule.h"
#include "crawl_invocation.h"
#include "typed_native.h"
#include "crawl_registry.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef enum { CALLBACK_NEXT, CALLBACK_ITEM, CALLBACK_FINISH } CallbackKind;
typedef struct {
    size_t handler, stop;
    VMCrawlDeliveryReport delivery;
    char detail[VM_CRAWL_DIAGNOSTIC_BYTES + 1];
} PageSummary;
struct VMCrawlSchedule {
    VM template, callback_vm;
    Function *handler;
    VMCrawlRegistry *registry;
    Value *next, *sink, *finish, *result;
    VMSchemaHandle *result_type, *array_type;
    VMCrawlInvocation *pages[16];
    size_t order[16], width, maximum, admitted, offered, active, cursor, serving;
    uint64_t page_deadlines[16], deadline, callback_deadline;
    size_t timeout;
    VMCrawlInvocationLimits limits;
    PageSummary *summaries;
    VMExecution *callback;
    CallbackKind kind;
    VMQueueTicket ticket;
    bool submitted, stopping, empty, drained, finalising, sink_failed, idle, prefer_items;
    bool network, filesystem, console;
    char problem[VM_CRAWL_DIAGNOSTIC_BYTES + 1], sink_detail[VM_CRAWL_DIAGNOSTIC_BYTES + 1];
    const char *error;
};
static bool clock_ms(uint64_t *now)
{
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t) || t.tv_sec < 0 || (uint64_t)t.tv_sec > UINT64_MAX / 1000 - 3601) return false;
    *now = (uint64_t)t.tv_sec * 1000 + (uint64_t)t.tv_nsec / 1000000;
    return true;
}
static Value *text(const char *s) { return value_data(V_STR, (const uint8_t *)s, strlen(s)); }
static void diagnostic(char *out, const Value *value, const char *fallback)
{
    size_t n = value && value->kind == V_STR ? value->as.bytes.length : 0;
    if (n && n <= VM_CRAWL_DIAGNOSTIC_BYTES && !memchr(value->as.bytes.data, 0, n)) {
        memcpy(out, value->as.bytes.data, n); out[n] = 0;
    } else {
        /* Fixed fallback, never a truncated UTF-8 sequence. */
        size_t length = strlen(fallback);
        if (length > VM_CRAWL_DIAGNOSTIC_BYTES) fallback = "crawl diagnostic exceeds 1024 bytes";
        strcpy(out, fallback);
    }
}
static void stop(VMCrawlSchedule *s, const Value *problem, const char *fallback)
{
    if (!s->problem[0]) diagnostic(s->problem, problem, fallback);
    s->stopping = true;
    vm_crawl_pacing_close(s->template.crawl_pacing);
    vm_crawl_registry_close(s->registry);
    for (size_t i = 0; i < s->width; i++)
        if (s->pages[i] && !vm_crawl_invocation_done(s->pages[i])) vm_crawl_invocation_stop(s->pages[i], CRAWL_STOP_REQUESTED);
}
static void callback_clear(VMCrawlSchedule *s)
{
    vm_execution_destroy(s->callback); s->callback = NULL;
    if (!vm_coverage_run_close(s->callback_vm.coverage_run)) vm_coverage_gap(s->template.coverage);
    s->callback_vm.coverage_run = NULL; s->callback_vm.coverage = NULL;
}
static bool callback_start(VMCrawlSchedule *s, CallbackKind kind, Value *callable, Value **args, size_t count, uint64_t deadline)
{
    s->kind = kind; s->callback_deadline = deadline;
    s->callback_vm = s->template;
    s->callback_vm.coverage_run = vm_coverage_child(s->template.coverage_run, s->template.program, NULL, 0, "crawl schedule callback\n");
    s->callback_vm.coverage = vm_coverage_run_collector(s->callback_vm.coverage_run);
    s->callback = vm_execution_create_callable_async(&s->callback_vm,
        vm_resolve_callable(&s->callback_vm, callable, count), args, count, NULL, NULL, &s->error);
    if (!s->callback) return false;
    if (s->network) vm_execution_enable_tcp(s->callback);
    if (s->filesystem) vm_execution_enable_filesystem(s->callback);
    if (s->console) vm_execution_enable_console(s->callback);
    return true;
}
static void retire(VMCrawlSchedule *s, size_t i)
{
    VMCrawlInvocation *p = s->pages[i];
    PageSummary *r = &s->summaries[s->order[i]];
    VMTaskStatus status = vm_crawl_invocation_status(p);
    Value *result = vm_crawl_invocation_result(p);
    r->handler = status == TASK_CANCELLED ? 3 : status == TASK_TRAPPED || status == TASK_EXITED ? 2 :
        result && !strcmp(result->as.named.name, "Error") ? 1 : 0;
    if (r->handler == 1) diagnostic(r->detail, result->as.named.values[0], "handler diagnostic is empty, contains NUL or exceeds 1024 bytes");
    if (r->handler == 2) {
        const char *error = vm_crawl_invocation_error(p);
        diagnostic(r->detail, NULL, status == TASK_EXITED ? "crawl handler exited" : error ? error : "crawl handler trapped");
    }
    r->stop = vm_crawl_invocation_stop_reason(p);
    r->delivery = vm_crawl_invocation_report(p);
    if (!vm_crawl_invocation_begin_finalise(p) || !vm_crawl_invocation_finish(p, NULL) || !vm_crawl_invocation_destroy(p)) {
        s->error = "crawl page retirement failed"; return;
    }
    s->pages[i] = NULL; s->active--; s->empty = false;
}
static void admit(VMCrawlSchedule *s, Value *context, Value *handler, uint64_t now)
{
    s->offered++;
    if (s->admitted == s->maximum) { stop(s, NULL, "crawl request limit reached"); return; }
    size_t slot = 0;
    while (slot < s->width && s->pages[slot]) slot++;
    if (slot == s->width) { s->error = "crawl has no free slot"; return; }
    VMCrawlInvocationLimits limits = s->limits;
    limits.deadline = now + s->timeout < s->deadline ? now + s->timeout : s->deadline;
    const char *error = NULL;
    VMCrawlInvocation *p = handler
        ? vm_crawl_invocation_create_callable(&s->template, handler, context, limits, &error)
        : vm_crawl_invocation_create(&s->template, s->handler, context, limits, &error);
    if (!p) { stop(s, NULL, error ? error : "crawl context admission failed"); return; }
    s->pages[slot] = p; s->page_deadlines[slot] = limits.deadline;
    s->order[slot] = s->admitted++; s->active++; s->empty = false;
    if (!vm_crawl_invocation_start(p)) stop(s, NULL, "crawl worker start failed");
}
static void registry_next(VMCrawlSchedule *s,uint64_t now)
{
    Value *context=NULL, *handler=NULL;
    s->prefer_items=true;
    if(vm_crawl_registry_take(s->registry,&handler,&context)) {
        size_t before=s->admitted;
        admit(s,context,handler,now);
        if(s->admitted>before) vm_crawl_registry_commit(s->registry);
        release(context); release(handler);
    }
    else s->empty=true;
}
static void build_result(VMCrawlSchedule *s)
{
    Value **pages = calloc(s->admitted ? s->admitted : 1, sizeof(*pages));
    if (!pages) { s->error = "native VM out of memory"; return; }
    VMSchemaHandle *type = vm_schema_handle_argument(s->array_type, 0);
    for (size_t i = 0; i < s->admitted && !s->error; i++) {
        PageSummary *p = &s->summaries[i];
        Value *fields[] = {value_size(p->handler), text(p->detail), value_size(p->stop ? p->stop : s->sink_failed ? CRAWL_STOP_SINK : CRAWL_STOP_NONE),
            value_size(p->delivery.accepted), value_size(p->delivery.acknowledged), value_size(p->delivery.rejected),
            value_size(p->delivery.failed), value_size(p->delivery.unknown), value_bool(s->sink_failed), text(s->sink_detail)};
        for (size_t j = 0; j < 10; j++) if (!fields[j]) s->error = "native VM out of memory";
        if (!s->error && vm_schema_record_create(type, fields, 10, &pages[i]) != SCHEMA_OK) s->error = "crawl page report construction failed";
        for (size_t j = 0; j < 10; j++) release(fields[j]);
    }
    Value *fields[] = {value_sequence(V_ARRAY, pages, s->admitted), value_size(s->offered), text(s->problem), value_bool(s->drained), value_bool(s->sink_failed), text(s->sink_detail)};
    Value *summary = NULL;
    for (size_t i = 0; i < 6; i++) if (!fields[i]) s->error = "native VM out of memory";
    if (!s->error && (vm_schema_record_create(vm_schema_handle_argument(s->result_type, 0), fields, 6, &summary) != SCHEMA_OK ||
        vm_schema_variant_create(s->result_type, 0, &summary, 1, &s->result) != SCHEMA_OK)) s->error = "crawl schedule report construction failed";
    release(summary);
    for (size_t i = 0; i < 6; i++) release(fields[i]);
    for (size_t i = 0; i < s->admitted; i++) release(pages[i]);
    free(pages);
}
static VMCrawlSchedule *schedule_new(const VM *vm, Value **a, VMSchemaHandle *result, bool network, bool filesystem, bool console, bool routed, const char **error)
{
    *error = "invalid crawl schedule contract";
    if (!vm || (!routed && !typed_crawl_schedule_arguments(a, result)) || a[4]->kind != V_RECORD || a[4]->as.named.count != 4) return NULL;
    Value *page = a[4]->as.named.values[0];
    if (page->kind != V_RECORD || page->as.named.count != 5) return NULL;
    size_t limits[5], bounds[3];
    for (size_t i = 0; i < 5; i++) if (!value_index(page->as.named.values[i], &limits[i]) || !limits[i]) return NULL;
    for (size_t i = 0; i < 3; i++) if (!value_index(a[4]->as.named.values[i+1], &bounds[i]) || !bounds[i]) return NULL;
    if (limits[0] > 16777216 || limits[1] > 16777216 || limits[2] > 65536 || limits[3] > 1048576 || limits[4] > 60000 ||
        bounds[0] > 16 || bounds[1] > 4096 || bounds[2] > 3600000) { *error = "crawl schedule limits exceed runtime bounds"; return NULL; }
    VMCallable handler = routed ? (VMCallable){0} : vm_resolve_callable(vm, a[0], 2);
    if ((!routed && (!handler.function || !handler.closure || handler.closure->as.named.count || handler.closure->as.named.schema_call ||
        !vm_resolve_callable(vm, a[1], 0).function)) || !vm_resolve_callable(vm, a[2], 1).function || !vm_resolve_callable(vm, a[3], 0).function) return NULL;
    uint64_t now;
    if (!clock_ms(&now)) { *error = "crawl clock unavailable"; return NULL; }
    VMCrawlSchedule *s = calloc(1, sizeof(*s));
    if (!s) { *error = "native VM out of memory"; return NULL; }
    s->width = bounds[0]; s->maximum = bounds[1]; s->deadline = now + bounds[2]; s->timeout = limits[4];
    s->limits = (VMCrawlInvocationLimits){limits[0],limits[1],limits[2],limits[3],0,network};
    s->template = (VM){.program=vm->program, .argc=vm->argc, .argv=vm->argv, .env_count=vm->env_count, .environment=vm->environment,
        .http_runtime=vm->http_runtime, .coverage=vm->coverage, .coverage_run=vm->coverage_run,
        .crawl_registries=vm->crawl_registries, .crawl_registries_borrowed=true};
    s->template.crawl_pacing=vm_crawl_pacing_create();
    if(!s->template.crawl_pacing) { *error="crawl pacing allocation failed"; vm_crawl_schedule_destroy(s); return NULL; }
    s->handler = handler.function; s->network = network; s->filesystem = filesystem; s->console = console;
    s->next = routed ? NULL : retain(a[1]); s->sink = retain(a[2]); s->finish = retain(a[3]);
    s->summaries = calloc(s->maximum, sizeof(*s->summaries));
    if (!s->summaries || !vm_schema_handle_retain(result)) goto fail;
    s->result_type = result;
    if (vm_schema_record_field(vm_schema_handle_argument(result, 0), 0, &s->array_type) != SCHEMA_OK) goto fail;
    if (routed) {
        s->registry=vm_crawl_registry_claim(vm,a[0],bounds[1],error);
        if(!s->registry) { vm_crawl_schedule_destroy(s); return NULL; }
        s->template.crawl_active_registry=s->registry;
    }
    *error = NULL; return s;
fail:
    *error = "crawl schedule allocation failed"; vm_crawl_schedule_destroy(s); return NULL;
}
bool vm_crawl_schedule_poll(VMCrawlSchedule *s)
{
    if (!s || s->error || s->result) return true;
    s->idle = false;
    uint64_t now;
    if (!clock_ms(&now)) { s->error = "crawl clock unavailable"; return true; }
    if (!s->finalising && now >= s->deadline) stop(s, NULL, "crawl schedule deadline expired");
    bool pages_idle = true;
    for (size_t i = 0; i < s->width; i++) if (s->pages[i]) {
        if (!vm_crawl_invocation_pump(s->pages[i], now, 2048)) { s->error = "crawl worker progress failed"; return true; }
        if (vm_crawl_invocation_stop_reason(s->pages[i]) != CRAWL_STOP_NONE) stop(s, NULL, "crawl page stopped");
        if (!vm_crawl_invocation_done(s->pages[i]) && vm_crawl_invocation_status(s->pages[i]) != TASK_WAITING) pages_idle = false;
    }
    if (s->callback) {
        bool expired = now >= s->callback_deadline || (s->stopping && s->kind == CALLBACK_NEXT);
        VMExecutionStatus status = VM_TRAPPED;
        if (!expired) {
            vm_execution_poll_network(s->callback, 0); vm_execution_poll_filesystem(s->callback); vm_execution_poll_console(s->callback);
            status = vm_execution_advance(s->callback, 2048);
            if (status != VM_COMPLETED && status != VM_TRAPPED && status != VM_EXITED) { s->idle = pages_idle && status == VM_WAITING; return false; }
        }
        Value *result = expired ? NULL : vm_execution_result(s->callback);
        bool ok = status == VM_COMPLETED && result && result->kind == V_VARIANT && !strcmp(result->as.named.name, "Ok");
        if (s->kind == CALLBACK_NEXT) {
            s->prefer_items = true;
            if (!ok) stop(s, status == VM_COMPLETED && result ? result->as.named.values[0] : NULL, expired ? "crawl provider deadline expired" : "crawl provider trapped or exited");
            else {
                Value *option = result->as.named.values[0];
                if (!strcmp(option->as.named.name, "Some")) admit(s, option->as.named.values[0], NULL, now);
                else s->empty = true;
            }
        } else if (s->kind == CALLBACK_FINISH) {
            s->sink_failed = !ok;
            if (!ok) diagnostic(s->sink_detail, status == VM_COMPLETED && result ? result->as.named.values[0] : NULL,
                expired ? "sink finalisation deadline expired" : "sink finalisation trapped or exited");
        }
        callback_clear(s); /* Quiesce before resolving borrowed output. */
        if (s->kind == CALLBACK_ITEM) {
            if (!vm_crawl_invocation_resolve(s->pages[s->serving], s->ticket, ok ? CRAWL_ITEM_ACKNOWLEDGED : CRAWL_ITEM_UNKNOWN)) { s->error = "crawl item resolution failed"; return true; }
            s->submitted = false; s->empty = false; s->prefer_items = false;
            if (!ok) stop(s, NULL, "crawl sink item failed");
        }
        if (s->kind == CALLBACK_FINISH) { build_result(s); return true; }
    }
    for (size_t i = 0; i < s->width; i++) if (s->pages[i] && vm_crawl_invocation_done(s->pages[i])) {
        retire(s, i); if (s->error) return true;
    }
    bool replenish = !s->stopping && !s->empty && s->active < s->width;
    if (replenish && !s->prefer_items) {
        if(s->registry) { registry_next(s,now); return s->error!=NULL; }
        if (!callback_start(s, CALLBACK_NEXT, s->next, NULL, 0, s->deadline)) return true;
        return false;
    }
    for (size_t i = 0; i < s->width; i++) {
        size_t index = (s->cursor + i) % s->width;
        Value *item = NULL;
        if (!s->pages[index] || !vm_crawl_invocation_take(s->pages[index], &s->ticket, &item)) continue;
        s->serving = index; s->cursor = (index + 1) % s->width; s->submitted = true;
        if (!callback_start(s, CALLBACK_ITEM, s->sink, &item, 1, s->page_deadlines[index])) return true;
        return false;
    }
    if (replenish) {
        if(s->registry) { registry_next(s,now); return s->error!=NULL; }
        if (!callback_start(s, CALLBACK_NEXT, s->next, NULL, 0, s->deadline)) return true;
        return false;
    }
    if (!s->active && (s->stopping || s->empty)) {
        vm_crawl_pacing_close(s->template.crawl_pacing);
        s->drained = !s->stopping && s->empty; s->finalising = true;
        vm_crawl_registry_close(s->registry);
        if (!callback_start(s, CALLBACK_FINISH, s->finish, NULL, 0, now + s->timeout)) return true;
        return false;
    }
    s->idle = pages_idle;
    return false;
}
bool vm_crawl_schedule_idle(const VMCrawlSchedule *s) { return s && s->idle; }
Value *vm_crawl_schedule_result(const VMCrawlSchedule *s) { return s ? s->result : NULL; }
const char *vm_crawl_schedule_error(const VMCrawlSchedule *s) { return s ? s->error : "crawl schedule unavailable"; }
void vm_crawl_schedule_destroy(VMCrawlSchedule *s)
{
    if (!s) return;
    for (size_t i = 0; i < s->width; i++) if (s->pages[i]) vm_crawl_invocation_stop(s->pages[i], CRAWL_STOP_REQUESTED);
    callback_clear(s);
    if (s->submitted) vm_crawl_invocation_resolve(s->pages[s->serving], s->ticket, CRAWL_ITEM_UNKNOWN);
    for (size_t i = 0; i < s->width; i++) if (s->pages[i]) {
        vm_crawl_invocation_begin_finalise(s->pages[i]); vm_crawl_invocation_finish(s->pages[i], "crawl caller cancelled"); vm_crawl_invocation_destroy(s->pages[i]);
    }
    release(s->next); release(s->sink); release(s->finish); release(s->result);
    vm_schema_handle_release(s->array_type); vm_schema_handle_release(s->result_type);
    vm_crawl_registry_close(s->registry);
    vm_crawl_pacing_destroy(s->template.crawl_pacing);
    free(s->summaries); free(s);
}

VMCrawlSchedule *vm_crawl_schedule_new(const VM *vm, Value **a, VMSchemaHandle *result, bool network, bool filesystem, bool console, const char **error)
{ return schedule_new(vm,a,result,network,filesystem,console,false,error); }
VMCrawlSchedule *vm_crawl_routes_new(const VM *vm, Value **a, VMSchemaHandle *result, bool network, bool filesystem, bool console, const char **error)
{
    *error="invalid routed schedule contract";
    if(!typed_crawl_registry_arguments(a,result,3)) return NULL;
    Value *arguments[]={a[0],NULL,a[1],a[2],a[3]};
    return schedule_new(vm,arguments,result,network,filesystem,console,true,error);
}

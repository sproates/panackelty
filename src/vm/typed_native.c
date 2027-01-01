#include "typed_native.h"
#include "scoped_control.h"
#include "vm.h"
#include "http_state.h"
#include "value.h"
#include <string.h>
#include <stdlib.h>

int typed_native_result_id(const char *name)
{
    if (!name) return -1;
    static const char *const names[] = {"path_to_text", "path_append", "path_filename", "duration_from_seconds", "path_from_text", "path_from_native"};
    for (int i = 0; i < TYPED_NATIVE_RESULT_COUNT; i++) {
        if (name[0] == names[i][0] && !strcmp(name, names[i])) return i;
    }
    return -1;
}

/* Match the entire canonical enum declaration, including generic payload slots.
 * A matching display name alone never grants nominal construction authority. */
static bool enum_contract(const VMSchemaOwner *owner, uint32_t declaration, const char *name,
                          uint32_t arity, const char *const *variants, size_t count,
                          bool option, bool result)
{
    const VMSchemaRecord *record = vm_schema_record(owner, declaration);
    const VMSchemaEnum *group = vm_schema_enum(owner, declaration);
    uint32_t parameters;
    if (!record || !group || record->package != SCHEMA_TOOLCHAIN ||
        strcmp(record->package_name, "") || strcmp(record->package_version, "") ||
        strcmp(record->module, "core.panack") || strcmp(record->name, name) || record->field_count ||
        !vm_schema_binder(owner, record->binder, &parameters) || parameters != arity ||
        group->variant_count != count) return false;
    for (size_t i = 0; i < count; i++) {
        const VMSchemaVariant *variant = vm_schema_variant(owner, group->variant_start + i);
        size_t payloads = result || (option && i == 1) ? 1 : 0;
        if (!variant || strcmp(variant->name, variants[i]) || variant->payload_count != payloads) return false;
        if (payloads) {
            uint32_t expression;
            if (!vm_schema_payload(owner, variant->payload_start, &expression)) return false;
            const VMSchemaType *type = vm_schema_type(owner, expression);
            if (!type || type->kind != SCHEMA_PARAMETER || type->binder != record->binder ||
                type->target != (result ? i : 0) || type->argument_count) return false;
        }
    }
    return true;
}

bool typed_native_result_schema(const VMSchemaOwner *owner, int operation, uint32_t expression)
{
    if (operation < 0 || operation >= TYPED_NATIVE_RESULT_COUNT) return false;
    const VMSchemaType *type = vm_schema_type(owner, expression);
    bool option = operation == 2;
    static const char *const result_names[] = {"Ok", "Error"};
    static const char *const option_names[] = {"None", "Some"};
    static const char *const path_errors[] = {"EmptyPath", "PathContainsNul", "PathNotUtf8", "AbsolutePathAppend"};
    static const char *const duration_errors[] = {"FractionalNanosecond", "ZeroDurationDivisor"};
    if (!type || type->kind != SCHEMA_NOMINAL || type->argument_count != (option ? 1u : 2u) ||
        !enum_contract(owner, type->target, option ? "Option" : "Result", option ? 1 : 2,
                       option ? option_names : result_names, 2, option, !option)) return false;
    uint32_t argument;
    if (!vm_schema_argument(owner, type->argument_start, &argument)) return false;
    const VMSchemaType *success = vm_schema_type(owner, argument);
    VMSchemaCore core = operation == 0 ? SCHEMA_STR : operation == 3 ? SCHEMA_DURATION : SCHEMA_PATH;
    if (!success || success->kind != SCHEMA_CORE || success->target != (uint32_t)core || success->argument_count) return false;
    if (option) return true;
    if (!vm_schema_argument(owner, type->argument_start + 1, &argument)) return false;
    const VMSchemaType *failure = vm_schema_type(owner, argument);
    bool duration = operation == 3;
    return failure && failure->kind == SCHEMA_NOMINAL && !failure->argument_count &&
        enum_contract(owner, failure->target, duration ? "DurationError" : "PathError", 0,
                      duration ? duration_errors : path_errors, duration ? 2 : 4, false, false);
}

bool typed_native_find_result(const VMSchemaOwner *owner, int operation, uint32_t *expression)
{
    for (uint32_t i = 0; vm_schema_type(owner, i); i++) {
        if (typed_native_result_schema(owner, operation, i)) { *expression = i; return true; }
    }
    return false;
}

static bool raw_variant(const Value *value, const char *name, size_t count)
{
    return value && value->kind == V_VARIANT && !value_schema(value) &&
        value->as.named.name && !strcmp(value->as.named.name, name) && value->as.named.count == count;
}

VMSchemaStatus typed_native_result(VMSchemaOwner *owner, int operation, uint32_t expression,
                                  const Value *native, Value **out)
{
    *out = NULL;
    if (!typed_native_result_schema(owner, operation, expression)) return SCHEMA_INVALID;
    VMSchemaHandle *type = NULL, *error_type = NULL;
    Value *error = NULL;
    VMSchemaStatus status = vm_schema_resolve(owner, expression, VM_SCHEMA_CLOSED, NULL, 0, &type);
    if (status != SCHEMA_OK) return status;
    if (operation == 2 && raw_variant(native, "None", 0)) {
        status = vm_schema_variant_create(type, 0, NULL, 0, out);
    } else if (raw_variant(native, operation == 2 ? "Some" : "Ok", 1)) {
        status = vm_schema_variant_create(type, operation == 2 ? 1 : 0, native->as.named.values, 1, out);
    } else if (operation != 2 && raw_variant(native, "Error", 1)) {
        size_t variant = operation == 0 ? 2 : operation == 1 ? 3 : 0;
        const char *name = operation == 0 ? "PathNotUtf8" : operation == 1 ? "AbsolutePathAppend" : "FractionalNanosecond";
        if (operation == 4 || operation == 5) {
            variant = raw_variant(native->as.named.values[0], "EmptyPath", 0) ? 0 : 1;
            name = variant == 0 ? "EmptyPath" : "PathContainsNul";
        }
        if (!raw_variant(native->as.named.values[0], name, 0)) status = SCHEMA_INVALID;
        else {
            status = vm_schema_variant_payload(type, 1, 0, &error_type);
            if (status == SCHEMA_OK) status = vm_schema_variant_create(error_type, variant, NULL, 0, &error);
            if (status == SCHEMA_OK) status = vm_schema_variant_create(type, 1, &error, 1, out);
        }
    } else status = SCHEMA_INVALID;
    release(error);
    vm_schema_handle_release(error_type);
    vm_schema_handle_release(type);
    return status;
}

bool typed_state_creator(const char *name)
{
    return name && (!strcmp(name, "state_create") || !strcmp(name, "state_create_async"));
}

bool typed_state_access(const char *name)
{
    return name && (!strcmp(name, "state_read") || !strcmp(name, "state_update") ||
        !strcmp(name, "state_read_async") || !strcmp(name, "state_update_async"));
}

bool typed_worker_native(const char *name)
{
    return name && (!strcmp(name, "worker_send_async") || !strcmp(name, "worker_receive_async") ||
        !strcmp(name, "worker_send_value_async") || !strcmp(name, "worker_receive_value_async") ||
        !strcmp(name, "worker_crawl_run_async") || !strcmp(name, "worker_crawl_batch_async") || !strcmp(name, "worker_crawl_registry_status_async") || !strcmp(name, "worker_crawl_registry_async") || !strcmp(name, "worker_crawl_route_async") || !strcmp(name, "worker_crawl_submit_async") || !strcmp(name, "worker_crawl_routes_async") || !strcmp(name, "worker_crawl_schedule_async"));
}

bool typed_worker_result_schema(const VMSchemaOwner *owner, uint32_t expression, bool send)
{
    static const char *const names[] = {"Ok", "Error"};
    const VMSchemaType *type = vm_schema_type(owner, expression);
    uint32_t success, failure;
    if (!type || type->kind != SCHEMA_NOMINAL || type->argument_count != 2 ||
        !enum_contract(owner, type->target, "Result", 2, names, 2, false, true) ||
        !vm_schema_argument(owner, type->argument_start, &success) ||
        !vm_schema_argument(owner, type->argument_start + 1, &failure)) return false;
    const VMSchemaType *error = vm_schema_type(owner, failure);
    const VMSchemaType *value = vm_schema_type(owner, success);
    return error && error->kind == SCHEMA_CORE && error->target == SCHEMA_STR &&
        (!send || (value && value->kind == SCHEMA_CORE && value->target == SCHEMA_UNIT));
}

bool typed_result_contract(VMSchemaHandle *type)
{
    static const char *const names[] = {"Ok", "Error"};
    return type && vm_schema_handle_kind(type) == SCHEMA_NOMINAL && vm_schema_handle_arity(type) == 2 &&
        enum_contract(vm_schema_handle_owner(type), vm_schema_handle_target(type), "Result", 2,
                      names, 2, false, true);
}

static bool worker_result_type(VMSchemaHandle *type)
{
    if (!typed_result_contract(type)) return false;
    VMSchemaHandle *failure = vm_schema_handle_argument(type, 1);
    return vm_schema_handle_kind(failure) == SCHEMA_CORE && vm_schema_handle_target(failure) == SCHEMA_STR;
}

bool typed_worker_result_contract(VMSchemaHandle *result, VMSchemaHandle *endpoint, bool send)
{
    if (!worker_result_type(result) || vm_schema_handle_kind(endpoint) != SCHEMA_ENDPOINT ||
        vm_schema_handle_owner(result) != vm_schema_handle_owner(endpoint)) return false;
    VMSchemaHandle *success = vm_schema_handle_argument(result, 0);
    if (send) return vm_schema_handle_kind(success) == SCHEMA_CORE && vm_schema_handle_target(success) == SCHEMA_UNIT;
    bool equal = false;
    return vm_schema_handle_equal(success, vm_schema_handle_argument(endpoint, 0), &equal) == SCHEMA_OK && equal;
}

VMSchemaStatus typed_worker_result(VMSchemaHandle *type, const Value *native, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!worker_result_type(type)) return SCHEMA_INVALID;
    size_t variant;
    if (raw_variant(native, "Ok", 1)) variant = 0;
    else if (raw_variant(native, "Error", 1)) variant = 1;
    else return SCHEMA_INVALID;
    return vm_schema_variant_create(type, variant, native->as.named.values, 1, out);
}

int typed_tcp_native(const char *name)
{
    static const char *const names[] = {"tcp_exchange", "tcp_serve", "tcp_serve_stream", "tcp_server_read_chunk", "tcp_service"};
    if (name) for (int i = 0; i < 5; i++) if (!strcmp(name, names[i])) return i;
    return -1;
}

const char *typed_tcp_backend(const char *name)
{
    static const char *const names[] = {"$tcp_exchange", "$tcp_serve", "$tcp_serve_stream", "$tcp_server_read_chunk", "tcp_service"};
    int operation = typed_tcp_native(name);
    return operation < 0 ? "" : names[operation];
}

/* The same signature matcher handles open verifier expressions and closed
 * runtime handles. Only the context slot may contain arbitrary user types. */
typedef struct { const VMSchemaOwner *owner; VMSchemaHandle *handle; uint32_t expression; } TcpType;
static VMSchemaTypeKind tcp_kind(TcpType t)
{
    const VMSchemaType *s = vm_schema_type(t.owner, t.expression);
    return t.handle ? vm_schema_handle_kind(t.handle) : s ? s->kind : (VMSchemaTypeKind)-1;
}
static uint32_t tcp_target(TcpType t)
{
    const VMSchemaType *s = vm_schema_type(t.owner, t.expression);
    return t.handle ? vm_schema_handle_target(t.handle) : s ? s->target : UINT32_MAX;
}
static size_t tcp_arity(TcpType t)
{
    const VMSchemaType *s = vm_schema_type(t.owner, t.expression);
    return t.handle ? vm_schema_handle_arity(t.handle) : s ? s->argument_count : SIZE_MAX;
}
static TcpType tcp_child(TcpType t, size_t i)
{
    if (t.handle) return (TcpType){t.owner, vm_schema_handle_argument(t.handle, i), UINT32_MAX};
    const VMSchemaType *s = vm_schema_type(t.owner, t.expression);
    uint32_t expression = UINT32_MAX;
    if (s && i < s->argument_count) vm_schema_argument(t.owner, s->argument_start + i, &expression);
    return (TcpType){t.owner, NULL, expression};
}
static bool tcp_core(TcpType t, VMSchemaCore core)
{ return tcp_kind(t) == SCHEMA_CORE && tcp_target(t) == (uint32_t)core && tcp_arity(t) == 0; }
static bool tcp_result(TcpType t)
{
    static const char *const names[] = {"Ok", "Error"};
    return tcp_kind(t) == SCHEMA_NOMINAL && tcp_arity(t) == 2 &&
        enum_contract(t.owner, tcp_target(t), "Result", 2, names, 2, false, true) &&
        tcp_core(tcp_child(t, 1), SCHEMA_STR);
}
static bool tcp_record(TcpType t, int shape)
{
    static const char *const names[] = {"TcpServerLimits", "TcpServiceLimits", "TcpServiceReady", "TcpServiceSummary"};
    static const char *const fields[][7] = {
        {"clients", "concurrency", "request_limit", "response_limit", "client_timeout_ms", "admission_timeout_ms", "drain_ms"},
        {"concurrency", "request_limit", "response_limit", "client_timeout_ms", "drain_ms"},
        {"address", "port"}, {"accepted", "succeeded", "failed"}};
    static const size_t counts[] = {7, 5, 2, 3};
    const VMSchemaRecord *r = vm_schema_record(t.owner, tcp_target(t));
    uint32_t arity;
    if (tcp_kind(t) != SCHEMA_NOMINAL || tcp_arity(t) || !r ||
        vm_schema_enum(t.owner, tcp_target(t)) || vm_schema_guard(t.owner, tcp_target(t)) ||
        r->package != SCHEMA_TOOLCHAIN || strcmp(r->package_name, "") || strcmp(r->package_version, "") ||
        strcmp(r->module, shape ? "tcp_service.panack" : "tcp.panack") ||
        strcmp(r->name, names[shape]) || r->field_count != counts[shape] ||
        !vm_schema_binder(t.owner, r->binder, &arity) || arity) return false;
    for (size_t i = 0; i < counts[shape]; i++) {
        const VMSchemaField *field = vm_schema_field(t.owner, r->field_start + i);
        if (!field || strcmp(field->name, fields[shape][i]) ||
            !tcp_core((TcpType){t.owner, NULL, field->type}, shape == 2 && i == 0 ? SCHEMA_STR : SCHEMA_NAT)) return false;
    }
    return true;
}
static bool tcp_same(TcpType a, TcpType b, size_t *work)
{
    if (++*work > VM_SCHEMA_MAX_COMPARE_WORK || a.owner != b.owner) return false;
    if (a.handle && b.handle) {
        bool same = false;
        return vm_schema_handle_equal(a.handle, b.handle, &same) == SCHEMA_OK && same;
    }
    if (tcp_kind(a) != tcp_kind(b) || tcp_target(a) != tcp_target(b) || tcp_arity(a) != tcp_arity(b)) return false;
    const VMSchemaType *x = vm_schema_type(a.owner, a.expression), *y = vm_schema_type(b.owner, b.expression);
    if (!x || !y || x->binder != y->binder) return false;
    for (size_t i = 0; i < tcp_arity(a); i++) if (!tcp_same(tcp_child(a, i), tcp_child(b, i), work)) return false;
    return true;
}
static bool tcp_callback(TcpType t, bool ready, bool bytes)
{
    return tcp_kind(t) == SCHEMA_CALLABLE && tcp_target(t) == SCHEMA_ASYNC && tcp_arity(t) == 2 &&
        (!ready || tcp_record(tcp_child(t, 0), 2)) && (!bytes || tcp_core(tcp_child(t, 0), SCHEMA_BYTES)) &&
        tcp_result(tcp_child(t, 1)) && tcp_core(tcp_child(tcp_child(t, 1), 0), ready ? SCHEMA_UNIT : SCHEMA_BYTES);
}
static bool tcp_signature(int op, TcpType *a, size_t count, TcpType r)
{
    static const size_t arities[] = {5, 4, 5, 1, 6};
    if (op < 0 || op >= 5 || count != arities[op] || !tcp_result(r)) return false;
    for (size_t i = 0; i < count; i++) if (a[i].owner != r.owner) return false;
    if (op == 3) return tcp_core(a[0], SCHEMA_NAT) && tcp_core(tcp_child(r, 0), SCHEMA_BYTES);
    if (!tcp_core(a[0], SCHEMA_STR) || !tcp_core(a[1], SCHEMA_NAT)) return false;
    if (op == 0) return tcp_core(a[2], SCHEMA_BYTES) && tcp_core(a[3], SCHEMA_NAT) &&
        tcp_core(a[4], SCHEMA_NAT) && tcp_core(tcp_child(r, 0), SCHEMA_BYTES);
    if (!tcp_callback(a[2], false, op == 1)) return false;
    size_t work = 0;
    if (op != 1 && !tcp_same(tcp_child(a[2], 0), a[3], &work)) return false;
    if (!tcp_record(a[op == 1 ? 3 : 4], op == 4 ? 1 : 0)) return false;
    if (op == 4) return tcp_callback(a[5], true, false) && tcp_record(tcp_child(r, 0), 3);
    TcpType array = tcp_child(r, 0), item = tcp_child(array, 0);
    return tcp_kind(array) == SCHEMA_COLLECTION && tcp_target(array) == SCHEMA_ARRAY && tcp_arity(array) == 1 &&
        tcp_result(item) && tcp_core(tcp_child(item, 0), SCHEMA_UNIT);
}
bool typed_tcp_schema(const VMSchemaOwner *owner, int op, const uint32_t *arguments, size_t count, uint32_t result)
{
    if (count > VM_SCHEMA_MAX_ARITY || (count && !arguments)) return false;
    TcpType types[VM_SCHEMA_MAX_ARITY];
    for (size_t i = 0; i < count; i++) types[i] = (TcpType){owner, NULL, arguments[i]};
    return tcp_signature(op, types, count, (TcpType){owner, NULL, result});
}
bool typed_tcp_contract(int op, VMSchemaHandle *const *arguments, size_t count, VMSchemaHandle *result)
{
    if (!result || count > VM_SCHEMA_MAX_ARITY || (count && !arguments)) return false;
    TcpType types[VM_SCHEMA_MAX_ARITY];
    for (size_t i = 0; i < count; i++) {
        if (!arguments[i]) return false;
        types[i] = (TcpType){vm_schema_handle_owner(arguments[i]), arguments[i], UINT32_MAX};
    }
    return tcp_signature(op, types, count, (TcpType){vm_schema_handle_owner(result), result, UINT32_MAX});
}
bool typed_tcp_callback(VMSchemaHandle *type, bool ready, bool bytes)
{
    return type && tcp_callback((TcpType){vm_schema_handle_owner(type), type, UINT32_MAX}, ready, bytes);
}

/* Deliberately not a general source-value adoption API: this finite grammar
 * describes only TCP adapter-owned results, arrays and summary records. */
VMSchemaStatus typed_tcp_result(VMSchemaHandle *type, const Value *native, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    TcpType t = {vm_schema_handle_owner(type), type, UINT32_MAX};
    if (!type || !tcp_result(t) || !native || value_schema(native)) return SCHEMA_INVALID;
    if (raw_variant(native, "Error", 1)) return vm_schema_variant_create(type, 1, native->as.named.values, 1, out);
    if (!raw_variant(native, "Ok", 1)) return SCHEMA_INVALID;
    VMSchemaHandle *payload_type = vm_schema_handle_argument(type, 0);
    const Value *payload = native->as.named.values[0];
    if (!payload) return SCHEMA_INVALID;
    Value *checked = NULL;
    VMSchemaStatus status = SCHEMA_INVALID;
    TcpType pt = tcp_child(t, 0);
    if (tcp_core(pt, SCHEMA_BYTES) || tcp_core(pt, SCHEMA_UNIT)) {
        return vm_schema_variant_create(type, 0, native->as.named.values, 1, out);
    } else if (tcp_record(pt, 3) && payload->kind == V_RECORD && !value_schema(payload) &&
               payload->as.named.name && !strcmp(payload->as.named.name, "TcpServiceSummary") && payload->as.named.count == 3) {
        static const char *const fields[] = {"accepted", "succeeded", "failed"};
        for (size_t i = 0; i < 3; i++) if (!payload->as.named.names || !payload->as.named.names[i] ||
            strcmp(payload->as.named.names[i], fields[i])) return SCHEMA_INVALID;
        status = vm_schema_record_create(payload_type, payload->as.named.values, 3, &checked);
    } else if (tcp_kind(pt) == SCHEMA_COLLECTION && tcp_target(pt) == SCHEMA_ARRAY &&
               payload->kind == V_ARRAY && !value_schema(payload)) {
        VMSchemaHandle *item_type = vm_schema_handle_argument(payload_type, 0);
        TcpType item = tcp_child(pt, 0);
        if (!tcp_result(item) || !tcp_core(tcp_child(item, 0), SCHEMA_UNIT)) return SCHEMA_INVALID;
        size_t count = payload->as.sequence.count;
        if (count > VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
        Value **items = count ? calloc(count, sizeof(*items)) : NULL;
        if (count && !items) return SCHEMA_NO_MEMORY;
        status = SCHEMA_OK;
        for (size_t i = 0; i < count && status == SCHEMA_OK; i++)
            status = typed_tcp_result(item_type, payload->as.sequence.items[i], &items[i]);
        if (status == SCHEMA_OK) {
            checked = value_sequence(V_ARRAY, items, count);
            if (!checked) status = SCHEMA_NO_MEMORY;
        }
        for (size_t i = 0; i < count; i++) release(items[i]);
        free(items);
    }
    if (status == SCHEMA_OK) status = vm_schema_variant_create(type, 0, &checked, 1, out);
    release(checked);
    return status;
}

int typed_http_native(const char *name)
{
    if (!name || strncmp(name, "http_", 5)) return -1;
    static const char *const names[] = {"http_state_create","http_state_context","http_state_setup_error",
        "http_state_fail_setup","http_state_register","http_writer_get_status","http_writer_get_headers",
        "http_writer_reject","http_writer_status","http_writer_headers","http_writer_commit",
        "http_connection_writer","http_connection_routes","http_connection_fallback","http_connection_admit",
        "http_connection_invoke","http_listen_ordinary","http_listen_contextual","http_close","http_destroy",
        "http_body","http_body_size","http_body_append","http_connection_continue",
        "http_transport_exchange","http_stream_open","http_stream_read","http_stream_close",
        "http_stream_open_typed","http_stream_read_typed","http_stream_close_typed",
        "http_stream_open_async","http_stream_read_async","http_stream_close_async"};
    for (int i=0;i<34;i++) if (!strcmp(name,names[i])) return i;
    return -1;
}
static bool http_host(TcpType t, VMSchemaHost kind)
{ return tcp_kind(t)==SCHEMA_HOST && tcp_target(t)==(uint32_t)kind && tcp_arity(t)==(kind>=SCHEMA_HTTP_RESPONSE?0u:2u); }
static bool http_same(TcpType a,TcpType b)
{ size_t work=0; return tcp_same(a,b,&work); }
static bool http_result(TcpType t)
{ return tcp_result(t) && tcp_core(tcp_child(t,0),SCHEMA_UNIT); }
static bool http_option(TcpType t,VMSchemaCore payload)
{
    static const char *const names[]={"None","Some"};
    return tcp_kind(t)==SCHEMA_NOMINAL && tcp_arity(t)==1 &&
        enum_contract(t.owner,tcp_target(t),"Option",1,names,2,true,false) && tcp_core(tcp_child(t,0),payload);
}
static bool http_pairs(TcpType t)
{
    if(tcp_kind(t)!=SCHEMA_COLLECTION || tcp_target(t)!=SCHEMA_ARRAY || tcp_arity(t)!=1) return false;
    t=tcp_child(t,0);
    return tcp_kind(t)==SCHEMA_COLLECTION && tcp_target(t)==SCHEMA_ARRAY && tcp_arity(t)==1 && tcp_core(tcp_child(t,0),SCHEMA_STR);
}
static bool http_listener(TcpType state,TcpType worker,bool contextual)
{
    if(!http_host(state,SCHEMA_HTTP_SERVER) || tcp_kind(worker)!=SCHEMA_CALLABLE ||
        tcp_target(worker)!=SCHEMA_ASYNC || tcp_arity(worker)!=2 || !http_result(tcp_child(worker,1))) return false;
    TcpType connection=tcp_child(worker,0), handler=tcp_child(state,1);
    if(!http_host(connection,SCHEMA_HTTP_CONNECTION) || tcp_kind(handler)!=SCHEMA_CALLABLE ||
        tcp_target(handler)!=SCHEMA_ASYNC || tcp_arity(handler)!=(contextual?4u:3u) ||
        !http_result(tcp_child(handler,contextual?3:2))) return false;
    if(contextual ? !http_same(tcp_child(state,0),tcp_child(handler,0)) : !tcp_core(tcp_child(state,0),SCHEMA_UNIT)) return false;
    return http_same(tcp_child(connection,0),tcp_child(handler,contextual?1:0)) &&
        http_same(tcp_child(connection,1),tcp_child(handler,contextual?2:1));
}
static bool http_signature(int op,TcpType *a,size_t count,TcpType r)
{
    static const size_t arities[]={3,1,1,1,4,1,1,1,2,2,2,1,1,1,1,4,2,2,1,1,1,1,4,1,6,6,1,1,6,1,1,6,1,1};
    if(op<0 || op>=34 || count!=arities[op]) return false;
    for(size_t i=0;i<count;i++) if(a[i].owner!=r.owner) return false;
    if(op>=24) {
        if(!tcp_result(r)) return false;
        bool open=op==25||op==28||op==31, modern=op>=28;
        TcpType payload=tcp_child(r,0);
        if(op==24||open) {
            if(!tcp_core(a[0],SCHEMA_STR)||!tcp_core(a[1],SCHEMA_NAT)||!tcp_core(a[2],SCHEMA_BOOL)||
                !tcp_core(a[3],SCHEMA_BYTES)||!tcp_core(a[4],SCHEMA_NAT)||
                !tcp_core(a[5],modern?SCHEMA_DURATION:SCHEMA_NAT)) return false;
            return op==24?tcp_core(payload,SCHEMA_BYTES):modern?http_host(payload,SCHEMA_HTTP_STREAM):tcp_core(payload,SCHEMA_NAT);
        }
        if(modern?!http_host(a[0],SCHEMA_HTTP_STREAM):!tcp_core(a[0],SCHEMA_NAT))return false;
        return tcp_core(payload,(op==27||op==30||op==33)?SCHEMA_UNIT:SCHEMA_BYTES);
    }
    if(op==0) return http_host(r,SCHEMA_HTTP_SERVER) && tcp_core(a[0],SCHEMA_STR) && tcp_core(a[1],SCHEMA_NAT) && http_same(a[2],tcp_child(r,0));
    if(op<=4 || op==18 || op==19) {
        if(!http_host(a[0],SCHEMA_HTTP_SERVER)) return false;
        if(op==1) return http_same(r,tcp_child(a[0],0));
        if(op==2) return http_option(r,SCHEMA_STR);
        if(op==3) return tcp_core(r,SCHEMA_UNIT);
        if(op==4) return tcp_core(r,SCHEMA_UNIT) && tcp_core(a[1],SCHEMA_STR) && tcp_core(a[2],SCHEMA_STR) && http_same(a[3],tcp_child(a[0],1));
        return http_result(r);
    }
    if(op<=10) {
        if(!http_host(a[0],SCHEMA_HTTP_RESPONSE)) return false;
        if(op==5) return tcp_core(r,SCHEMA_NAT);
        if(op==6) return http_pairs(r);
        return tcp_core(r,SCHEMA_UNIT) && (op==7 || (op==8 && tcp_core(a[1],SCHEMA_NAT)) ||
            (op==9 && http_pairs(a[1])) || (op==10 && tcp_core(a[1],SCHEMA_BYTES)));
    }
    if(op==16 || op==17) return http_result(r) && http_listener(a[0],a[1],op==17);
    if(!http_host(a[0],SCHEMA_HTTP_CONNECTION)) return false;
    if(op==11) return http_host(r,SCHEMA_HTTP_RESPONSE);
    if(op==12) return http_pairs(r);
    if(op==13 || op==14) return tcp_core(r,SCHEMA_BOOL);
    if(op==15) return http_option(a[1],SCHEMA_NAT) && http_same(a[2],tcp_child(a[0],0)) &&
        http_same(a[3],tcp_child(a[0],1)) && http_result(r);
    if(op==20) return tcp_core(r,SCHEMA_BYTES);
    if(op==21) return tcp_core(r,SCHEMA_NAT);
    if(op==22) return tcp_core(r,SCHEMA_BOOL) && tcp_core(a[1],SCHEMA_BYTES) && tcp_core(a[2],SCHEMA_NAT) && tcp_core(a[3],SCHEMA_NAT);
    return op==23 && tcp_result(r) && tcp_core(tcp_child(r,0),SCHEMA_BYTES);
}
bool typed_http_schema(const VMSchemaOwner *owner,int op,const uint32_t *arguments,size_t count,uint32_t result)
{
    if(count>VM_SCHEMA_MAX_ARITY || (count && !arguments)) return false;
    TcpType types[VM_SCHEMA_MAX_ARITY];
    for(size_t i=0;i<count;i++) types[i]=(TcpType){owner,NULL,arguments[i]};
    return http_signature(op,types,count,(TcpType){owner,NULL,result});
}
bool typed_http_contract(int op,VMSchemaHandle *const *arguments,size_t count,VMSchemaHandle *result)
{
    if(!result || count>VM_SCHEMA_MAX_ARITY || (count && !arguments)) return false;
    TcpType types[VM_SCHEMA_MAX_ARITY];
    for(size_t i=0;i<count;i++) {
        if(!arguments[i]) return false;
        types[i]=(TcpType){vm_schema_handle_owner(arguments[i]),arguments[i],UINT32_MAX};
    }
    return http_signature(op,types,count,(TcpType){vm_schema_handle_owner(result),result,UINT32_MAX});
}
bool typed_http_listener(VMSchemaHandle *state,VMSchemaHandle *worker,bool contextual)
{
    return state && worker && vm_schema_handle_owner(state)==vm_schema_handle_owner(worker) &&
        http_listener((TcpType){vm_schema_handle_owner(state),state,UINT32_MAX},
                      (TcpType){vm_schema_handle_owner(worker),worker,UINT32_MAX},contextual);
}
VMSchemaStatus typed_http_result(int operation,VMSchemaHandle *type,const Value *native,Value **out)
{
    if(!out) return SCHEMA_INVALID;
    *out=NULL;
    if(operation<0 || operation>=34 || !type || !native) return SCHEMA_INVALID;
    if(operation==2) {
        TcpType t={vm_schema_handle_owner(type),type,UINT32_MAX};
        if(!http_option(t,SCHEMA_STR)) return SCHEMA_INVALID;
        if(raw_variant(native,"None",0)) return vm_schema_variant_create(type,0,NULL,0,out);
        if(raw_variant(native,"Some",1)) return vm_schema_variant_create(type,1,native->as.named.values,1,out);
        return SCHEMA_INVALID;
    }
    if((operation==25||operation==28||operation==31) && value_schema(native)) {
        /* Open commits only after constructing its checked result atomically. */
        bool matches=false;
        VMSchemaStatus status=vm_schema_runtime_check(type,native,&matches);
        if(status==SCHEMA_OK&&matches)*out=retain((Value *)native);
        return status==SCHEMA_OK&&!matches?SCHEMA_INVALID:status;
    }
    if((operation>=16 && operation<=19) || operation==23 || operation>=24) return typed_worker_result(type,native,out);
    bool matches=false;
    VMSchemaStatus status=vm_schema_runtime_check(type,native,&matches);
    if(status==SCHEMA_OK && matches) *out=retain((Value *)native);
    return status==SCHEMA_OK && !matches ? SCHEMA_INVALID : status;
}

bool typed_http_owner(const VM *vm,const Value *value)
{
    bool typed=vm && vm->program && vm->program->verified_typed;
    VMSchemaHandle *contract=http_value_contract(value);
    if(!typed && !contract && (!value || !value_schema(value))) return true;
    bool matches=false;
    return typed && contract && value_schema(value)==contract &&
        vm_schema_handle_owner(contract)==vm->program->schema_owner &&
        vm_schema_runtime_check(contract,value,&matches)==SCHEMA_OK && matches;
}

bool typed_http_selection(const Value *value)
{
    bool matches=false;
    return value && value_schema(value) &&
        http_option((TcpType){vm_schema_handle_owner(value_schema(value)),value_schema(value),UINT32_MAX},SCHEMA_NAT) &&
        vm_schema_runtime_check(value_schema(value),value,&matches)==SCHEMA_OK && matches;
}

const char *typed_http_backend(const char *name)
{ return name&&!strcmp(name,"http_transport_exchange") ? "$http_transport_exchange" : name; }

bool typed_http_stream_result_type(VMSchemaHandle *type,bool modern)
{
    if(!type)return false;
    TcpType t={vm_schema_handle_owner(type),type,UINT32_MAX};
    return tcp_result(t)&&(modern?http_host(tcp_child(t,0),SCHEMA_HTTP_STREAM):tcp_core(tcp_child(t,0),SCHEMA_NAT));
}

enum { HOST_EXIT_ASYNC = 87, HOST_DECODE_UTF8,
    HOST_READ_LINE,
    HOST_WRITE_FILE,
    HOST_ASYNC_FAKE_READ,
    HOST_DIGEST_SHA256_OPEN,
    HOST_DIGEST_UPDATE,
    HOST_DIGEST_FINISH,
    HOST_DIGEST_CLOSE,
    HOST_GZIP_OPEN,
    HOST_GZIP_STEP,
    HOST_GZIP_CLOSE,
    HOST_FS_STAGE_BEGIN,
    HOST_FS_STAGE_PATH,
    HOST_FS_STAGE_DIRECTORY,
    HOST_FS_STAGE_WRITE,
    HOST_FS_STAGE_SYMLINK,
    HOST_FS_STAGE_PUBLISH,
    HOST_FS_STAGE_CLOSE, HOST_CRAWL_PACE, HOST_CRAWL_PACE_UNTIL };

/* Fixed host bridges validate fresh backend records/enums. Opaque resource
 * creators publish checked results through their backing owner contracts. */
int typed_host_native(const char *name)
{
    static const char *const names[] = {
        "fs_read_chunk", "fs_read_chunk_async", "fs_atomic_write", "fs_atomic_write_async",
        "fs_read_link", "fs_read_link_async", "fs_root_identity", "fs_root_identity_async",
        "fs_read_beneath", "fs_read_beneath_async", "fs_directories_overlap", "fs_directories_overlap_async",
        "fs_metadata", "fs_metadata_async", "fs_read", "fs_read_async", "fs_write", "fs_write_async",
        "fs_list", "fs_list_async", "fs_remove_file", "fs_remove_file_async",
        "fs_remove_directory", "fs_remove_directory_async", "fs_create_directory", "fs_create_directory_async",
        "fs_temp_directory", "fs_temp_directory_async", "fs_temp_file", "fs_temp_file_async",
        "console_input", "console_input_async", "console_output", "console_output_async",
        "process_run", "process_run_async", "process_run_isolated", "process_run_isolated_async",
        "sha256_create", "sha256_create_async", "sha256_update", "sha256_update_async",
        "sha256_finish", "sha256_finish_async", "sha256_close", "sha256_close_async",
        "gzip_decoder_create", "gzip_decoder_create_async", "gzip_decoder_decode", "gzip_decoder_decode_async",
        "gzip_decoder_close", "gzip_decoder_close_async",
        "stage_create", "stage_create_async", "stage_path", "stage_path_async",
        "stage_directory", "stage_directory_async", "stage_write", "stage_write_async",
        "stage_symlink", "stage_symlink_async", "stage_publish", "stage_publish_async",
        "stage_discard", "stage_discard_async",
        "host_sleep", "host_sleep_async", "instant_now", "instant_now_async",
        "environment_get", "environment_has", "environment_lookup_async", "command_args",
        "host_arguments_async", "host_stdout_async", "host_stderr_async",
        "path_resolve", "read_file", "read_bytes", "write_bytes", "file_exists", "print", "eprint", "process_exit",
        "run_bytecode", "run_bytecode_args",
        [HOST_EXIT_ASYNC] = "host_exit_async", [HOST_DECODE_UTF8] = "host_decode_utf8",
        [HOST_READ_LINE] = "read_line",
        [HOST_WRITE_FILE] = "write_file",
        [HOST_ASYNC_FAKE_READ] = "async_fake_read",
        [HOST_DIGEST_SHA256_OPEN] = "digest_sha256_open",
        [HOST_DIGEST_UPDATE] = "digest_update",
        [HOST_DIGEST_FINISH] = "digest_finish",
        [HOST_DIGEST_CLOSE] = "digest_close",
        [HOST_GZIP_OPEN] = "gzip_open",
        [HOST_GZIP_STEP] = "gzip_step",
        [HOST_GZIP_CLOSE] = "gzip_close",
        [HOST_FS_STAGE_BEGIN] = "fs_stage_begin",
        [HOST_FS_STAGE_PATH] = "fs_stage_path",
        [HOST_FS_STAGE_DIRECTORY] = "fs_stage_directory",
        [HOST_FS_STAGE_WRITE] = "fs_stage_write",
        [HOST_FS_STAGE_SYMLINK] = "fs_stage_symlink",
        [HOST_FS_STAGE_PUBLISH] = "fs_stage_publish",
        [HOST_FS_STAGE_CLOSE] = "fs_stage_close", [HOST_CRAWL_PACE] = "crawl_pace_async", [HOST_CRAWL_PACE_UNTIL] = "crawl_pace_until_async"};
    if (name) for (size_t i = 0; i < sizeof names / sizeof names[0]; i++)
        if (!strcmp(name, names[i])) return (int)i;
    return -1;
}

bool typed_host_numeric(int op)
{
    return op >= HOST_DIGEST_SHA256_OPEN && op <= HOST_FS_STAGE_CLOSE;
}

bool typed_host_filesystem(int op)
{
    return (op >= 0 && op < 30) || (op >= 52 && op < 66) ||
        (op >= HOST_FS_STAGE_BEGIN && op <= HOST_FS_STAGE_CLOSE) || op == HOST_WRITE_FILE;
}

static bool host_record(TcpType type, unsigned shape)
{
    static const char *const names[] = {"HostError", "FilesystemRootIdentity", "FilesystemRootRead", "FileMetadata", "FileKind", "ProcessOutput", "GzipChunk"};
    static const char *const modules[] = {"host.panack", "package_filesystem.panack", "package_filesystem.panack", "filesystem.panack", "filesystem.panack", "process/legacy.panack", "gzip.panack"};
    static const char *const fields[][4] = {{"operation", "code", "native_code"}, {"device", "inode"}, {"identity", "contents"}, {"kind", "size"}, {NULL}, {"exit_code", "signal", "stdout", "stderr"}, {"consumed", "data", "finished"}};
    const VMSchemaRecord *record = vm_schema_record(type.owner, tcp_target(type));
    uint32_t arity;
    if (shape > 6 || tcp_kind(type) != SCHEMA_NOMINAL || tcp_arity(type) || !record ||
        record->package != SCHEMA_TOOLCHAIN || strcmp(record->package_name, "") || strcmp(record->package_version, "") ||
        strcmp(record->module, modules[shape]) || strcmp(record->name, names[shape]) ||
        !vm_schema_binder(type.owner, record->binder, &arity) || arity || vm_schema_guard(type.owner, tcp_target(type))) return false;
    const VMSchemaEnum *group = vm_schema_enum(type.owner, tcp_target(type));
    if (shape == 4) {
        static const char *const variants[] = {"RegularFile", "Directory", "SymbolicLink", "OtherFile"};
        if (record->field_count || !group || group->variant_count != 4) return false;
        for (size_t i = 0; i < 4; i++) {
            const VMSchemaVariant *variant = vm_schema_variant(type.owner, group->variant_start + i);
            if (!variant || strcmp(variant->name, variants[i]) || variant->payload_count) return false;
        }
        return true;
    }
    if (group || record->field_count != (shape == 5 ? 4u : shape == 6 || !shape ? 3u : 2u)) return false;
    for (size_t i = 0; i < record->field_count; i++) {
        const VMSchemaField *field = vm_schema_field(type.owner, record->field_start + i);
        if (!field || strcmp(field->name, fields[shape][i])) return false;
        TcpType child = {type.owner, NULL, field->type};
        if ((shape == 2 || shape == 3) && i == 0) {
            if (!host_record(child, shape == 2 ? 1 : 4)) return false;
        } else if (!tcp_core(child, shape == 6 && i == 2 ? SCHEMA_BOOL : shape == 0 && i < 2 ? SCHEMA_STR : shape == 2 || (shape == 5 && i >= 2) || (shape == 6 && i == 1) ? SCHEMA_BYTES : SCHEMA_NAT)) return false;
    }
    return true;
}
static bool host_clock_error(TcpType type)
{
    if(tcp_kind(type)!=SCHEMA_NOMINAL||tcp_arity(type))return false;
    const VMSchemaRecord *record=vm_schema_record(type.owner,tcp_target(type));
    const VMSchemaEnum *group=vm_schema_enum(type.owner,tcp_target(type));uint32_t parameters=0;
    if(!record||!group||record->package!=SCHEMA_TOOLCHAIN||strcmp(record->package_name,"")||
       strcmp(record->package_version,"")||strcmp(record->module,"time.panack")||strcmp(record->name,"ClockError")||
       record->field_count||!vm_schema_binder(type.owner,record->binder,&parameters)||parameters||group->variant_count!=1)return false;
    const VMSchemaVariant *variant=vm_schema_variant(type.owner,group->variant_start);
    return variant&&!strcmp(variant->name,"ClockUnavailable")&&!variant->payload_count;
}
static bool host_string_array(TcpType type)
{
    return tcp_kind(type)==SCHEMA_COLLECTION&&tcp_target(type)==SCHEMA_ARRAY&&tcp_arity(type)==1&&tcp_core(tcp_child(type,0),SCHEMA_STR);
}
static bool host_signature(int operation, TcpType *arguments, size_t count, TcpType result)
{
    static const unsigned arities[] = {3,2,2,1,3,2,1,2,2,1,1,1,1,1,1,1,3,7,7,0,2,1,1,1,3,1,1,1,2,4,3,3,1};
    static const char *const variants[] = {"Ok", "Error"};
    if (operation == HOST_CRAWL_PACE || operation == HOST_CRAWL_PACE_UNTIL)
        return count == (operation == HOST_CRAWL_PACE ? 2u : 3u) &&
            (operation == HOST_CRAWL_PACE || (arguments[2].owner == result.owner && tcp_core(arguments[2], SCHEMA_INSTANT))) &&
            arguments[0].owner == result.owner && arguments[1].owner == result.owner &&
            tcp_core(arguments[0], SCHEMA_STR) && tcp_core(arguments[1], SCHEMA_NAT) &&
            tcp_kind(result) == SCHEMA_NOMINAL && tcp_arity(result) == 2 &&
            enum_contract(result.owner, tcp_target(result), "Result", 2, variants, 2, false, true) &&
            tcp_core(tcp_child(result, 0), SCHEMA_NAT) && tcp_core(tcp_child(result, 1), SCHEMA_STR);
    if (operation == HOST_READ_LINE) return count == 0 && tcp_core(result, SCHEMA_STR);
    if (operation == HOST_WRITE_FILE)
        return count == 2 && arguments[0].owner == result.owner && arguments[1].owner == result.owner &&
            tcp_core(arguments[0], SCHEMA_STR) && tcp_core(arguments[1], SCHEMA_STR) && tcp_core(result, SCHEMA_VOID);
    if (operation == HOST_ASYNC_FAKE_READ)
        return count == 1 && arguments[0].owner == result.owner && tcp_core(arguments[0], SCHEMA_BOOL) &&
            tcp_kind(result) == SCHEMA_NOMINAL && tcp_arity(result) == 2 &&
            enum_contract(result.owner, tcp_target(result), "Result", 2, variants, 2, false, true) &&
            tcp_core(tcp_child(result, 0), SCHEMA_BYTES) && tcp_core(tcp_child(result, 1), SCHEMA_STR);
    if (operation == HOST_EXIT_ASYNC || operation == HOST_DECODE_UTF8) {
        if (count != 1 || arguments[0].owner != result.owner) return false;
        if (operation == HOST_EXIT_ASYNC)
            return tcp_core(arguments[0], SCHEMA_NAT) && tcp_core(result, SCHEMA_UNIT);
        return tcp_core(arguments[0], SCHEMA_BYTES) && tcp_kind(result) == SCHEMA_NOMINAL &&
            tcp_arity(result) == 2 && enum_contract(result.owner, tcp_target(result), "Result", 2, variants, 2, false, true) &&
            tcp_core(tcp_child(result, 0), SCHEMA_STR) && host_record(tcp_child(result, 1), 0);
    }
    if (operation == 85 || operation == 86) {
        return count == (operation == 85 ? 1u : 2u) &&
            arguments[0].owner == result.owner && tcp_core(arguments[0], SCHEMA_BYTES) &&
            tcp_core(result, SCHEMA_VOID) &&
            (operation == 85 || (arguments[1].owner == result.owner && host_string_array(arguments[1])));
    }
    if (operation >= 77 && operation < 85) {
        if (count != (operation == 80 ? 2u : 1u)) return false;
        for (size_t i = 0; i < count; i++) {
            if (arguments[i].owner != result.owner) return false;
        }
        if (operation == 82 || operation == 83) {
            return !tcp_core(arguments[0], SCHEMA_VOID) && tcp_core(result, SCHEMA_VOID);
        }
        if (!tcp_core(arguments[0], operation == 84 ? SCHEMA_NAT : SCHEMA_STR)) return false;
        if (operation == 80 && !tcp_core(arguments[1], SCHEMA_BYTES)) return false;
        return tcp_core(result, operation == 77 || operation == 78 ? SCHEMA_STR :
            operation == 79 ? SCHEMA_BYTES : operation == 81 ? SCHEMA_BOOL : SCHEMA_VOID);
    }
    if(operation>=66&&operation<77) {
        size_t arity=operation==68||operation==69||operation==73||operation==74?0:1;
        if(count!=arity)return false;
        if(count&&(arguments[0].owner!=result.owner||!tcp_core(arguments[0],operation<68?SCHEMA_DURATION:SCHEMA_STR)))return false;
        if(operation==70||operation==71)return tcp_core(result,operation==70?SCHEMA_STR:SCHEMA_BOOL);
        if(operation==72)return http_option(result,SCHEMA_STR);
        if(operation==73||operation==74)return host_string_array(result);
        if(tcp_kind(result)!=SCHEMA_NOMINAL||tcp_arity(result)!=2||
           !enum_contract(result.owner,tcp_target(result),"Result",2,variants,2,false,true))return false;
        return operation==68||operation==69
            ? tcp_core(tcp_child(result,0),SCHEMA_INSTANT)&&host_clock_error(tcp_child(result,1))
            : tcp_core(tcp_child(result,0),SCHEMA_UNIT)&&host_record(tcp_child(result,1),0);
    }
    /* Numeric-handle APIs share the resource operations' payloads and
     * argument order. Their handle type is Nat, never an opaque resource. */
    bool numeric = typed_host_numeric(operation);
    if (numeric) operation = 38 + 2 * (operation - HOST_DIGEST_SHA256_OPEN);
    if (operation < 0 || operation >= 66 || count != arities[operation / 2] ||
        tcp_kind(result) != SCHEMA_NOMINAL || tcp_arity(result) != 2 ||
        !enum_contract(result.owner, tcp_target(result), "Result", 2, variants, 2, false, true) ||
        !host_record(tcp_child(result, 1), 0)) return false;
    unsigned op = (unsigned)operation / 2;
    if(op>=26) {
        for(size_t i=0;i<count;i++)if(arguments[i].owner!=result.owner)return false;
        TcpType success=tcp_child(result,0);
        if(op==26)return tcp_core(arguments[0],SCHEMA_PATH) && (numeric ? tcp_core(success, SCHEMA_NAT) : http_host(success, SCHEMA_DIRECTORY_STAGE));
        if (numeric ? !tcp_core(arguments[0], SCHEMA_NAT) : !http_host(arguments[0], SCHEMA_DIRECTORY_STAGE))return false;
        for(size_t i=1;i<count;i++) {
            VMSchemaCore core=op==29&&i==2?SCHEMA_BYTES:op==29&&i==3?SCHEMA_NAT:op==31&&i==2?SCHEMA_BOOL:SCHEMA_PATH;
            if(!tcp_core(arguments[i],core))return false;
        }
        return tcp_core(success,op==27?SCHEMA_PATH:SCHEMA_UNIT);
    }
    if(op>=19) {
        for(size_t i=0;i<count;i++)if(arguments[i].owner!=result.owner)return false;
        TcpType success=tcp_child(result,0);
        if (op == 19) return numeric ? tcp_core(success, SCHEMA_NAT) : http_host(success, SCHEMA_SHA256_CONTEXT);
        if(op==23)return tcp_core(arguments[0],SCHEMA_NAT) && (numeric ? tcp_core(success, SCHEMA_NAT) : http_host(success, SCHEMA_GZIP_DECODER));
        if (numeric ? !tcp_core(arguments[0], SCHEMA_NAT) : !http_host(arguments[0],op<23?SCHEMA_SHA256_CONTEXT:SCHEMA_GZIP_DECODER))return false;
        if(op==20)return tcp_core(arguments[1],SCHEMA_BYTES)&&tcp_core(success,SCHEMA_UNIT);
        if(op==24)return tcp_core(arguments[1],SCHEMA_BYTES)&&tcp_core(arguments[2],SCHEMA_BOOL)&&host_record(success,6);
        return tcp_core(success,op==21?SCHEMA_BYTES:SCHEMA_UNIT);
    }
    if (op >= 15) {
        for (size_t i = 0; i < count; i++) {
            if (arguments[i].owner != result.owner) return false;
            if (op >= 17 && (i == 1 || i == 4)) {
                if (tcp_kind(arguments[i]) != SCHEMA_COLLECTION || tcp_target(arguments[i]) != SCHEMA_ARRAY ||
                    tcp_arity(arguments[i]) != 1 || !tcp_core(tcp_child(arguments[i], 0), SCHEMA_STR)) return false;
            } else {
                VMSchemaCore core = op == 15 ? SCHEMA_NAT : op == 16 ? (i ? SCHEMA_BOOL : SCHEMA_STR) :
                    i == 0 || i == 3 ? SCHEMA_PATH : i == 2 ? SCHEMA_BYTES : i == 5 ? SCHEMA_DURATION : SCHEMA_NAT;
                if (!tcp_core(arguments[i], core)) return false;
            }
        }
        TcpType success = tcp_child(result, 0);
        return op == 15 ? http_option(success, SCHEMA_BYTES) : op == 16 ? tcp_core(success, SCHEMA_UNIT) : host_record(success, 5);
    }

    for (size_t i = 0; i < count; i++) {
        VMSchemaCore core = i == 0 || ((op == 2 || op == 4 || op == 5) && i == 1) ? SCHEMA_PATH :
            (op == 1 || op == 8) ? SCHEMA_BYTES : SCHEMA_NAT;
        if (arguments[i].owner != result.owner || !tcp_core(arguments[i], core)) return false;
    }
    TcpType success = tcp_child(result, 0);
    if (op == 3 || op == 4 || op == 6) return host_record(success, op == 3 ? 1 : op == 4 ? 2 : 3);
    if (op == 9) return tcp_kind(success) == SCHEMA_COLLECTION && tcp_target(success) == SCHEMA_ARRAY &&
        tcp_arity(success) == 1 && tcp_core(tcp_child(success, 0), SCHEMA_PATH);
    return tcp_core(success, op == 0 || op == 2 || op == 7 ? SCHEMA_BYTES : op == 5 ? SCHEMA_BOOL :
        op >= 13 ? SCHEMA_PATH : SCHEMA_UNIT);
}
bool typed_host_schema(const VMSchemaOwner *owner, int op, const uint32_t *arguments, size_t count, uint32_t result)
{
    if (count > VM_SCHEMA_MAX_ARITY || (count && !arguments)) return false;
    TcpType types[VM_SCHEMA_MAX_ARITY];
    for (size_t i = 0; i < count; i++) types[i] = (TcpType){owner, NULL, arguments[i]};
    return host_signature(op, types, count, (TcpType){owner, NULL, result});
}
bool typed_host_contract(int op, VMSchemaHandle *const *arguments, size_t count, VMSchemaHandle *result)
{
    if (!result || count > VM_SCHEMA_MAX_ARITY || (count && !arguments)) return false;
    TcpType types[VM_SCHEMA_MAX_ARITY];
    for (size_t i = 0; i < count; i++) {
        if (!arguments[i]) return false;
        types[i] = (TcpType){vm_schema_handle_owner(arguments[i]), arguments[i], UINT32_MAX};
    }
    return host_signature(op, types, count, (TcpType){vm_schema_handle_owner(result), result, UINT32_MAX});
}

static VMSchemaStatus host_fresh_value(VMSchemaHandle *type, const Value *native, Value **out, unsigned depth)
{
    *out = NULL;
    if (!type || !native || depth > 4 || value_schema(native)) return SCHEMA_INVALID;
    if (vm_schema_handle_kind(type) != SCHEMA_NOMINAL) {
        bool matches = false;
        VMSchemaStatus status = vm_schema_runtime_check(type, native, &matches);
        if (status == SCHEMA_OK && matches) *out = retain((Value *)native);
        return status == SCHEMA_OK && !matches ? SCHEMA_INVALID : status;
    }
    VMSchemaOwner *owner = vm_schema_handle_owner(type);
    uint32_t declaration = vm_schema_handle_target(type);
    const VMSchemaRecord *record = vm_schema_record(owner, declaration);
    const VMSchemaEnum *group = vm_schema_enum(owner, declaration);
    if (!record || (native->kind != V_RECORD && native->kind != V_VARIANT) || !native->as.named.name) return SCHEMA_INVALID;
    size_t variant = 0, count;
    if (group) {
        if (native->kind != V_VARIANT) return SCHEMA_INVALID;
        for (; variant < group->variant_count; variant++) {
            const VMSchemaVariant *entry = vm_schema_variant(owner, group->variant_start + variant);
            if (!strcmp(entry->name, native->as.named.name)) break;
        }
        if (variant == group->variant_count) return SCHEMA_INVALID;
        count = vm_schema_variant(owner, group->variant_start + variant)->payload_count;
    } else {
        if (native->kind != V_RECORD || strcmp(record->name, native->as.named.name)) return SCHEMA_INVALID;
        count = record->field_count;
    }
    if (count > 4 || count != native->as.named.count) return SCHEMA_INVALID;
    Value *values[4] = {0}; VMSchemaStatus status = SCHEMA_OK;
    for (size_t i = 0; i < count && status == SCHEMA_OK; i++) {
        if (!group) {
            const VMSchemaField *field = vm_schema_field(owner, record->field_start + i);
            if (!native->as.named.names || !native->as.named.names[i] || strcmp(native->as.named.names[i], field->name)) { status = SCHEMA_INVALID; break; }
        }
        VMSchemaHandle *child = NULL;
        status = group ? vm_schema_variant_payload(type, variant, i, &child) : vm_schema_record_field(type, i, &child);
        if (status == SCHEMA_OK) status = host_fresh_value(child, native->as.named.values[i], &values[i], depth + 1);
        vm_schema_handle_release(child);
    }
    if (status == SCHEMA_OK) status = group ? vm_schema_variant_create(type, variant, values, count, out) : vm_schema_record_create(type, values, count, out);
    for (size_t i = 0; i < 4; i++) release(values[i]);
    return status;
}
VMSchemaStatus typed_host_result(VMSchemaHandle *type, const Value *native, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!type) return SCHEMA_INVALID;
    TcpType result = {vm_schema_handle_owner(type), type, UINT32_MAX};
    static const char *const variants[] = {"Ok", "Error"};
    if (tcp_core(result, SCHEMA_STR) || tcp_core(result, SCHEMA_BOOL) ||
        tcp_core(result, SCHEMA_BYTES) || tcp_core(result, SCHEMA_VOID) ||
        http_option(result, SCHEMA_STR) || host_string_array(result)) {
        return host_fresh_value(type, native, out, 0);
    }
    if(tcp_kind(result)==SCHEMA_NOMINAL && tcp_arity(result)==2 &&
       enum_contract(result.owner,tcp_target(result),"Result",2,variants,2,false,true) &&
       tcp_core(tcp_child(result,0),SCHEMA_NAT) && tcp_core(tcp_child(result,1),SCHEMA_STR)) {
        /* Pacing claims commit only after constructing their typed result. */
        bool matches=false;
        VMSchemaStatus status=vm_schema_runtime_check(type,native,&matches);
        if(status==SCHEMA_OK && matches) *out=retain((Value *)native);
        return status==SCHEMA_OK && !matches ? SCHEMA_INVALID : status;
    }
    if(tcp_kind(result)==SCHEMA_NOMINAL&&tcp_arity(result)==2&&
       enum_contract(result.owner,tcp_target(result),"Result",2,variants,2,false,true)&&
       ((tcp_core(tcp_child(result,0),SCHEMA_INSTANT)&&host_clock_error(tcp_child(result,1))) ||
        (tcp_core(tcp_child(result,0),SCHEMA_BYTES)&&tcp_core(tcp_child(result,1),SCHEMA_STR))))
        return host_fresh_value(type,native,out,0);
    if (tcp_kind(result) != SCHEMA_NOMINAL || tcp_arity(result) != 2 ||
        !enum_contract(result.owner, tcp_target(result), "Result", 2, variants, 2, false, true) ||
        !host_record(tcp_child(result, 1), 0)) return SCHEMA_INVALID;
    TcpType payload = tcp_child(result, 0);
    if (!tcp_core(payload, SCHEMA_NAT) && !tcp_core(payload, SCHEMA_BYTES) && !tcp_core(payload, SCHEMA_UNIT) && !tcp_core(payload, SCHEMA_STR) &&
        !tcp_core(payload, SCHEMA_BOOL) && !tcp_core(payload, SCHEMA_PATH) &&
        !host_record(payload, 1) && !host_record(payload, 2) && !host_record(payload, 3) &&
        !host_record(payload, 5) && !host_record(payload, 6) && !http_option(payload, SCHEMA_BYTES) &&
        !http_host(payload, SCHEMA_SHA256_CONTEXT) && !http_host(payload, SCHEMA_GZIP_DECODER) && !http_host(payload, SCHEMA_DIRECTORY_STAGE) &&
        !(tcp_kind(payload) == SCHEMA_COLLECTION && tcp_target(payload) == SCHEMA_ARRAY &&
          tcp_arity(payload) == 1 && tcp_core(tcp_child(payload, 0), SCHEMA_PATH))) return SCHEMA_INVALID;
    if(native&&value_schema(native)&&(http_host(payload,SCHEMA_SHA256_CONTEXT)||http_host(payload,SCHEMA_GZIP_DECODER)||http_host(payload,SCHEMA_DIRECTORY_STAGE))) {
        /* Resource creators alone atomically stamp before publishing their slot. */
        bool matches=false;VMSchemaStatus status=vm_schema_runtime_check(type,native,&matches);
        if(status==SCHEMA_OK&&matches)*out=retain((Value *)native);
        return status==SCHEMA_OK&&!matches?SCHEMA_INVALID:status;
    }
    return host_fresh_value(type, native, out, 0);
}

bool typed_host_resource_result_type(VMSchemaHandle *type,VMSchemaHost resource)
{
    if(!type||(resource!=SCHEMA_SHA256_CONTEXT&&resource!=SCHEMA_GZIP_DECODER&&resource!=SCHEMA_DIRECTORY_STAGE))return false;
    TcpType result={vm_schema_handle_owner(type),type,UINT32_MAX};
    static const char *const variants[]={"Ok","Error"};
    return tcp_kind(result)==SCHEMA_NOMINAL&&tcp_arity(result)==2&&
        enum_contract(result.owner,tcp_target(result),"Result",2,variants,2,false,true)&&
        host_record(tcp_child(result,1),0)&&http_host(tcp_child(result,0),resource);
}

/* Internal crawl bridge records are a closed toolchain-owned grammar. */
static bool crawl_record(TcpType t, bool summary)
{
    static const char *const limits[] = {"context_bytes", "item_bytes", "max_nodes", "max_work", "timeout_ms"};
    static const char *const fields[] = {"handler", "handler_detail", "stop", "accepted", "acknowledged",
        "rejected", "failed", "unknown", "sink_failed", "sink_detail"};
    const VMSchemaRecord *r = vm_schema_record(t.owner, tcp_target(t));
    uint32_t arity;
    size_t count = summary ? 10 : 5;
    if (tcp_kind(t) != SCHEMA_NOMINAL || tcp_arity(t) || !r || r->opaque ||
        vm_schema_enum(t.owner, tcp_target(t)) || vm_schema_guard(t.owner, tcp_target(t)) ||
        r->package != SCHEMA_TOOLCHAIN || strcmp(r->package_name, "") || strcmp(r->package_version, "") ||
        strcmp(r->module, "internal/crawl/async.panack") || strcmp(r->name, summary ? "Summary" : "Limits") ||
        r->field_count != count || !vm_schema_binder(t.owner, r->binder, &arity) || arity) return false;
    for (size_t i = 0; i < count; i++) {
        const VMSchemaField *f = vm_schema_field(t.owner, r->field_start + i);
        VMSchemaCore core = summary && (i == 1 || i == 9) ? SCHEMA_STR : summary && i == 8 ? SCHEMA_BOOL : SCHEMA_NAT;
        if (!f || strcmp(f->name, summary ? fields[i] : limits[i]) ||
            !tcp_core((TcpType){t.owner, NULL, f->type}, core)) return false;
    }
    return true;
}
bool typed_crawl_result_schema(const VMSchemaOwner *owner, uint32_t expression)
{
    TcpType type = {owner, NULL, expression};
    return tcp_result(type) && crawl_record(tcp_child(type, 0), true);
}
bool typed_crawl_result_contract(VMSchemaHandle *type)
{
    TcpType t = {vm_schema_handle_owner(type), type, UINT32_MAX};
    return type && tcp_result(t) && crawl_record(tcp_child(t, 0), true);
}
static bool crawl_arguments(Value **a, VMSchemaHandle *result, bool batch)
{
    if (!(batch ? typed_crawl_batch_result_contract(result) : typed_crawl_result_contract(result))) return false;
    VMSchemaOwner *owner = vm_schema_handle_owner(result);
    VMSchemaHandle *h = value_schema(a[0]), *sink = value_schema(a[2]), *finish = value_schema(a[3]), *limits = value_schema(a[4]);
    if (!h || !sink || !finish || !limits || vm_schema_handle_owner(h) != owner ||
        vm_schema_handle_owner(sink) != owner || vm_schema_handle_owner(finish) != owner ||
        vm_schema_handle_owner(limits) != owner) return false;
    TcpType handler = {owner, h, UINT32_MAX}, output = {owner, sink, UINT32_MAX}, finalise = {owner, finish, UINT32_MAX};
    if (tcp_kind(handler) != SCHEMA_CALLABLE || tcp_target(handler) != SCHEMA_ASYNC || tcp_arity(handler) != 3 ||
        tcp_kind(output) != SCHEMA_CALLABLE || tcp_target(output) != SCHEMA_ASYNC || tcp_arity(output) != 2 ||
        tcp_kind(finalise) != SCHEMA_CALLABLE || tcp_target(finalise) != SCHEMA_ASYNC || tcp_arity(finalise) != 1 ||
        !crawl_record((TcpType){owner, limits, UINT32_MAX}, false)) return false;
    VMSchemaHandle *endpoint = vm_schema_handle_argument(h, 1);
    if (vm_schema_handle_kind(endpoint) != SCHEMA_ENDPOINT || vm_schema_handle_arity(endpoint) != 1 ||
        !typed_worker_result_contract(vm_schema_handle_argument(h, 2), endpoint, true) ||
        !typed_worker_result_contract(vm_schema_handle_argument(sink, 1), endpoint, true) ||
        !typed_worker_result_contract(vm_schema_handle_argument(finish, 0), endpoint, true)) return false;
    bool equal = false;
    return vm_schema_handle_equal(vm_schema_handle_argument(endpoint, 0), vm_schema_handle_argument(sink, 0), &equal) == SCHEMA_OK && equal;
}

static bool crawl_batch_result(TcpType type)
{
    TcpType payload = tcp_child(type, 0);
    return tcp_result(type) && tcp_kind(payload) == SCHEMA_COLLECTION &&
        tcp_target(payload) == SCHEMA_ARRAY && tcp_arity(payload) == 1 &&
        crawl_record(tcp_child(payload, 0), true);
}
bool typed_crawl_batch_result_schema(const VMSchemaOwner *owner, uint32_t expression)
{ return crawl_batch_result((TcpType){owner, NULL, expression}); }
bool typed_crawl_batch_result_contract(VMSchemaHandle *type)
{ return type && crawl_batch_result((TcpType){vm_schema_handle_owner(type), type, UINT32_MAX}); }
bool typed_crawl_arguments(Value **a, VMSchemaHandle *result)
{ return crawl_arguments(a, result, false); }
bool typed_crawl_batch_arguments(Value **a, VMSchemaHandle *result)
{ return crawl_arguments(a, result, true); }

static bool crawl_schedule_record(TcpType t, bool summary)
{
    static const char *const fields[] = {"pages", "offered", "problem", "drained", "sink_failed", "sink_detail"};
    static const char *const limits[] = {"page", "concurrency", "requests", "timeout_ms"};
    const VMSchemaRecord *r = vm_schema_record(t.owner, tcp_target(t));
    uint32_t arity;
    size_t count = summary ? 6 : 4;
    if (tcp_kind(t) != SCHEMA_NOMINAL || tcp_arity(t) || !r || r->opaque ||
        vm_schema_enum(t.owner, tcp_target(t)) || vm_schema_guard(t.owner, tcp_target(t)) ||
        r->package != SCHEMA_TOOLCHAIN || strcmp(r->package_name, "") || strcmp(r->package_version, "") ||
        strcmp(r->module, "internal/crawl/async.panack") || strcmp(r->name, summary ? "ScheduleSummary" : "ScheduleLimits") ||
        r->field_count != count || !vm_schema_binder(t.owner, r->binder, &arity) || arity) return false;
    for (size_t i = 0; i < count; i++) {
        const VMSchemaField *f = vm_schema_field(t.owner, r->field_start + i);
        if (!f || strcmp(f->name, summary ? fields[i] : limits[i])) return false;
        TcpType field = {t.owner, NULL, f->type};
        if (!i) {
            if (summary) {
                if (tcp_kind(field) != SCHEMA_COLLECTION || tcp_target(field) != SCHEMA_ARRAY || tcp_arity(field) != 1 ||
                    !crawl_record(tcp_child(field, 0), true)) return false;
            } else if (!crawl_record(field, false)) return false;
        } else if (!tcp_core(field, !summary || i == 1 ? SCHEMA_NAT : i == 2 || i == 5 ? SCHEMA_STR : SCHEMA_BOOL)) return false;
    }
    return true;
}
bool typed_crawl_schedule_result_schema(const VMSchemaOwner *owner, uint32_t expression)
{
    TcpType t = {owner, NULL, expression};
    return tcp_result(t) && crawl_schedule_record(tcp_child(t, 0), true);
}
bool typed_crawl_schedule_arguments(Value **a, VMSchemaHandle *result)
{
    if (!result) return false;
    VMSchemaOwner *owner = vm_schema_handle_owner(result);
    TcpType r = {owner, result, UINT32_MAX};
    if (!tcp_result(r) || !crawl_schedule_record(tcp_child(r, 0), true)) return false;
    VMSchemaHandle *handles[5];
    for (size_t i = 0; i < 5; i++) {
        handles[i] = value_schema(a[i]);
        if (!handles[i] || vm_schema_handle_owner(handles[i]) != owner) return false;
    }
    for (size_t i = 0; i < 4; i++) {
        TcpType t = {owner, handles[i], UINT32_MAX};
        if (tcp_kind(t) != SCHEMA_CALLABLE || tcp_target(t) != SCHEMA_ASYNC || tcp_arity(t) != (i == 0 ? 3u : i == 2 ? 2u : 1u)) return false;
    }
    if (!crawl_schedule_record((TcpType){owner, handles[4], UINT32_MAX}, false)) return false;
    VMSchemaHandle *endpoint = vm_schema_handle_argument(handles[0], 1);
    if (vm_schema_handle_kind(endpoint) != SCHEMA_ENDPOINT || vm_schema_handle_arity(endpoint) != 1 ||
        !typed_worker_result_contract(vm_schema_handle_argument(handles[0], 2), endpoint, true) ||
        !typed_worker_result_contract(vm_schema_handle_argument(handles[2], 1), endpoint, true) ||
        !typed_worker_result_contract(vm_schema_handle_argument(handles[3], 0), endpoint, true)) return false;
    TcpType provider = tcp_child((TcpType){owner, handles[1], UINT32_MAX}, 0);
    TcpType option = tcp_child(provider, 0);
    static const char *const names[] = {"None", "Some"};
    return tcp_result(provider) && tcp_kind(option) == SCHEMA_NOMINAL && tcp_arity(option) == 1 &&
        enum_contract(owner, tcp_target(option), "Option", 1, names, 2, true, false) &&
        http_same(tcp_child(option, 0), tcp_child((TcpType){owner, handles[0], UINT32_MAX}, 0)) &&
        http_same((TcpType){owner, vm_schema_handle_argument(endpoint, 0), UINT32_MAX},
            tcp_child((TcpType){owner, handles[2], UINT32_MAX}, 0));
}

int typed_crawl_registry_operation(const char *name)
{
    static const char *const names[] = {"worker_crawl_registry_async", "worker_crawl_route_async", "worker_crawl_submit_async", "worker_crawl_routes_async", "worker_crawl_registry_status_async"};
    for (int i = 0; i < 5; i++) if (name && !strcmp(name,names[i])) return i;
    return -1;
}
static bool registry_record(TcpType t, int kind)
{
    static const char *const names[] = {"Registry","Route","RegistryLimits","Admission","RegistryStatus"};
    static const char *const fields[][6] = {{"anchor"},{"registry","slot"},{"routes","requests","context_bytes","key_bytes","max_nodes","max_work"},{"accepted","request"},{"registered","admitted","dispatched","pending","closed"}};
    size_t count = kind == 0 ? 1 : kind == 2 ? 6 : kind == 4 ? 5 : 2;
    uint32_t arity = kind == 0 ? 1 : kind == 1 ? 2 : 0, actual;
    const VMSchemaRecord *r = vm_schema_record(t.owner,tcp_target(t));
    if (tcp_kind(t) != SCHEMA_NOMINAL || tcp_arity(t) != arity || !r || r->opaque != (kind < 2) ||
        vm_schema_enum(t.owner,tcp_target(t)) || vm_schema_guard(t.owner,tcp_target(t)) ||
        r->package != SCHEMA_TOOLCHAIN || strcmp(r->package_name,"") || strcmp(r->package_version,"") ||
        strcmp(r->module,"internal/crawl/async.panack") || strcmp(r->name,names[kind]) || r->field_count != count ||
        !vm_schema_binder(t.owner,r->binder,&actual) || actual != arity) return false;
    for (size_t i=0;i<count;i++) {
        const VMSchemaField *f=vm_schema_field(t.owner,r->field_start+i);
        if (!f || strcmp(f->name,fields[kind][i])) return false;
        // Generic fields are resolved in the record's closed environment below.
        if (kind == 1 && i == 0) continue;
        TcpType field={t.owner,NULL,f->type};
        if (kind == 0) {
            if (tcp_kind(field)!=SCHEMA_STATE || tcp_arity(field)!=1 || !tcp_core(tcp_child(field,0),SCHEMA_UNIT)) return false;
        } else if (!tcp_core(field,((kind==3 && i==0) || (kind==4 && i==4)) ? SCHEMA_BOOL : SCHEMA_NAT)) return false;
    }
    if (kind == 1) {
        const VMSchemaField *f=vm_schema_field(t.owner,r->field_start);
        TcpType field={t.owner,NULL,f->type};
        const VMSchemaType *argument=vm_schema_type(t.owner,tcp_child(field,0).expression);
        if (!registry_record(field,0) || !argument || argument->kind!=SCHEMA_PARAMETER || argument->binder!=r->binder || argument->target!=1) return false;
    }
    return true;
}
bool typed_crawl_registry_result_schema(const VMSchemaOwner *owner, uint32_t expression, int op)
{
    TcpType t={owner,NULL,expression};
    return op==3 ? typed_crawl_schedule_result_schema(owner,expression) :
        op>=0 && op<=4 && tcp_result(t) && registry_record(tcp_child(t,0),op==2?3:op);
}
bool typed_crawl_registry_arguments(Value **a, VMSchemaHandle *result, int op)
{
    if (!result || op<0 || op>4) return false;
    VMSchemaOwner *owner=vm_schema_handle_owner(result);
    TcpType r={owner,result,UINT32_MAX}, payload=tcp_child(r,0);
    if (!tcp_result(r) || !(op==3 ? crawl_schedule_record(payload,true) : registry_record(payload,op==2?3:op))) return false;
    if (op==0) return value_schema(a[0]) && vm_schema_handle_owner(value_schema(a[0]))==owner && registry_record((TcpType){owner,value_schema(a[0]),UINT32_MAX},2);
    TcpType first={owner,value_schema(a[0]),UINT32_MAX};
    if (!first.handle || vm_schema_handle_owner(first.handle)!=owner || !registry_record(first,op==2?1:0)) return false;
    if (op==4) return true;
    if (op==1) {
        VMSchemaHandle *h=value_schema(a[1]);
        if (!h || vm_schema_handle_owner(h)!=owner) return false;
        TcpType handler={owner,h,UINT32_MAX}, endpoint=tcp_child(handler,1);
        return tcp_kind(handler)==SCHEMA_CALLABLE && tcp_target(handler)==SCHEMA_ASYNC && tcp_arity(handler)==3 &&
            tcp_kind(endpoint)==SCHEMA_ENDPOINT && tcp_arity(endpoint)==1 && http_result(tcp_child(handler,2)) &&
            http_same(tcp_child(first,0),tcp_child(endpoint,0)) && http_same(tcp_child(payload,0),tcp_child(handler,0)) &&
            http_same(tcp_child(payload,1),tcp_child(first,0));
    }
    if (op==2) {
        bool matches=false;
        return a[1]->kind==V_STR && a[2]->kind==V_STR && a[3]->kind==V_STR &&
            vm_schema_runtime_check(vm_schema_handle_argument(first.handle,0),a[4],&matches)==SCHEMA_OK && matches;
    }
    VMSchemaHandle *sink=value_schema(a[1]), *finish=value_schema(a[2]), *limits=value_schema(a[3]);
    if (!sink || !finish || !limits || vm_schema_handle_owner(sink)!=owner || vm_schema_handle_owner(finish)!=owner || vm_schema_handle_owner(limits)!=owner) return false;
    TcpType output={owner,sink,UINT32_MAX}, final={owner,finish,UINT32_MAX};
    return tcp_kind(output)==SCHEMA_CALLABLE && tcp_target(output)==SCHEMA_ASYNC && tcp_arity(output)==2 &&
        http_same(tcp_child(output,0),tcp_child(first,0)) && http_result(tcp_child(output,1)) &&
        tcp_kind(final)==SCHEMA_CALLABLE && tcp_target(final)==SCHEMA_ASYNC && tcp_arity(final)==1 && http_result(tcp_child(final,0)) &&
        crawl_schedule_record((TcpType){owner,limits,UINT32_MAX},false);
}

/* Scoped control uses the same open/closed schema view, but has its own v11
 * operation and owner boundary. No source-owned record is adopted as a handle. */
static bool scoped_result(TcpType t)
{
    static const char *const names[]={"Ok","Error"};
    return tcp_kind(t)==SCHEMA_NOMINAL && tcp_arity(t)==2 &&
        enum_contract(t.owner,tcp_target(t),"Result",2,names,2,false,true);
}
static bool scoped_option(TcpType t, VMSchemaCore core)
{
    static const char *const names[]={"None","Some"};
    return tcp_kind(t)==SCHEMA_NOMINAL && tcp_arity(t)==1 &&
        enum_contract(t.owner,tcp_target(t),"Option",1,names,2,true,false) && tcp_core(tcp_child(t,0),core);
}
static bool scoped_family(TcpType t, unsigned family)
{ return tcp_kind(t)==SCHEMA_SCOPED && tcp_target(t)==family && tcp_arity(t)==(family==SCHEMA_SCOPE?0u:family==SCHEMA_TASK?2u:1u); }
static bool scoped_channel_record(TcpType t,bool options)
{
    static const char *const fields[]={"control","sender","receiver"};
    static const char *const limits[]={"bytes","value_bytes","nodes","work","depth"};
    if(tcp_kind(t)!=SCHEMA_NOMINAL || tcp_arity(t)!=(options?0u:1u)) return false;
    const VMSchemaRecord *r=vm_schema_record(t.owner,tcp_target(t)); uint32_t arity;
    if(!r || r->package!=SCHEMA_TOOLCHAIN || strcmp(r->package_name,"") || strcmp(r->package_version,"") ||
       strcmp(r->module,"workers.panack") || strcmp(r->name,options?"ChannelOptions":"Channel") ||
       r->opaque!=!options || r->field_count!=(options?5u:3u) || vm_schema_enum(t.owner,tcp_target(t)) ||
       vm_schema_guard(t.owner,tcp_target(t)) || !vm_schema_binder(t.owner,r->binder,&arity) || arity!=(options?0u:1u)) return false;
    for(size_t i=0;i<r->field_count;i++) {
        const VMSchemaField *f=vm_schema_field(t.owner,r->field_start+i);
        if(!f || strcmp(f->name,options?limits[i]:fields[i])) return false;
        const VMSchemaType *type=vm_schema_type(t.owner,f->type);
        if(options) { if(!type || type->kind!=SCHEMA_CORE || type->target!=SCHEMA_NAT) return false; }
        else {
            uint32_t argument;
            if(!type || type->kind!=SCHEMA_SCOPED || type->target!=SCHEMA_CHANNEL_CONTROL+i || type->argument_count!=1 ||
               !vm_schema_argument(t.owner,type->argument_start,&argument)) return false;
            const VMSchemaType *parameter=vm_schema_type(t.owner,argument);
            if(!parameter || parameter->kind!=SCHEMA_PARAMETER || parameter->binder!=r->binder || parameter->target) return false;
        }
    }
    return true;
}
static bool scoped_record(TcpType t, bool options)
{
    static const char *const option_fields[]={"active_tasks","scopes","task_records","channels","queued_messages","pending_operations","snapshot_bytes","value_bytes","value_nodes","value_work","value_depth","failure_preview_bytes","deadline"};
    static const char *const failure_fields[]={"code","task","label","has_label","preview","truncated","total","task_ids","exit_status","fault"};
    size_t count=options?13:10;
    const VMSchemaRecord *r=vm_schema_record(t.owner,tcp_target(t)); uint32_t arity;
    if(tcp_kind(t)!=SCHEMA_NOMINAL || tcp_arity(t) || !r || r->package!=SCHEMA_TOOLCHAIN ||
       strcmp(r->package_name,"") || strcmp(r->package_version,"") || strcmp(r->module,"workers.panack") ||
       strcmp(r->name,options?"ScopeOptions":"NativeFailure") || r->opaque ||
       vm_schema_enum(t.owner,tcp_target(t)) || vm_schema_guard(t.owner,tcp_target(t)) ||
       !vm_schema_binder(t.owner,r->binder,&arity) || arity || r->field_count!=count) return false;
    for(size_t i=0;i<count;i++) {
        const VMSchemaField *f=vm_schema_field(t.owner,r->field_start+i);
        if(!f || strcmp(f->name,options?option_fields[i]:failure_fields[i])) return false;
        TcpType member={t.owner,NULL,f->type};
        if(options && i==12) { if(!scoped_option(member,SCHEMA_DURATION)) return false; }
        else if(!options && i==7) {
            if(tcp_kind(member)!=SCHEMA_COLLECTION || tcp_target(member)!=SCHEMA_ARRAY || tcp_arity(member)!=1 ||
               !tcp_core(tcp_child(member,0),SCHEMA_NAT)) return false;
        } else if(!tcp_core(member,!options && (i==2 || i==4)?SCHEMA_STR:
                             !options && (i==3 || i==5)?SCHEMA_BOOL:SCHEMA_NAT)) return false;
    }
    return true;
}
static bool scoped_signature(int op, TcpType *a, size_t count, TcpType r)
{
    static const size_t arities[]={3,4,1,1,1,3,2,1,1,1};
    if(op<0 || op>SCOPED_RELEASE || count!=arities[op] || !scoped_result(r)) return false;
    for(size_t i=0;i<count;i++) if(a[i].owner!=r.owner) return false;
    size_t work=0; TcpType success=tcp_child(r,0), error=tcp_child(r,1);
    if(op>=SCOPED_CHANNEL) {
        if(!tcp_core(error,SCHEMA_NAT)) return false;
        if(op==SCOPED_CHANNEL) return scoped_family(a[0],SCHEMA_SCOPE) && tcp_core(a[1],SCHEMA_NAT) &&
            scoped_channel_record(a[2],true) && scoped_channel_record(success,false);
        if(op==SCOPED_RELEASE) return scoped_channel_record(a[0],false) && tcp_core(success,SCHEMA_UNIT);
        if(!scoped_family(a[0],op==SCOPED_RECEIVE?SCHEMA_RECEIVER:SCHEMA_SENDER)) return false;
        if(op==SCOPED_RECEIVE) {
            static const char *const names[]={"None","Some"};
            return tcp_kind(success)==SCHEMA_NOMINAL && tcp_arity(success)==1 &&
                enum_contract(success.owner,tcp_target(success),"Option",1,names,2,true,false) &&
                tcp_same(tcp_child(a[0],0),tcp_child(success,0),&work);
        }
        return tcp_core(success,SCHEMA_UNIT) && (op==SCOPED_CLOSE || tcp_same(tcp_child(a[0],0),a[1],&work));
    }
    if(op==0 || op==1) {
        TcpType handler=a[op==0?0:1];
        if(tcp_kind(handler)!=SCHEMA_CALLABLE || tcp_target(handler)!=SCHEMA_ASYNC || tcp_arity(handler)!=2 ||
           !scoped_result(tcp_child(handler,1))) return false;
        TcpType outcome=tcp_child(handler,1);
        if(op==0) return scoped_family(tcp_child(handler,0),SCHEMA_SCOPE) && tcp_core(a[1],SCHEMA_NAT) &&
            scoped_record(a[2],true) && scoped_record(error,false) && tcp_same(success,outcome,&work);
        return scoped_family(a[0],SCHEMA_SCOPE) && tcp_same(tcp_child(handler,0),a[2],&work) &&
            scoped_option(a[3],SCHEMA_STR) && scoped_family(success,SCHEMA_TASK) && tcp_core(error,SCHEMA_NAT) &&
            tcp_same(tcp_child(success,0),tcp_child(outcome,0),&work) &&
            tcp_same(tcp_child(success,1),tcp_child(outcome,1),&work);
    }
    if(!tcp_core(error,SCHEMA_NAT) || !scoped_family(a[0],op==4?SCHEMA_SCOPE:SCHEMA_TASK)) return false;
    return op==2 ? scoped_result(success) && tcp_same(tcp_child(a[0],0),tcp_child(success,0),&work) &&
        tcp_same(tcp_child(a[0],1),tcp_child(success,1),&work) : tcp_core(success,SCHEMA_UNIT);
}
bool typed_scoped_schema(const VMSchemaOwner *owner,int op,const uint32_t *args,size_t n,uint32_t result)
{
    if(n>4 || (n && !args)) return false;
    TcpType types[4]; for(size_t i=0;i<n;i++) types[i]=(TcpType){owner,NULL,args[i]};
    return scoped_signature(op,types,n,(TcpType){owner,NULL,result});
}
bool typed_scoped_contract(int op,VMSchemaHandle *const *args,size_t n,VMSchemaHandle *result)
{
    if(!result || n>4 || (n && !args)) return false;
    TcpType types[4]; for(size_t i=0;i<n;i++) {
        if(!args[i]) return false;
        types[i]=(TcpType){vm_schema_handle_owner(args[i]),args[i],UINT32_MAX};
    }
    return scoped_signature(op,types,n,(TcpType){vm_schema_handle_owner(result),result,UINT32_MAX});
}

#include "verify.h"

#include "builtins.h"
#include "program.h"
#include "schema.h"
#include "typed_native.h"
#include "scoped_control.h"

#include <stdlib.h>
#include <string.h>

/* Semantic verification is independent of source compilation and runtime checks. */

bool verify_call_edge(const Function *caller, const Function *callee,
                      bool builtin_pure, bool builtin_async, bool builtin_local, bool awaited)
{
    bool async = callee ? callee->is_async : builtin_async;
    bool pure = callee ? callee->pure : builtin_pure;
    if (awaited) {
        return caller->is_async && !caller->pure && async;
    }
    bool local = callee ? callee->local_effect : builtin_local;
    if (caller->pure) return !async && pure;
    return !async && (!(caller->is_async || caller->local_effect) || pure || local);
}

typedef struct {
    size_t pending, first;
    bool blocked, local;
} EffectNode;

typedef struct { size_t caller, next; } EffectEdge;

/* Each direct call contributes one reverse edge. A node becomes local only
 * after every impure dependency has become local and some local effect exists.
 * Cycles remain unresolved, preserving the conservative fixed-point rule. */
static bool infer_local_effects(Program *program)
{
    size_t calls = 0;
    for (size_t i = 0; i < program->count; i++) {
        Function *function = &program->functions[i];
        if (function->pure || function->is_async) continue;
        for (size_t j = 0; j < function->ins_count; j++) {
            if (function->ins[j].op == OP_CALL || function->ins[j].op == OP_TYPED_CALL ||
                function->ins[j].op == OP_SCOPED_CALL || function->ins[j].op == OP_TYPED_STATE_CREATE || function->ins[j].op == OP_TYPED_HTTP_CALL || function->ins[j].op == OP_TYPED_HOST_CALL) {
                if (calls == SIZE_MAX / sizeof(EffectEdge)) return false;
                calls++;
            }
        }
    }
    if (!calls) return true;
    if (program->count > SIZE_MAX / sizeof(EffectNode) ||
        program->count > SIZE_MAX / sizeof(size_t)) return false;
    EffectNode *nodes = calloc(program->count, sizeof(*nodes));
    EffectEdge *edges = malloc(calls * sizeof(*edges));
    size_t *queue = malloc(program->count * sizeof(*queue));
    if (!nodes || !edges || !queue) {
        free(nodes); free(edges); free(queue);
        return false;
    }
    for (size_t i = 0; i < program->count; i++) nodes[i].first = SIZE_MAX;
    size_t used = 0, queued = 0;
    for (size_t i = 0; i < program->count; i++) {
        Function *function = &program->functions[i];
        EffectNode *node = &nodes[i];
        if (function->pure || function->is_async) { node->blocked = true; continue; }
        for (size_t j = 0; j < function->ins_count; j++) {
            Instruction *instruction = &function->ins[j];
            if (instruction->op == OP_CALL_VALUE || instruction->op == OP_AWAIT_VALUE ||
                instruction->op == OP_AWAIT_CALL || instruction->op == OP_TYPED_AWAIT_CALL ||
                instruction->op == OP_TYPED_NATIVE_AWAIT || instruction->op == OP_TYPED_TCP_AWAIT) {
                node->blocked = true;
            } else if (instruction->op == OP_CALL || instruction->op == OP_TYPED_CALL ||
                       instruction->op == OP_SCOPED_CALL || instruction->op == OP_TYPED_STATE_CREATE || instruction->op == OP_TYPED_HOST_CALL || instruction->op == OP_TYPED_HTTP_CALL) {
                const Builtin *entry = builtin(instruction->name);
                if (entry) {
                    bool local = builtin_is_local_state(entry);
                    node->blocked |= !entry->pure && !local;
                    node->local |= local;
                } else {
                    Function *callee = program_function(program, instruction->name);
                    if (!callee || callee->is_async) node->blocked = true;
                    else if (!callee->pure) {
                        size_t target = (size_t)(callee - program->functions);
                        edges[used] = (EffectEdge){i, nodes[target].first};
                        nodes[target].first = used++;
                        node->pending++;
                    }
                }
            }
        }
    }
    for (size_t i = 0; i < program->count; i++) {
        if (!nodes[i].blocked && !nodes[i].pending && nodes[i].local) queue[queued++] = i;
    }
    for (size_t cursor = 0; cursor < queued; cursor++) {
        size_t target = queue[cursor];
        program->functions[target].local_effect = true;
        for (size_t edge = nodes[target].first; edge != SIZE_MAX; edge = edges[edge].next) {
            EffectNode *caller = &nodes[edges[edge].caller];
            caller->local = true;
            caller->pending--;
            if (!caller->blocked && !caller->pending) queue[queued++] = edges[edge].caller;
        }
    }
    free(nodes); free(edges); free(queue);
    return true;
}

typedef struct {
    const char *name;
    size_t slot;
} LocalName;

static int local_name_order(const void *left, const void *right)
{
    return strcmp(((const LocalName *)left)->name, ((const LocalName *)right)->name);
}

static size_t local_name_slot(const LocalName *names, size_t count, const char *name)
{
    size_t low = 0, high = count;
    while (low < high) {
        size_t middle = low + (high - low) / 2;
        int order = strcmp(name, names[middle].name);
        if (!order) return names[middle].slot;
        if (order < 0) high = middle;
        else low = middle + 1;
    }
    return SIZE_MAX;
}

static bool local_instruction(uint8_t op)
{
    return op == OP_LOAD || op == OP_STORE || op == OP_ITER_INIT || op == OP_ITER_NEXT;
}

/* Temporary sorted names avoid repeated runtime searches. No owned plan remains. */
static bool prepare_locals(Function *function)
{
    size_t count = function->param_count;
    for (size_t i = 0; i < function->ins_count; i++) {
        uint8_t op = function->ins[i].op;
        size_t extra = op == OP_ITER_NEXT ? 2 : local_instruction(op) ? 1 : 0;
        if (extra > SIZE_MAX - count) return false;
        count += extra;
    }
    function->local_count = 0;
    if (!count) return true;
    if (count > SIZE_MAX / sizeof(LocalName)) return false;
    LocalName *names = malloc(count * sizeof(*names));
    if (!names) return false;
    size_t used = 0;
    for (size_t i = 0; i < function->param_count; i++) {
        names[used++] = (LocalName){function->params[i], i};
    }
    for (size_t i = 0; i < function->ins_count; i++) {
        Instruction *in = &function->ins[i];
        if (local_instruction(in->op)) names[used++] = (LocalName){in->name, SIZE_MAX};
        if (in->op == OP_ITER_NEXT) names[used++] = (LocalName){in->name2, SIZE_MAX};
    }
    qsort(names, used, sizeof(*names), local_name_order);
    size_t unique = 0, slots = function->param_count;
    for (size_t i = 0; i < used;) {
        LocalName entry = names[i++];
        while (i < used && !strcmp(entry.name, names[i].name)) {
            if (names[i].slot != SIZE_MAX) entry.slot = names[i].slot;
            i++;
        }
        if (entry.slot == SIZE_MAX) entry.slot = slots++;
        names[unique++] = entry;
    }
    for (size_t i = 0; i < function->ins_count; i++) {
        Instruction *in = &function->ins[i];
        if (local_instruction(in->op)) in->local_slot = local_name_slot(names, unique, in->name);
        if (in->op == OP_ITER_NEXT) in->local_slot2 = local_name_slot(names, unique, in->name2);
    }
    function->local_count = slots;
    free(names);
    return true;
}

bool verify_schema_functions(const Program *p, const char **error)
{
    if (!p->schema_owner) return true;
    if (p->count > VM_SCHEMA_MAX_FUNCTIONS || (p->count && !p->functions)) {
        *error = "invalid schema function table";
        return false;
    }
    for (size_t i = 0;; i++) {
        const VMSchemaFunction *contract = vm_schema_function(p->schema_owner, i);
        if (!contract) return true;
        if (contract->function >= p->count) {
            *error = "schema function index out of range";
            return false;
        }
        const Function *function = &p->functions[contract->function];
        if (function->param_count != contract->parameter_count ||
            function->pure != (contract->effect == SCHEMA_PURE) ||
            function->is_async != (contract->effect == SCHEMA_ASYNC)) {
            *error = "schema function signature mismatch";
            return false;
        }
    }
}

static bool typed_expression_in_scope(const VMSchemaOwner *owner, uint32_t expression,
                                      uint32_t binder, size_t depth, size_t *work)
{
    if (depth >= VM_SCHEMA_MAX_DEPTH || (*work)++ >= VM_SCHEMA_MAX_COMPARE_WORK) return false;
    const VMSchemaType *type = vm_schema_type(owner, expression);
    if (!type) return false;
    if (type->kind == SCHEMA_PARAMETER) return type->binder == binder;
    for (size_t i = 0; i < type->argument_count; i++) {
        uint32_t child;
        if (!vm_schema_argument(owner, type->argument_start + i, &child) ||
            !typed_expression_in_scope(owner, child, binder, depth + 1, work)) return false;
    }
    return true;
}

static bool typed_conversion_possible(const VMSchemaOwner *owner, uint32_t source, uint32_t target,
                                       size_t depth, size_t *work, bool invariant)
{
    if (depth >= VM_SCHEMA_MAX_DEPTH || (*work)++ >= VM_SCHEMA_MAX_COMPARE_WORK) return false;
    const VMSchemaType *from = vm_schema_type(owner, source), *to = vm_schema_type(owner, target);
    if (!from || !to) return false;
    /* A parameter-dependent relation is checked after frame substitution. */
    if (from->kind == SCHEMA_PARAMETER || to->kind == SCHEMA_PARAMETER) return true;
    if (from->kind == SCHEMA_GUARD || to->kind == SCHEMA_GUARD) {
        if (invariant) return from->kind == to->kind && from->target == to->target;
        const VMSchemaGuard *a = from->kind == SCHEMA_GUARD ? vm_schema_guard(owner, from->target) : NULL;
        const VMSchemaGuard *b = to->kind == SCHEMA_GUARD ? vm_schema_guard(owner, to->target) : NULL;
        return typed_conversion_possible(owner, a ? a->base : source, b ? b->base : target,
                                         depth + 1, work, false);
    }
    if (from->kind != to->kind) return false;
    if (from->kind == SCHEMA_CORE)
        return from->target == to->target || (!invariant && from->target == SCHEMA_NAT && to->target == SCHEMA_INT);
    if ((from->kind != SCHEMA_NOMINAL && from->kind != SCHEMA_COLLECTION &&
         from->kind != SCHEMA_ENDPOINT && from->kind != SCHEMA_CALLABLE && from->kind != SCHEMA_STATE && from->kind != SCHEMA_HOST && from->kind != SCHEMA_SCOPED) ||
        (from->target != to->target && !(from->kind == SCHEMA_CALLABLE && !invariant &&
            from->target == SCHEMA_PURE && to->target == SCHEMA_IMPURE)) ||
        from->argument_count != to->argument_count)
        return false;
    for (size_t i = 0; i < from->argument_count; i++) {
        uint32_t a, b;
        if (!vm_schema_argument(owner, from->argument_start + i, &a) ||
            !vm_schema_argument(owner, to->argument_start + i, &b) ||
            !typed_conversion_possible(owner, a, b, depth + 1, work,
                invariant || from->kind == SCHEMA_ENDPOINT || from->kind == SCHEMA_CALLABLE || from->kind == SCHEMA_STATE || from->kind == SCHEMA_HOST || from->kind == SCHEMA_SCOPED)) return false;
    }
    return true;
}

/* Approved pure operations produce scalar/structural values or retain existing
 * children. They cannot create nominal identity or invoke callbacks. Typed
 * construction, entry and return still enforce actual nominal contracts. */
static bool typed_native_builtin(const char *name)
{
    static const char *const allowed[] = {
        "map_keys", "map", "set", "map_put", "map_get", "map_has", "set_add", "set_has",
        "append", "concat", "len", "slice", "reverse", "starts_with", "starts_with_at",
        "is_digit", "is_letter", "is_whitespace", "nat_from_str", "utf8_encode",
        "byte_append", "byte_get", "byte_len", "bytes_concat", "utf8_decode",
        "quotient", "nat", "dec", "format_decimal_numeric", "duration_ticks", "sha256_hash",
        "instant_add", "instant_difference", "instant_before",
        "numeric_is_integral", "http_bytes_slice", "duration_nanoseconds", "path_native_bytes",
        "path_display", "path_absolute", "path_directory", "bytes", "$unit", "path_current",
        "path_join", "path_suffix", "path_parent", "path_is_absolute", "path_with_suffix"
    };
    for (size_t i = 0; i < sizeof(allowed) / sizeof(allowed[0]); i++) {
        if (!strcmp(name, allowed[i])) return true;
    }
    return false;
}

static bool verify_typed_profile(const Program *p, const char **error)
{
    if (!program_typed_version(p->typed_version) || !p->schema_owner) goto invalid;
    uint32_t native_results[TYPED_NATIVE_RESULT_COUNT];
    for (size_t i = 0; i < TYPED_NATIVE_RESULT_COUNT; i++) native_results[i] = UINT32_MAX;
    /* Use a private ordered view; publish verified flags only after all checks. */
    for (size_t i = 0; i < p->count; i++)
        if (!p->functions[i].name ||
            (i && strcmp(p->functions[i - 1].name, p->functions[i].name) >= 0)) goto invalid;
    Program ordered = *p;
    ordered.verified_function_order = true;
    for (size_t i = 0;; i++) {
        const VMSchemaRecord *record = vm_schema_record(p->schema_owner, i);
        if (!record) break;
        uint32_t arity;
        if (!vm_schema_binder(p->schema_owner, record->binder, &arity)) goto invalid;
    }
    for (size_t i = 0;; i++) {
        const VMSchemaType *type = vm_schema_type(p->schema_owner, i);
        if (!type) break;
        if (type->kind == SCHEMA_CORE || type->kind == SCHEMA_PARAMETER || type->kind == SCHEMA_COLLECTION ||
            type->kind == SCHEMA_ENDPOINT || type->kind == SCHEMA_CALLABLE || type->kind == SCHEMA_STATE ||
            type->kind == SCHEMA_GUARD || type->kind == SCHEMA_HOST) continue;
        if (type->kind == SCHEMA_SCOPED && p->typed_version == 11) continue;
        if (type->kind != SCHEMA_NOMINAL) goto invalid;
    }
    for (size_t i = 0; i < p->count; i++) {
        const VMSchemaFunction *contract = vm_schema_function(p->schema_owner, i);
        uint32_t arity;
        if (!contract || contract->function != i ||
            !vm_schema_binder(p->schema_owner, contract->binder, &arity) ||
            (!strcmp(p->functions[i].name, "main") && arity)) goto invalid;
        for (size_t j = 0; j < p->functions[i].ins_count; j++) {
            Instruction *in = &p->functions[i].ins[j];
            switch (in->op) {
            case OP_TYPED_VARIANT:
            case OP_TYPED_MATCH: {
                if (in->op == OP_TYPED_MATCH && in->count > UINT32_MAX) goto invalid;
                uint32_t expression = in->op == OP_TYPED_MATCH ? (uint32_t)in->count : in->target;
                const VMSchemaType *type = vm_schema_type(p->schema_owner, expression);
                size_t work = 0;
                if (!type || type->kind != SCHEMA_NOMINAL ||
                    !typed_expression_in_scope(p->schema_owner, expression, contract->binder, 0, &work)) goto invalid;
                const VMSchemaEnum *group = vm_schema_enum(p->schema_owner, type->target);
                if (!group || in->arity >= group->variant_count) goto invalid;
                const VMSchemaVariant *choice = vm_schema_variant(p->schema_owner, group->variant_start + in->arity);
                if (in->op == OP_TYPED_VARIANT && in->count != choice->payload_count) goto invalid;
                break;
            }
            case OP_TYPED_CONVERT: {
                size_t work = 0;
                if (in->count > UINT32_MAX ||
                    !typed_expression_in_scope(p->schema_owner, in->target, contract->binder, 0, &work) ||
                    !typed_expression_in_scope(p->schema_owner, (uint32_t)in->count, contract->binder, 0, &work) ||
                    !typed_conversion_possible(p->schema_owner, in->target, (uint32_t)in->count, 0, &work, false)) goto invalid;
                break;
            }
            case OP_CONST: if (in->constant.tag > 5) goto invalid; break;
            case OP_LOAD: case OP_STORE: case OP_POP: case OP_FIELD_GET: case OP_RETURN: break;
            case OP_MAKE_ARRAY: case OP_INDEX_GET: case OP_MAKE_RANGE: break;
            case OP_ITER_INIT: case OP_ITER_NEXT: break;
            case OP_INTERPOLATE: if (!in->count || in->count > UINT16_MAX || !in->items) goto invalid; break;
            case OP_UNARY: if (in->code > 1) goto invalid; break;
            case OP_BINARY: if (in->code > 12) goto invalid; break;
            case OP_MATCH_FAIL: case OP_JUMP: case OP_JUMP_FALSE: break;
            case OP_TYPED_STATE_CREATE: {
                const VMSchemaType *type = vm_schema_type(p->schema_owner, in->target);
                size_t work = 0;
                if (!typed_state_creator(in->name) || !type || type->kind != SCHEMA_STATE ||
                    in->arity != 1 || in->count || in->type_arguments ||
                    !typed_expression_in_scope(p->schema_owner, in->target, contract->binder, 0, &work)) goto invalid;
                break;
            }
            case OP_TYPED_CLOSURE: {
                Function *target = in->name && !builtin(in->name) ? program_function(&ordered, in->name) : NULL;
                size_t work = 0;
                if (!target || in->arity > VM_SCHEMA_MAX_ARITY || in->count > VM_SCHEMA_MAX_ARITY ||
                    (in->count && !in->type_arguments) ||
                    !typed_expression_in_scope(p->schema_owner, in->target, contract->binder, 0, &work) ||
                    !vm_schema_closure_expression(p->schema_owner, in->target,
                        (uint32_t)(target - p->functions), in->arity, in->type_arguments, in->count)) goto invalid;
                for (size_t k = 0; k < in->count; k++)
                    if (!typed_expression_in_scope(p->schema_owner, in->type_arguments[k],
                                                   contract->binder, 0, &work)) goto invalid;
                break;
            }
            case OP_TYPED_FUNCTION: {
                Function *target = in->name && !builtin(in->name) ? program_function(&ordered, in->name) : NULL;
                if (!target || in->count || in->type_arguments ||
                    !vm_schema_callable_expression(p->schema_owner, in->target,
                                                    (uint32_t)(target - p->functions))) goto invalid;
                break;
            }
            case OP_CALL_VALUE:
            case OP_AWAIT_VALUE:
                if (in->arity > VM_SCHEMA_MAX_ARITY) goto invalid;
                break;
            case OP_SCOPED_CALL: {
                int op=typed_scoped_native(in->name); size_t work=0;
                if(p->typed_version!=11 || op<0 || in->count!=in->arity || in->count>4 ||
                   (in->count && !in->type_arguments) ||
                   !typed_expression_in_scope(p->schema_owner,in->target,contract->binder,0,&work)) goto invalid;
                for(size_t k=0;k<in->count;k++)
                    if(!typed_expression_in_scope(p->schema_owner,in->type_arguments[k],contract->binder,0,&work)) goto invalid;
                if(!typed_scoped_schema(p->schema_owner,op,in->type_arguments,in->count,in->target)) goto invalid;
                break;
            }
            case OP_TYPED_HOST_CALL:
            case OP_TYPED_HTTP_CALL:
            case OP_TYPED_TCP_AWAIT: {
                size_t work = 0;
                if (in->count != in->arity || in->arity > VM_SCHEMA_MAX_ARITY ||
                    (in->count && !in->type_arguments) ||
                    !typed_expression_in_scope(p->schema_owner, in->target, contract->binder, 0, &work)) goto invalid;
                for (size_t k = 0; k < in->count; k++)
                    if (!typed_expression_in_scope(p->schema_owner, in->type_arguments[k], contract->binder, 0, &work)) goto invalid;
                if (!(in->op == OP_TYPED_HOST_CALL
                    ? typed_host_schema(p->schema_owner, typed_host_native(in->name), in->type_arguments, in->count, in->target)
                    : in->op == OP_TYPED_HTTP_CALL
                    ? typed_http_schema(p->schema_owner, typed_http_native(in->name), in->type_arguments, in->count, in->target)
                    : typed_tcp_schema(p->schema_owner, typed_tcp_native(in->name), in->type_arguments, in->count, in->target))) goto invalid;
                break;
            }
            case OP_TYPED_NATIVE_AWAIT: {
                const Builtin *native = in->name ? builtin(in->name) : NULL;
                size_t work = 0;
                if (!native || !typed_worker_native(in->name) || in->count || in->type_arguments ||
                    in->arity > VM_SCHEMA_MAX_ARITY ||
                    !typed_expression_in_scope(p->schema_owner, in->target, contract->binder, 0, &work) ||
                    !(native->dispatch == BUILTIN_CRAWL_RUN
                        ? typed_crawl_result_schema(p->schema_owner, in->target)
                        : typed_crawl_registry_operation(in->name) >= 0 ? typed_crawl_registry_result_schema(p->schema_owner, in->target, typed_crawl_registry_operation(in->name))
                        : native->dispatch == BUILTIN_CRAWL_SCHEDULE ? typed_crawl_schedule_result_schema(p->schema_owner, in->target)
                        : native->dispatch == BUILTIN_CRAWL_BATCH ? typed_crawl_batch_result_schema(p->schema_owner, in->target)
                        : typed_worker_result_schema(p->schema_owner, in->target, native->dispatch == BUILTIN_WORKER_SEND))) goto invalid;
                break;
            }
            case OP_AWAIT_CALL:
            case OP_TYPED_AWAIT_CALL:
            case OP_TYPED_CALL:
            case OP_CALL: {
                if (!in->name) goto invalid;
                if (typed_scoped_native(in->name)>=0) goto invalid;
                if (builtin(in->name)) {
                    int native_result = typed_native_result_id(in->name);
                    if (in->op == OP_AWAIT_CALL && typed_worker_native(in->name) && strcmp(in->name, "worker_crawl_run_async") && strcmp(in->name, "worker_crawl_batch_async") && strcmp(in->name, "worker_crawl_schedule_async") && typed_crawl_registry_operation(in->name) < 0) break;
                    if ((in->op == OP_CALL || in->op == OP_AWAIT_CALL) && typed_state_access(in->name)) break;
                    if (in->op != OP_CALL) goto invalid;
                    if (native_result >= 0) {
                        if (native_results[native_result] == UINT32_MAX &&
                            !typed_native_find_result(p->schema_owner, native_result, &native_results[native_result])) goto invalid;
                        in->target = native_results[native_result];
                    } else if (!typed_native_builtin(in->name)) goto invalid;
                    break; /* Common verification still checks arity and effect. */
                }
                Function *target = program_function(&ordered, in->name);
                const VMSchemaFunction *callee = target ? vm_schema_function(p->schema_owner,
                    (size_t)(target - p->functions)) : NULL;
                uint32_t generics;
                if (!callee || !vm_schema_binder(p->schema_owner, callee->binder, &generics) ||
                    generics != ((in->op == OP_TYPED_CALL || in->op == OP_TYPED_AWAIT_CALL) ? in->count : 0) ||
                    ((in->op == OP_TYPED_CALL || in->op == OP_TYPED_AWAIT_CALL) && in->count && !in->type_arguments)) goto invalid;
                size_t work = 0;
                if (in->op == OP_TYPED_CALL || in->op == OP_TYPED_AWAIT_CALL)
                    for (size_t k = 0; k < in->count; k++)
                        if (!typed_expression_in_scope(p->schema_owner, in->type_arguments[k],
                                                       contract->binder, 0, &work)) goto invalid;
                break;
            }
            case OP_TYPED_RECORD: {
                const VMSchemaType *type = vm_schema_type(p->schema_owner, in->target);
                size_t work = 0;
                if (!type || type->kind != SCHEMA_NOMINAL ||
                    !typed_expression_in_scope(p->schema_owner, in->target, contract->binder, 0, &work) ||
                    vm_schema_enum(p->schema_owner, type->target)) goto invalid;
                const VMSchemaRecord *record = vm_schema_record(p->schema_owner, type->target);
                if (!record || in->count != record->field_count) goto invalid;
                break;
            }
            default: goto invalid;
            }
        }
    }
    if (vm_schema_function(p->schema_owner, p->count)) goto invalid;
    return true;
invalid:
    *error = "unsupported typed execution profile";
    return false;
}

bool verify(Program *p, const char **error)
{
    p->verified_function_order = false;
    p->resolved_calls = false;
    p->resolved_locals = false;
    p->resolved_constants = false;
    p->constant_count = 0;
    p->verified_typed = false;
    if (p->schema_owner) {
        if (p->functions && p->count <= VM_SCHEMA_MAX_FUNCTIONS) {
            for (size_t i = 0; i < p->count; i++) p->functions[i].local_effect = false;
        }
        if (!verify_schema_functions(p, error)) return false;
        if (!program_typed_version(p->typed_version)) {
            *error = "typed artifact execution is not implemented";
            return false;
        }
        if (!verify_typed_profile(p, error)) return false;
    }
    if (p->typed_version && !p->schema_owner) { *error = "typed schemas missing"; return false; }
    for (size_t i = 0; i < p->count; i++) p->functions[i].local_effect = false;
    Function *main = program_function(p, "main");
    if (!main) {
        *error = "bytecode has no main function";
        return false;
    }
    if (main->param_count) {
        *error = "main must not have parameters";
        return false;
    }
    for (size_t i = 0; i < p->count; i++) {
        Function *function = &p->functions[i];
        if ((function->pure && function->is_async) || !function->name[0]) {
            *error = "invalid function signature";
            return false;
        }
        if (i && strcmp(p->functions[i - 1].name, function->name) >= 0) {
            *error = "functions are not in canonical order";
            return false;
        }
    }
    /* A private view enables indexed lookup after checking canonical order,
     * without publishing verified flags on an object that may still fail. */
    Program ordered = *p;
    ordered.verified_function_order = true;
    if (!infer_local_effects(&ordered)) {
        *error = "native VM out of memory";
        return false;
    }
    for (size_t i = 0; i < p->count; i++) {
        Function *function = &p->functions[i];
        for (size_t a = 0; a < function->param_count; a++) {
            for (size_t b = a + 1; b < function->param_count; b++) {
                if (!strcmp(function->params[a], function->params[b])) {
                    *error = "invalid function signature";
                    return false;
                }
            }
        }
        if (!function->ins_count) {
            *error = "bytecode function is empty";
            return false;
        }
        bool returned = false;
        for (size_t j = 0; j < function->ins_count; j++) {
            Instruction *instruction = &function->ins[j];
            if (instruction->op == OP_RETURN) {
                returned = true;
            }
            if (instruction->op == OP_INTERPOLATE && !instruction->count) {
                *error = "invalid INTERPOLATE operand";
                return false;
            }
            if ((instruction->op == OP_ITER_NEXT || instruction->op == OP_MATCH_VARIANT || instruction->op == OP_TYPED_MATCH ||
                 instruction->op == OP_JUMP_FALSE || instruction->op == OP_JUMP) &&
                instruction->target >= function->ins_count) {
                *error = "invalid jump target";
                return false;
            }
            if ((instruction->op > OP_AWAIT_VALUE && !(program_typed_version(p->typed_version) &&
                 (instruction->op == OP_TYPED_HOST_CALL || instruction->op == OP_TYPED_HTTP_CALL || instruction->op == OP_SCOPED_CALL || instruction->op == OP_TYPED_STATE_CREATE || instruction->op == OP_TYPED_CLOSURE || instruction->op == OP_TYPED_FUNCTION ||
                  instruction->op == OP_TYPED_NATIVE_AWAIT || instruction->op == OP_TYPED_TCP_AWAIT ||
                  instruction->op == OP_TYPED_RECORD ||
                  instruction->op == OP_TYPED_CALL || instruction->op == OP_TYPED_AWAIT_CALL || instruction->op == OP_TYPED_CONVERT ||
                  instruction->op == OP_TYPED_VARIANT || instruction->op == OP_TYPED_MATCH))) ||
                (instruction->op == OP_AWAIT_VALUE && !function->is_async)) {
                *error = "invalid async instruction";
                return false;
            }
            if (instruction->op == OP_CALL || instruction->op == OP_TYPED_CALL ||
                instruction->op == OP_TYPED_HOST_CALL || instruction->op == OP_TYPED_HTTP_CALL || instruction->op == OP_SCOPED_CALL || instruction->op == OP_TYPED_STATE_CREATE || instruction->op == OP_AWAIT_CALL || instruction->op == OP_TYPED_AWAIT_CALL ||
                instruction->op == OP_TYPED_NATIVE_AWAIT || instruction->op == OP_TYPED_TCP_AWAIT) {
                const Builtin *b = builtin(instruction->op == OP_TYPED_TCP_AWAIT ? typed_tcp_backend(instruction->name) : instruction->op == OP_TYPED_HTTP_CALL ? typed_http_backend(instruction->name) : instruction->name);
                if (b && !program_typed_version(p->typed_version) &&
                    (!strcmp(b->name, "worker_crawl_run_async") || !strcmp(b->name, "worker_crawl_batch_async") || !strcmp(b->name, "worker_crawl_schedule_async") || typed_crawl_registry_operation(b->name) >= 0 || !strcmp(b->name, "worker_send_value_async") || !strcmp(b->name, "worker_receive_value_async"))) {
                    *error = "composite worker operations require typed bytecode";
                    return false;
                }
                Function *called = b ? NULL : program_function(&ordered, instruction->name);
                if (!b && !called) {
                    *error = "call to unknown function";
                    return false;
                }
                instruction->resolved_builtin = b;
                instruction->resolved_function = b ? NULL : called;
                if (!b && program_typed_version(p->typed_version) &&
                    (instruction->op == OP_CALL || instruction->op == OP_AWAIT_CALL ||
                     instruction->op == OP_TYPED_CALL || instruction->op == OP_TYPED_AWAIT_CALL)) {
                    instruction->target = (uint32_t)(called - p->functions);
                }
                size_t arity = b ? b->arity : called->param_count;
                if (instruction->arity != arity) {
                    *error = "call arity mismatch";
                    return false;
                }
                if (!verify_call_edge(function, b ? NULL : called, b && b->pure,
                                      builtin_is_async(b), builtin_is_local_state(b),
                                      (instruction->op == OP_AWAIT_CALL || instruction->op == OP_TYPED_AWAIT_CALL ||
                                       instruction->op == OP_TYPED_NATIVE_AWAIT || instruction->op == OP_TYPED_TCP_AWAIT ||
                                       ((instruction->op == OP_SCOPED_CALL || instruction->op == OP_TYPED_STATE_CREATE || instruction->op == OP_TYPED_HOST_CALL || instruction->op == OP_TYPED_HTTP_CALL) && builtin_is_async(b))))) {
                    *error = function->pure ? "pure function calls impure function" : "invalid async call effect";
                    return false;
                }
            }
        }
        if (!returned) {
            *error = "bytecode function has no RETURN";
            return false;
        }
    }
    for (size_t i = 0; i < p->count; i++) {
        if (!prepare_locals(&p->functions[i])) {
            *error = "native VM out of memory";
            return false;
        }
    }
    for (size_t i = 0; i < p->count; i++) {
        Function *function = &p->functions[i];
        for (size_t j = 0; j < function->ins_count; j++) {
            Instruction *instruction = &function->ins[j];
            if (instruction->op == OP_CONST && instruction->constant.tag <= 3) {
                if (p->constant_count == SIZE_MAX / sizeof(Value *)) {
                    *error = "too many runtime constants";
                    return false;
                }
                instruction->constant_slot = p->constant_count++;
            }
        }
    }
    p->resolved_constants = true;
    p->verified_function_order = true;
    p->resolved_calls = true;
    p->resolved_locals = true;
    p->verified_typed = program_typed_version(p->typed_version);
    return true;
}

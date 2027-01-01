#include "schema.h"
#include "http_state.h"
#include "digest.h"
#include "gzip_stream.h"
#include "filesystem_stage.h"

#include "utf8.h"
#include "value.h"
#include "state.h"
#include "numeric.h"

#include <limits.h>
#include <stdalign.h>
#include <stdlib.h>
#include <string.h>

static ValueKind host_value_kind(uint32_t target)
{
    static const ValueKind kinds[]={V_HTTP_STATE,V_HTTP_CONNECTION,V_HTTP_WRITER,V_HTTP_STREAM,V_SHA256_CONTEXT,V_GZIP_DECODER,V_DIRECTORY_STAGE};
    return target<=SCHEMA_DIRECTORY_STAGE?kinds[target]:V_UNIT;
}
static VMSchemaHandle *host_value_contract(const Value *value)
{
    if(value&&value->kind==V_SHA256_CONTEXT)return digest_value_contract(value);
    if(value&&value->kind==V_GZIP_DECODER)return gzip_value_contract(value);
    if(value&&value->kind==V_DIRECTORY_STAGE)return filesystem_stage_value_contract(value);
    return http_value_contract(value);
}

typedef struct {
    const VMSchemaHandle *left, *right;
} SchemaPair;

/* Reused synchronously on the budget's owning thread, with no callbacks or
 * nested schema operations. Keep bounded scratch space off execution stacks. */
typedef union {
    struct {
        uint32_t scopes[VM_SCHEMA_MAX_TYPES];
        uint8_t depths[VM_SCHEMA_MAX_TYPES];
    } validation;

    struct {
        uint8_t states[VM_SCHEMA_MAX_TYPES], depths[VM_SCHEMA_MAX_TYPES];
        uint32_t order[VM_SCHEMA_MAX_TYPES];
        VMSchemaHandle *resolved[VM_SCHEMA_MAX_TYPES];
    } resolution;

    struct {
        bool types[VM_SCHEMA_MAX_TYPES], declarations[VM_SCHEMA_MAX_DECLARATIONS];
        uint32_t pending[VM_SCHEMA_MAX_TYPES];
        uint64_t parameters[VM_SCHEMA_MAX_TYPES], stored[VM_SCHEMA_MAX_DECLARATIONS];
        size_t count;
    } snapshot;
    SchemaPair pairs[VM_SCHEMA_MAX_TYPES];
    uint32_t products[2][VM_SCHEMA_GUARD_PRODUCT_LIMBS];
    struct { uint32_t arena[8192], scratch[8192]; } arithmetic;
} SchemaWorkspace;

_Static_assert(sizeof(SchemaWorkspace) == 65536, "schema scratch budget must not grow");

enum { IDLE_CALL_SLOTS = 16 };

struct VMSchemaBudget {
    size_t refs, used, limit;
    bool closed;
    SchemaWorkspace workspace;
    VMSchemaOwner *active_owner;
    VMSchemaCall *idle[IDLE_CALL_SLOTS];
};

typedef struct { VMSchemaGuardOp op; uint32_t left, right; PnBigInt number; int exponent; } GuardNode;

struct VMSchemaOwner {
    size_t refs, charge;
    VMSchemaBudget *budget;
    VMSchemaInput tables;
    VMSchemaFunctions functions;
    VMSchemaVariants variants;
    const VMSchemaGuard *guards; size_t guard_count;
    const GuardNode *guard_nodes;
    const VMSchemaGuard **guard_by_declaration;
    /* Weak slots: live non-generic nominal handles retain the owner, never vice versa. */
    VMSchemaHandle **nominal_handles;
    /* Core leaves likewise share only while a caller retains their handle. */
    VMSchemaHandle *core_handles[SCHEMA_VOID + 1];
    /* Weak slots indexed by function-table position, not sparse function IDs. */
    VMSchemaCall **calls;
    /* Closed compound roots share only while an external reference keeps them live. */
    VMSchemaHandle **root_handles;
    uint64_t *closed_types;
    uint64_t arithmetic_guards[(VM_SCHEMA_MAX_DECLARATIONS + 63) / 64];
};

typedef struct {
    size_t size, records, types, arguments, fields, binders, text, functions, parameters, calls;
    size_t enums, variants, payloads, guards, guard_nodes, guard_limbs, guard_index, nominal_handles;
    size_t root_handles, closed_types;
} Layout;

VMSchemaBudget *vm_schema_budget_create(size_t limit)
{
    VMSchemaBudget *budget = calloc(1, sizeof(*budget));
    if (budget) {
        budget->refs = 1;
        budget->limit = limit;
    }
    return budget;
}

static void discard_idle_calls(VMSchemaBudget *budget)
{
    for (size_t i = 0; i < IDLE_CALL_SLOTS; i++) {
        VMSchemaCall *call = budget->idle[i];
        budget->idle[i] = NULL;
        if (call) vm_schema_call_release(call);
    }
}

bool vm_schema_calls_begin(VMSchemaOwner *owner)
{
    if (!owner || owner->budget->closed || owner->budget->active_owner) return false;
    owner->budget->active_owner = owner;
    return true;
}

void vm_schema_calls_end(VMSchemaOwner *owner)
{
    VMSchemaBudget *budget = owner->budget;
    budget->active_owner = NULL;
    discard_idle_calls(budget);
}

/* Any owner sharing this budget may need the space. Releasing calls
 * uses no resolution workspace, even during partial construction. */
static bool budget_fits(VMSchemaBudget *budget, size_t bytes)
{
    if (bytes <= budget->limit - budget->used) return true;
    if (!budget->active_owner) return false;
    discard_idle_calls(budget);
    return bytes <= budget->limit - budget->used;
}

void vm_schema_budget_close(VMSchemaBudget *budget)
{
    if (budget) {
        budget->closed = true;
        if (budget->active_owner) discard_idle_calls(budget);
    }
}

void vm_schema_budget_release(VMSchemaBudget *budget)
{
    if (budget && !--budget->refs) {
        free(budget);
    }
}

size_t vm_schema_budget_used(const VMSchemaBudget *budget)
{
    return budget ? budget->used : 0;
}

static bool slice(size_t start, size_t count, size_t total)
{
    return start <= total && count <= total - start;
}

static VMSchemaStatus name_size(const char *name, bool empty, size_t *total)
{
    if (!name) {
        return SCHEMA_INVALID;
    }
    size_t length = 0;
    while (length <= VM_SCHEMA_MAX_NAME && name[length]) {
        length++;
    }
    if (length > VM_SCHEMA_MAX_NAME) {
        return SCHEMA_LIMIT;
    }
    if ((!empty && !length) || !utf8((const uint8_t *)name, length)) {
        return SCHEMA_INVALID;
    }
    if (length + 1 > VM_SCHEMA_MAX_TEXT - *total) {
        return SCHEMA_LIMIT;
    }
    *total += length + 1;
    return SCHEMA_OK;
}

static bool same_declaration(const VMSchemaRecord *a, const VMSchemaRecord *b)
{
    return a->package == b->package && !strcmp(a->package_name, b->package_name) &&
           !strcmp(a->package_version, b->package_version) && !strcmp(a->module, b->module) &&
           !strcmp(a->name, b->name);
}

static VMSchemaStatus validate(const VMSchemaInput *in, size_t *text_size,
                               SchemaWorkspace *workspace)
{
    if (!in) {
        return SCHEMA_INVALID;
    }
    if (in->record_count > VM_SCHEMA_MAX_DECLARATIONS || in->type_count > VM_SCHEMA_MAX_TYPES ||
        in->argument_count > VM_SCHEMA_MAX_ARGUMENTS || in->field_count > VM_SCHEMA_MAX_FIELDS ||
        in->binder_count > VM_SCHEMA_MAX_BINDERS) {
        return SCHEMA_LIMIT;
    }
    if ((in->record_count && !in->records) || (in->type_count && !in->types) ||
        (in->argument_count && !in->arguments) || (in->field_count && !in->fields) ||
        (in->binder_count && !in->binders)) {
        return SCHEMA_INVALID;
    }
    for (size_t i = 0; i < in->binder_count; i++) {
        if (in->binders[i] > VM_SCHEMA_MAX_ARITY) {
            return SCHEMA_LIMIT;
        }
    }
    *text_size = 0;
    for (size_t i = 0; i < in->record_count; i++) {
        const VMSchemaRecord *record = &in->records[i];
        if (record->package < SCHEMA_STANDALONE || record->package > SCHEMA_TOOLCHAIN ||
            record->binder >= in->binder_count ||
            !slice(record->field_start, record->field_count, in->field_count)) {
            return SCHEMA_INVALID;
        }
        if (record->field_count > VM_SCHEMA_MAX_ARITY) {
            return SCHEMA_LIMIT;
        }
        const char *names[] = {record->package_name, record->package_version, record->module,
                               record->name};
        for (size_t j = 0; j < 4; j++) {
            VMSchemaStatus status =
                name_size(names[j], j < 2 && record->package != SCHEMA_MANIFEST, text_size);
            if (status != SCHEMA_OK) {
                return status;
            }
        }
        if (record->package != SCHEMA_MANIFEST &&
            (*record->package_name || *record->package_version)) {
            return SCHEMA_INVALID;
        }
        for (size_t j = 0; j < i; j++) {
            if (same_declaration(record, &in->records[j]) ||
                record->binder == in->records[j].binder) {
                return SCHEMA_INVALID;
            }
        }
    }
    for (size_t i = 0; i < in->field_count; i++) {
        VMSchemaStatus status = name_size(in->fields[i].name, false, text_size);
        if (status != SCHEMA_OK) {
            return status;
        }
        if (in->fields[i].type >= in->type_count ||
            (in->types[in->fields[i].type].kind==SCHEMA_CORE&&in->types[in->fields[i].type].target==SCHEMA_VOID)) {
            return SCHEMA_INVALID;
        }
    }
    for (size_t i = 0; i < in->argument_count; i++) {
        if (in->arguments[i] >= in->type_count) {
            return SCHEMA_INVALID;
        }
    }
    /* Reusable, bounded validation workspace. Expression edges point backwards;
     * declaration recursion is represented by nominal targets, not cyclic edges. */
    uint32_t *scopes = workspace->validation.scopes;
    uint8_t *depths = workspace->validation.depths;
    for (size_t i = 0; i < in->type_count; i++) {
        const VMSchemaType *type = &in->types[i];
        scopes[i] = VM_SCHEMA_CLOSED;
        depths[i] = 1;
        if (type->kind == SCHEMA_PARAMETER) {
            if (type->binder >= in->binder_count || type->target >= in->binders[type->binder] ||
                type->argument_start || type->argument_count) {
                return SCHEMA_INVALID;
            }
            scopes[i] = type->binder;
        } else if (type->kind == SCHEMA_CORE) {
            if (type->binder != VM_SCHEMA_CLOSED || type->target > SCHEMA_VOID ||
                type->argument_start || type->argument_count) {
                return SCHEMA_INVALID;
            }
        } else if (type->kind == SCHEMA_GUARD) {
            if (type->binder != VM_SCHEMA_CLOSED || type->target >= in->record_count ||
                type->argument_start || type->argument_count) return SCHEMA_INVALID;
        } else if (type->kind == SCHEMA_NOMINAL || type->kind == SCHEMA_COLLECTION ||
                   type->kind == SCHEMA_ENDPOINT || type->kind == SCHEMA_CALLABLE || type->kind == SCHEMA_STATE || type->kind == SCHEMA_HOST || type->kind == SCHEMA_SCOPED) {
            if (type->binder != VM_SCHEMA_CLOSED ||
                !slice(type->argument_start, type->argument_count, in->argument_count)) {
                return SCHEMA_INVALID;
            }
            if (type->kind == SCHEMA_NOMINAL) {
                if (type->target >= in->record_count ||
                    type->argument_count != in->binders[in->records[type->target].binder])
                    return SCHEMA_INVALID;
            } else if (type->kind == SCHEMA_CALLABLE) {
                if (type->target > SCHEMA_ASYNC || !type->argument_count ||
                    type->argument_count > VM_SCHEMA_MAX_ARITY + 1) return SCHEMA_INVALID;
            } else if (type->kind == SCHEMA_SCOPED) {
                if (type->target > SCHEMA_RECEIVER || type->argument_count != (type->target == SCHEMA_SCOPE ? 0u : type->target == SCHEMA_TASK ? 2u : 1u)) return SCHEMA_INVALID;
            } else if (type->kind == SCHEMA_HOST) {
                if (type->target > SCHEMA_DIRECTORY_STAGE || type->argument_count != (type->target >= SCHEMA_HTTP_RESPONSE ? 0u : 2u)) return SCHEMA_INVALID;
            } else if (type->kind == SCHEMA_ENDPOINT || type->kind == SCHEMA_STATE) {
                if (type->target || type->argument_count != 1) return SCHEMA_INVALID;
            } else if (type->target > SCHEMA_SET ||
                       type->argument_count != (type->target == SCHEMA_MAP ? 2u : 1u)) {
                return SCHEMA_INVALID;
            }
            for (size_t j = 0; j < type->argument_count; j++) {
                uint32_t argument = in->arguments[type->argument_start + j];
                if (argument >= i) {
                    return SCHEMA_INVALID;
                }
                if (depths[argument] >= VM_SCHEMA_MAX_DEPTH) {
                    return SCHEMA_LIMIT;
                }
                if (depths[i] <= depths[argument]) {
                    depths[i] = depths[argument] + 1;
                }
                uint32_t scope = scopes[argument];
                if (scope != VM_SCHEMA_CLOSED) {
                    if (scopes[i] != VM_SCHEMA_CLOSED && scopes[i] != scope) {
                        return SCHEMA_INVALID;
                    }
                    scopes[i] = scope;
                }
            }
        } else {
            return SCHEMA_INVALID;
        }
    }
    for (size_t i = 0; i < in->record_count; i++) {
        const VMSchemaRecord *record = &in->records[i];
        for (size_t j = 0; j < record->field_count; j++) {
            const VMSchemaField *field = &in->fields[record->field_start + j];
            uint32_t scope = scopes[field->type];
            if (scope != VM_SCHEMA_CLOSED && scope != record->binder) {
                return SCHEMA_INVALID;
            }
            for (size_t k = 0; k < j; k++) {
                if (!strcmp(field->name, in->fields[record->field_start + k].name)) {
                    return SCHEMA_INVALID;
                }
            }
        }
    }
    return SCHEMA_OK;
}

/* Guard bases may point forward, unlike ordinary argument edges. Walk this
 * bounded handle graph in dependency order; nominal declaration fields are not
 * handle edges and remain free to describe recursive data. */
static VMSchemaStatus schema_graph_order(const VMSchemaInput *in, const uint32_t *bases,
                                         const VMSchemaOwner *owner, uint32_t root,
                                         SchemaWorkspace *workspace, size_t *count)
{
    uint8_t *states = workspace->resolution.states, *depths = workspace->resolution.depths;
    /* Each depth is initialized on entry, before a completed child can use it. */
    memset(states, 0, in->type_count);
    *count = 0;

    struct {
        uint32_t expression;
        size_t next;
    } stack[VM_SCHEMA_MAX_DEPTH];

    size_t first = root == UINT32_MAX ? 0 : root,
           end = root == UINT32_MAX ? in->type_count : (size_t)root + 1;
    for (size_t start = first; start < end; start++) {
        if (states[start]) {
            continue;
        }
        size_t depth = 1;
        stack[0].expression = (uint32_t)start;
        stack[0].next = 0;
        states[start] = 1;
        depths[start] = 1;
        while (depth) {
            uint32_t index = stack[depth - 1].expression;
            const VMSchemaType *type = &in->types[index];
            size_t children = type->kind == SCHEMA_GUARD ? 1 : type->argument_count;
            size_t next = stack[depth - 1].next;
            if (next == children) {
                states[index] = 2;
                workspace->resolution.order[(*count)++] = index;
                depth--;
                continue;
            }
            /* Construction uses checked input bases; resolution uses the retained
             * owner's validated index without rebuilding a declaration table. */
            uint32_t child = type->kind == SCHEMA_GUARD
                                 ? (owner ? owner->guard_by_declaration[type->target]->base
                                          : bases[type->target])
                                 : in->arguments[type->argument_start + next];
            if (child >= in->type_count || states[child] == 1) {
                return SCHEMA_INVALID;
            }
            if (states[child] == 2) {
                if (depths[child] >= VM_SCHEMA_MAX_DEPTH) {
                    return SCHEMA_LIMIT;
                }
                if (depths[index] <= depths[child]) {
                    depths[index] = depths[child] + 1;
                }
                stack[depth - 1].next++;
                continue;
            }
            if (depth == VM_SCHEMA_MAX_DEPTH) {
                return SCHEMA_LIMIT;
            }
            stack[depth].expression = child;
            stack[depth].next = 0;
            states[child] = 1;
            depths[child] = 1;
            depth++;
        }
    }
    return SCHEMA_OK;
}

/* Resolve the scalar identity of one field in a concrete record base without
 * allocating handles. Parameter substitution uses the record's closed args. */
static uint32_t guard_field_core(const VMSchemaInput *in, const VMSchemaGuards *guards,
    const VMSchemaType *base, uint32_t field)
{
    const VMSchemaRecord *record = &in->records[base->target];
    if (field >= record->field_count) return UINT32_MAX;
    uint32_t expression = in->fields[record->field_start + field].type;
    for (size_t depth = 0; depth < VM_SCHEMA_MAX_DEPTH; depth++) {
        const VMSchemaType *type = &in->types[expression];
        if (type->kind == SCHEMA_CORE) return type->target;
        if (type->kind == SCHEMA_PARAMETER && type->binder == record->binder && type->target < base->argument_count) {
            expression = in->arguments[base->argument_start + type->target]; continue;
        }
        if (type->kind != SCHEMA_GUARD) return UINT32_MAX;
        bool found = false;
        for (size_t i = 0; i < guards->guard_count; i++) {
            if (guards->guards[i].declaration == type->target && guards->guards[i].base < in->type_count) {
                expression = guards->guards[i].base; found = true; break;
            }
        }
        if (!found) return UINT32_MAX;
    }
    return UINT32_MAX;
}

static bool guard_literal_op(VMSchemaGuardOp op)
{
    return op <= GUARD_NE || op == GUARD_LEN_GE || op == GUARD_LEN_LE ||
        op == GUARD_NAT_LITERAL || op == GUARD_DEC_LITERAL || op == GUARD_DIV || op == GUARD_MOD;
}
static unsigned guard_node_children(VMSchemaGuardOp op)
{
    if (op == GUARD_NOT || op == GUARD_NEG || op == GUARD_DIV || op == GUARD_MOD) return 1;
    if (op == GUARD_AND || op == GUARD_OR || (op >= GUARD_ADD && op <= GUARD_MUL) ||
        (op >= GUARD_TERM_LT && op <= GUARD_TERM_NE)) return 2;
    return 0;
}
enum { GUARD_VALUE_BOOL, GUARD_VALUE_NAT, GUARD_VALUE_INT, GUARD_VALUE_RAT, GUARD_VALUE_DEC };

static VMSchemaStatus validate_guards(const VMSchemaInput *in, const VMSchemaVariants *variants,
                                      const VMSchemaGuards *table, size_t *limbs, SchemaWorkspace *workspace)
{
    *limbs = 0;
    if (table->guard_count > VM_SCHEMA_MAX_DECLARATIONS || table->node_count > VM_SCHEMA_MAX_GUARD_NODES)
        return SCHEMA_LIMIT;
    if ((table->guard_count && !table->guards) || (table->node_count && !table->nodes)) return SCHEMA_INVALID;
    bool declared[VM_SCHEMA_MAX_DECLARATIONS] = {false};
    uint32_t bases[VM_SCHEMA_MAX_DECLARATIONS];
    for (size_t i = 0; i < VM_SCHEMA_MAX_DECLARATIONS; i++) bases[i] = UINT32_MAX;
    size_t next = 0;
    for (size_t i = 0; i < table->guard_count; i++) {
        const VMSchemaGuard *guard = &table->guards[i];
        if (guard->declaration >= in->record_count || (i && table->guards[i - 1].declaration >= guard->declaration) ||
            guard->base >= in->type_count || guard->node_start != next || !guard->node_count ||
            !slice(guard->node_start, guard->node_count, table->node_count)) return SCHEMA_INVALID;
        if (guard->node_count > VM_SCHEMA_MAX_GUARD_RULE) return SCHEMA_LIMIT;
        const VMSchemaRecord *record = &in->records[guard->declaration];
        const VMSchemaType *base = &in->types[guard->base];
        if (record->opaque || record->field_start || record->field_count || in->binders[record->binder] ||
            workspace->validation.scopes[guard->base] != VM_SCHEMA_CLOSED ||
            (base->kind != SCHEMA_COLLECTION && base->kind != SCHEMA_NOMINAL &&
             !(base->kind == SCHEMA_CORE && (base->target == SCHEMA_NAT || base->target == SCHEMA_INT || base->target == SCHEMA_DEC || base->target == SCHEMA_STR))))
            return SCHEMA_INVALID;
        if (base->kind == SCHEMA_NOMINAL) {
            for (size_t j = 0; j < variants->enum_count; j++)
                if (variants->enums[j].declaration == base->target) return SCHEMA_INVALID;
        }
        bases[guard->declaration] = guard->base;
        for (size_t j = 0; j < variants->enum_count; j++)
            if (variants->enums[j].declaration == guard->declaration) return SCHEMA_INVALID;
        declared[guard->declaration] = true;
        uint8_t kinds[VM_SCHEMA_MAX_GUARD_RULE] = {0};
        for (size_t j = 0; j < guard->node_count; j++) {
            const VMSchemaGuardNode *node = &table->nodes[next + j];
            if (!node->literal || node->op < GUARD_LT || node->op > GUARD_DEC_LITERAL) return SCHEMA_INVALID;
            bool arithmetic = node->op >= GUARD_CANDIDATE;
            if (arithmetic && !(base->kind == SCHEMA_CORE && (base->target == SCHEMA_NAT || base->target == SCHEMA_INT || base->target == SCHEMA_DEC))) return SCHEMA_INVALID;
            unsigned children = guard_node_children(node->op);
            if ((children && node->left >= j) || (children == 2 && node->right >= j) || (children == 1 && node->right)) return SCHEMA_INVALID;
            if (node->op == GUARD_DEC_LITERAL) {
                if (node->left || node->right) return SCHEMA_INVALID;
                const char *dot = NULL;
                size_t count = 0;
                for (const char *p = node->literal; *p; p++) {
                    if (*p == '.') { if (dot) return SCHEMA_INVALID; dot = p; continue; }
                    if (*p < '0' || *p > '9') return SCHEMA_INVALID;
                    if (++count > VM_SCHEMA_MAX_GUARD_DIGITS) return SCHEMA_LIMIT;
                }
                if (!dot || dot == node->literal || !dot[1] ||
                    (node->literal[0] == '0' && dot != node->literal + 1)) return SCHEMA_INVALID;
                *limbs += (count + 8) / 9;
            } else if (guard_literal_op(node->op)) {
                bool length = node->op == GUARD_LEN_GE || node->op == GUARD_LEN_LE;
                if (!arithmetic && (length ? !(base->kind == SCHEMA_COLLECTION || (base->kind == SCHEMA_CORE && base->target == SCHEMA_STR)) :
                    !(base->kind == SCHEMA_CORE && (base->target == SCHEMA_NAT || base->target == SCHEMA_INT)))) return SCHEMA_INVALID;
                if ((length || arithmetic) && node->literal[0] == '-') return SCHEMA_INVALID;
                if (!children && (node->left || node->right)) return SCHEMA_INVALID;
                const char *digits = node->literal + (node->literal[0] == '-');
                size_t count = 0;
                while (digits[count] && count <= VM_SCHEMA_MAX_GUARD_DIGITS) {
                    if (digits[count] < '0' || digits[count] > '9') return SCHEMA_INVALID;
                    count++;
                }
                if (count > VM_SCHEMA_MAX_GUARD_DIGITS) return SCHEMA_LIMIT;
                if (!count || (digits[0] == '0' && (count != 1 || node->literal[0] == '-'))) return SCHEMA_INVALID;
                if ((node->op == GUARD_DIV || node->op == GUARD_MOD) && digits[0] == '0') return SCHEMA_INVALID;
                if (digits[0] != '0') *limbs += (count + 8) / 9;
            } else if (node->literal[0]) return SCHEMA_INVALID;
            if (node->op == GUARD_AND || node->op == GUARD_OR || node->op == GUARD_NOT) {
                if (kinds[node->left] != GUARD_VALUE_BOOL || (children == 2 && kinds[node->right] != GUARD_VALUE_BOOL)) return SCHEMA_INVALID;
            } else if (node->op == GUARD_NON_BLANK || node->op == GUARD_CONTROL_FREE) {
                if (node->left || node->right || base->kind != SCHEMA_CORE || base->target != SCHEMA_STR) return SCHEMA_INVALID;
            } else if (node->op == GUARD_FIELD_LT || node->op == GUARD_FIELD_LE) {
                if (base->kind != SCHEMA_NOMINAL) return SCHEMA_INVALID;
                uint32_t a = guard_field_core(in, table, base, node->left), b = guard_field_core(in, table, base, node->right);
                if (a != b || (a != SCHEMA_NAT && a != SCHEMA_INT && a != SCHEMA_DEC && a != SCHEMA_RAT)) return SCHEMA_INVALID;
            } else if (node->op == GUARD_CANDIDATE) {
                if (node->left || node->right) return SCHEMA_INVALID;
                kinds[j] = base->target == SCHEMA_DEC ? GUARD_VALUE_DEC : base->target == SCHEMA_NAT ? GUARD_VALUE_NAT : GUARD_VALUE_INT;
            } else if (node->op == GUARD_NAT_LITERAL) kinds[j] = GUARD_VALUE_NAT;
            else if (node->op == GUARD_DEC_LITERAL) kinds[j] = GUARD_VALUE_DEC;
            else if (node->op >= GUARD_NEG && node->op <= GUARD_MOD) {
                uint8_t a = kinds[node->left], b = children == 2 ? kinds[node->right] : GUARD_VALUE_NAT;
                if (a == GUARD_VALUE_BOOL || b == GUARD_VALUE_BOOL || (node->op == GUARD_MOD && a == GUARD_VALUE_RAT)) return SCHEMA_INVALID;
                if (a == GUARD_VALUE_DEC || b == GUARD_VALUE_DEC) {
                    if (node->op != GUARD_NEG && (a != GUARD_VALUE_DEC || b != GUARD_VALUE_DEC || node->op > GUARD_MUL)) return SCHEMA_INVALID;
                    kinds[j] = GUARD_VALUE_DEC;
                    continue;
                }
                kinds[j] = node->op == GUARD_DIV || a == GUARD_VALUE_RAT || b == GUARD_VALUE_RAT ? GUARD_VALUE_RAT :
                    node->op == GUARD_NEG || a == GUARD_VALUE_INT || b == GUARD_VALUE_INT ? GUARD_VALUE_INT : GUARD_VALUE_NAT;
            } else if (node->op >= GUARD_TERM_LT && node->op <= GUARD_TERM_NE) {
                if ((kinds[node->left] == GUARD_VALUE_DEC) != (kinds[node->right] == GUARD_VALUE_DEC)) return SCHEMA_INVALID;
                bool a = kinds[node->left] == GUARD_VALUE_BOOL, b = kinds[node->right] == GUARD_VALUE_BOOL;
                if ((a || b) && !(a && b && node->op >= GUARD_TERM_EQ)) return SCHEMA_INVALID;
            } else if (node->op == GUARD_BOOL && (node->left > 1 || node->right)) return SCHEMA_INVALID;
        }
        if (kinds[guard->node_count - 1] != GUARD_VALUE_BOOL) return SCHEMA_INVALID;
        bool reachable[VM_SCHEMA_MAX_GUARD_RULE] = {false};
        reachable[guard->node_count - 1] = true;
        for (size_t j = guard->node_count; j-- > 0;) {
            if (!reachable[j]) return SCHEMA_INVALID;
            const VMSchemaGuardNode *node = &table->nodes[next + j];
            unsigned children = guard_node_children(node->op);
            if (children) reachable[node->left] = true;
            if (children == 2) reachable[node->right] = true;
        }
        next += guard->node_count;
    }
    if (next != table->node_count) return SCHEMA_INVALID;
    for (size_t i = 0; i < in->type_count; i++) {
        const VMSchemaType *type = &in->types[i];
        if (type->kind == SCHEMA_GUARD && !declared[type->target]) return SCHEMA_INVALID;
        if (type->kind == SCHEMA_NOMINAL && declared[type->target]) return SCHEMA_INVALID;
    }
    size_t ordered = 0;
    return schema_graph_order(in, bases, NULL, UINT32_MAX, workspace, &ordered);
}

static VMSchemaStatus validate_functions(const VMSchemaInput *in,
    const VMSchemaFunctions *functions, const uint32_t *scopes)
{
    if (functions->function_count > VM_SCHEMA_MAX_FUNCTIONS ||
        functions->parameter_count > VM_SCHEMA_MAX_PARAMETERS) return SCHEMA_LIMIT;
    if ((functions->function_count && !functions->functions) ||
        (functions->parameter_count && !functions->parameters)) return SCHEMA_INVALID;
    for (size_t i = 0; i < functions->parameter_count; i++) {
        if (functions->parameters[i] >= in->type_count ||
            (in->types[functions->parameters[i]].kind==SCHEMA_CORE&&in->types[functions->parameters[i]].target==SCHEMA_VOID)) return SCHEMA_INVALID;
    }
    for (size_t i = 0; i < functions->function_count; i++) {
        const VMSchemaFunction *f = &functions->functions[i];
        if (f->function >= VM_SCHEMA_MAX_FUNCTIONS || f->binder >= in->binder_count ||
            f->effect < SCHEMA_IMPURE || f->effect > SCHEMA_ASYNC ||
            f->result >= in->type_count ||
            !slice(f->parameter_start, f->parameter_count, functions->parameter_count) ||
            (i && functions->functions[i - 1].function >= f->function)) return SCHEMA_INVALID;
        if (f->parameter_count > VM_SCHEMA_MAX_ARITY) return SCHEMA_LIMIT;
        for (size_t j = 0; j < in->record_count; j++) {
            if (in->records[j].binder == f->binder) return SCHEMA_INVALID;
        }
        for (size_t j = 0; j < i; j++) {
            if (functions->functions[j].binder == f->binder) return SCHEMA_INVALID;
        }
        uint32_t scope = scopes[f->result];
        if (scope != VM_SCHEMA_CLOSED && scope != f->binder) return SCHEMA_INVALID;
        for (size_t j = 0; j < f->parameter_count; j++) {
            scope = scopes[functions->parameters[f->parameter_start + j]];
            if (scope != VM_SCHEMA_CLOSED && scope != f->binder) return SCHEMA_INVALID;
        }
    }
    return SCHEMA_OK;
}

static VMSchemaStatus validate_variants(const VMSchemaInput *in, const VMSchemaVariants *table,
                                      const uint32_t *scopes, size_t *text_size)
{
    if (table->enum_count > VM_SCHEMA_MAX_DECLARATIONS ||
        table->variant_count > VM_SCHEMA_MAX_VARIANTS || table->payload_count > VM_SCHEMA_MAX_PAYLOADS)
        return SCHEMA_LIMIT;
    if ((table->enum_count && !table->enums) || (table->variant_count && !table->variants) ||
        (table->payload_count && !table->payloads)) return SCHEMA_INVALID;
    for (size_t i = 0; i < table->payload_count; i++) {
        if (table->payloads[i] >= in->type_count ||
            (in->types[table->payloads[i]].kind==SCHEMA_CORE&&in->types[table->payloads[i]].target==SCHEMA_VOID)) return SCHEMA_INVALID;
    }
    size_t next = 0;
    for (size_t i = 0; i < table->enum_count; i++) {
        const VMSchemaEnum *group = &table->enums[i];
        if (group->declaration >= in->record_count ||
            (i && table->enums[i - 1].declaration >= group->declaration) ||
            group->variant_start != next ||
            !slice(group->variant_start, group->variant_count, table->variant_count))
            return SCHEMA_INVALID;
        if (group->variant_count > VM_SCHEMA_MAX_ARITY) return SCHEMA_LIMIT;
        const VMSchemaRecord *declaration = &in->records[group->declaration];
        if (declaration->opaque || declaration->field_start || declaration->field_count) return SCHEMA_INVALID;
        for (size_t j = 0; j < group->variant_count; j++) {
            const VMSchemaVariant *variant = &table->variants[next + j];
            VMSchemaStatus status = name_size(variant->name, false, text_size);
            if (status != SCHEMA_OK) return status;
            if (!slice(variant->payload_start, variant->payload_count, table->payload_count))
                return SCHEMA_INVALID;
            if (variant->payload_count > VM_SCHEMA_MAX_ARITY) return SCHEMA_LIMIT;
            for (size_t k = 0; k < j; k++) {
                if (!strcmp(variant->name, table->variants[next + k].name)) return SCHEMA_INVALID;
            }
            for (size_t k = 0; k < variant->payload_count; k++) {
                uint32_t scope = scopes[table->payloads[variant->payload_start + k]];
                if (scope != VM_SCHEMA_CLOSED && scope != declaration->binder) return SCHEMA_INVALID;
            }
        }
        next += group->variant_count;
    }
    return next == table->variant_count ? SCHEMA_OK : SCHEMA_INVALID;
}

static bool area(Layout *layout, size_t count, size_t item, size_t alignment, size_t *offset)
{
    size_t padding = (alignment - layout->size % alignment) % alignment;
    if (padding > SIZE_MAX - layout->size) {
        return false;
    }
    size_t start = layout->size + padding;
    if (count > (SIZE_MAX - start) / item) {
        return false;
    }
    *offset = start;
    layout->size = start + count * item;
    return true;
}

static char *copy_name(char **cursor, const char *name)
{
    size_t size = strlen(name) + 1;
    char *result = *cursor;
    memcpy(result, name, size);
    *cursor += size;
    return result;
}

VMSchemaOwner *vm_schema_owner_create(VMSchemaBudget *budget, const VMSchemaInput *input,
                                      VMSchemaStatus *status)
{
    return vm_schema_owner_create_with_functions(budget, input, NULL, status);
}

VMSchemaOwner *vm_schema_owner_create_with_functions(VMSchemaBudget *budget,
    const VMSchemaInput *input, const VMSchemaFunctions *functions, VMSchemaStatus *status)
{
    return vm_schema_owner_create_full(budget, input, functions, NULL, status);
}

VMSchemaOwner *vm_schema_owner_create_full(VMSchemaBudget *budget, const VMSchemaInput *input,
    const VMSchemaFunctions *functions, const VMSchemaVariants *variants, VMSchemaStatus *status)
{
    return vm_schema_owner_create_guarded(budget, input, functions, variants, NULL, status);
}

VMSchemaOwner *vm_schema_owner_create_guarded(VMSchemaBudget *budget, const VMSchemaInput *input,
    const VMSchemaFunctions *functions, const VMSchemaVariants *variants,
    const VMSchemaGuards *guards, VMSchemaStatus *status)
{
    if (!status) {
        return NULL;
    }
    *status = SCHEMA_INVALID;
    if (!budget) {
        return NULL;
    }
    if (budget->closed) {
        *status = SCHEMA_CLOSED;
        return NULL;
    }
    size_t text_size;
    *status = validate(input, &text_size, &budget->workspace);
    if (*status != SCHEMA_OK) {
        return NULL;
    }
    VMSchemaFunctions empty = {0};
    if (!functions) functions = &empty;
    *status = validate_functions(input, functions, budget->workspace.validation.scopes);
    if (*status != SCHEMA_OK) return NULL;
    VMSchemaVariants empty_variants = {0};
    if (!variants) variants = &empty_variants;
    *status = validate_variants(input, variants, budget->workspace.validation.scopes, &text_size);
    if (*status != SCHEMA_OK) return NULL;
    VMSchemaGuards empty_guards = {0};
    if (!guards) guards = &empty_guards;
    size_t guard_limbs = 0;
    *status = validate_guards(input, variants, guards, &guard_limbs, &budget->workspace);
    if (*status != SCHEMA_OK) return NULL;
    Layout layout = {.size = sizeof(VMSchemaOwner)};
    if (!area(&layout, input->record_count, sizeof(VMSchemaRecord), alignof(VMSchemaRecord),
              &layout.records) ||
        !area(&layout, input->type_count, sizeof(VMSchemaType), alignof(VMSchemaType),
              &layout.types) ||
        !area(&layout, input->type_count, sizeof(VMSchemaHandle *), alignof(VMSchemaHandle *),
              &layout.root_handles) ||
        !area(&layout, (input->type_count + 63) / 64, sizeof(uint64_t), alignof(uint64_t),
              &layout.closed_types) ||
        !area(&layout, input->argument_count, sizeof(uint32_t), alignof(uint32_t),
              &layout.arguments) ||
        !area(&layout, input->field_count, sizeof(VMSchemaField), alignof(VMSchemaField),
              &layout.fields) ||
        !area(&layout, input->binder_count, sizeof(uint32_t), alignof(uint32_t), &layout.binders) ||
        !area(&layout, functions->function_count, sizeof(VMSchemaFunction),
              alignof(VMSchemaFunction), &layout.functions) ||
        !area(&layout, functions->function_count, sizeof(VMSchemaCall *),
              alignof(VMSchemaCall *), &layout.calls) ||
        !area(&layout, functions->parameter_count, sizeof(uint32_t), alignof(uint32_t),
              &layout.parameters) ||
        !area(&layout, variants->enum_count, sizeof(VMSchemaEnum), alignof(VMSchemaEnum), &layout.enums) ||
        !area(&layout, variants->variant_count, sizeof(VMSchemaVariant), alignof(VMSchemaVariant), &layout.variants) ||
        !area(&layout, variants->payload_count, sizeof(uint32_t), alignof(uint32_t), &layout.payloads) ||
        !area(&layout, guards->guard_count, sizeof(VMSchemaGuard), alignof(VMSchemaGuard), &layout.guards) ||
        !area(&layout, guards->node_count, sizeof(GuardNode), alignof(GuardNode), &layout.guard_nodes) ||
        !area(&layout, guards->guard_count ? input->record_count : 0, sizeof(VMSchemaGuard *),
              alignof(VMSchemaGuard *), &layout.guard_index) ||
        !area(&layout, input->record_count, sizeof(VMSchemaHandle *),
              alignof(VMSchemaHandle *), &layout.nominal_handles) ||
        !area(&layout, guard_limbs, sizeof(uint32_t), alignof(uint32_t), &layout.guard_limbs) ||
        !area(&layout, text_size, 1, 1, &layout.text) || budget->refs == SIZE_MAX ||
        !budget_fits(budget, layout.size)) {
        *status = SCHEMA_LIMIT;
        return NULL;
    }
    VMSchemaOwner *owner = malloc(layout.size);
    if (!owner) {
        *status = SCHEMA_NO_MEMORY;
        return NULL;
    }
    uint8_t *bytes = (uint8_t *)owner;
    *owner = (VMSchemaOwner){.refs = 1, .charge = layout.size, .budget = budget, .tables = *input};
    owner->root_handles = (VMSchemaHandle **)(bytes + layout.root_handles);
    owner->closed_types = (uint64_t *)(bytes + layout.closed_types);
    if (input->type_count) {
        memset(owner->root_handles, 0, input->type_count * sizeof(VMSchemaHandle *));
        memset(owner->closed_types, 0, ((input->type_count + 63) / 64) * sizeof(uint64_t));
    }
    /* Ordinary argument edges precede their parent. Guard validation already
     * proves closed bases, including forward edges; declaration fields are not
     * handle dependencies. Keep this immutable fact separate from generic arity. */
    for (size_t i = 0; i < input->type_count; i++) {
        const VMSchemaType *type = &input->types[i];
        bool closed = type->kind != SCHEMA_PARAMETER;
        if (type->kind != SCHEMA_GUARD) {
            for (size_t j = 0; j < type->argument_count; j++) {
                uint32_t child = input->arguments[type->argument_start + j];
                closed = closed && (owner->closed_types[child / 64] & (UINT64_C(1) << (child % 64)));
            }
        }
        if (closed) owner->closed_types[i / 64] |= UINT64_C(1) << (i % 64);
    }
    owner->calls = (VMSchemaCall **)(bytes + layout.calls);
    if (functions->function_count)
        memset(owner->calls, 0, functions->function_count * sizeof(VMSchemaCall *));
    owner->nominal_handles = (VMSchemaHandle **)(bytes + layout.nominal_handles);
    if (input->record_count)
        memset(owner->nominal_handles, 0, input->record_count * sizeof(VMSchemaHandle *));
    VMSchemaRecord *records = (VMSchemaRecord *)(bytes + layout.records);
    VMSchemaField *fields = (VMSchemaField *)(bytes + layout.fields);
    owner->tables.records = records;
    owner->tables.fields = fields;
    owner->tables.types = (VMSchemaType *)(bytes + layout.types);
    owner->tables.arguments = (uint32_t *)(bytes + layout.arguments);
    owner->tables.binders = (uint32_t *)(bytes + layout.binders);
    owner->functions = (VMSchemaFunctions){
        (VMSchemaFunction *)(bytes + layout.functions), functions->function_count,
        (uint32_t *)(bytes + layout.parameters), functions->parameter_count};
    owner->variants = (VMSchemaVariants){
        (VMSchemaEnum *)(bytes + layout.enums), variants->enum_count,
        (VMSchemaVariant *)(bytes + layout.variants), variants->variant_count,
        (uint32_t *)(bytes + layout.payloads), variants->payload_count};
    if (variants->enum_count)
        memcpy(bytes + layout.enums, variants->enums, variants->enum_count * sizeof(VMSchemaEnum));
    if (variants->payload_count)
        memcpy(bytes + layout.payloads, variants->payloads, variants->payload_count * sizeof(uint32_t));
    if (functions->function_count) {
        memcpy(bytes + layout.functions, functions->functions,
               functions->function_count * sizeof(VMSchemaFunction));
    }
    if (functions->parameter_count) {
        memcpy(bytes + layout.parameters, functions->parameters,
               functions->parameter_count * sizeof(uint32_t));
    }
    if (input->type_count) {
        memcpy(bytes + layout.types, input->types, input->type_count * sizeof(VMSchemaType));
    }
    if (input->argument_count) {
        memcpy(bytes + layout.arguments, input->arguments,
               input->argument_count * sizeof(uint32_t));
    }
    if (input->binder_count) {
        memcpy(bytes + layout.binders, input->binders, input->binder_count * sizeof(uint32_t));
    }
    char *text = (char *)(bytes + layout.text);
    VMSchemaVariant *copied_variants = (VMSchemaVariant *)(bytes + layout.variants);
    for (size_t i = 0; i < variants->variant_count; i++) {
        copied_variants[i] = variants->variants[i];
        copied_variants[i].name = copy_name(&text, variants->variants[i].name);
    }
    for (size_t i = 0; i < input->record_count; i++) {
        records[i] = input->records[i];
        records[i].package_name = copy_name(&text, input->records[i].package_name);
        records[i].package_version = copy_name(&text, input->records[i].package_version);
        records[i].module = copy_name(&text, input->records[i].module);
        records[i].name = copy_name(&text, input->records[i].name);
    }
    for (size_t i = 0; i < input->field_count; i++) {
        fields[i] = input->fields[i];
        fields[i].name = copy_name(&text, input->fields[i].name);
    }
    owner->guards = (VMSchemaGuard *)(bytes + layout.guards);
    owner->guard_count = guards->guard_count;
    owner->guard_nodes = (GuardNode *)(bytes + layout.guard_nodes);
    owner->guard_by_declaration = guards->guard_count ? (const VMSchemaGuard **)(bytes + layout.guard_index) : NULL;
    if (guards->guard_count) {
        memset(owner->guard_by_declaration, 0, input->record_count * sizeof(VMSchemaGuard *));
        for (size_t i = 0; i < guards->guard_count; i++)
            owner->guard_by_declaration[guards->guards[i].declaration] = &owner->guards[i];
    }
    if (guards->guard_count) memcpy(bytes + layout.guards, guards->guards, guards->guard_count * sizeof(VMSchemaGuard));
    for (size_t i = 0; i < guards->guard_count; i++) {
        const VMSchemaGuard *guard = &guards->guards[i];
        for (size_t j = 0; j < guard->node_count; j++) if (guards->nodes[guard->node_start + j].op >= GUARD_CANDIDATE)
            owner->arithmetic_guards[guard->declaration / 64] |= UINT64_C(1) << (guard->declaration % 64);
    }
    GuardNode *nodes = (GuardNode *)(bytes + layout.guard_nodes);
    uint32_t *limbs = (uint32_t *)(bytes + layout.guard_limbs);
    for (size_t i = 0; i < guards->node_count; i++) {
        const VMSchemaGuardNode *node = &guards->nodes[i];
        nodes[i] = (GuardNode){.op = node->op, .left = node->left, .right = node->right};
        if (guard_literal_op(node->op)) {
            bool negative = node->literal[0] == '-';
            const char *digits = node->literal + negative;
            char decimal_digits[VM_SCHEMA_MAX_GUARD_DIGITS + 1];
            if (node->op == GUARD_DEC_LITERAL) {
                size_t n = 0;
                const char *dot = strchr(digits, '.');
                nodes[i].exponent = -(int)strlen(dot + 1);
                for (const char *p = digits; *p; p++) if (*p != '.') decimal_digits[n++] = *p;
                decimal_digits[n] = 0; digits = decimal_digits;
            }
            PnBigInt number;
            if (!pn_big_from_digits(&number, digits, strlen(digits), negative ? -1 : 1)) {
                free(owner); *status = SCHEMA_NO_MEMORY; return NULL;
            }
            nodes[i].number = number; nodes[i].number.limbs = limbs;
            if (number.len) memcpy(limbs, number.limbs, number.len * sizeof(uint32_t));
            limbs += number.len; pn_big_free(&number);
        }
    }
    budget->used += layout.size;
    budget->refs++;
    return owner;
}

const VMSchemaGuard *vm_schema_guard(const VMSchemaOwner *owner, uint32_t declaration)
{
    return owner && owner->guard_by_declaration && declaration < owner->tables.record_count
        ? owner->guard_by_declaration[declaration] : NULL;
}

bool vm_schema_owner_retain(VMSchemaOwner *owner)
{
    if (!owner || owner->refs == SIZE_MAX) {
        return false;
    }
    owner->refs++;
    return true;
}

void vm_schema_owner_release(VMSchemaOwner *owner)
{
    if (!owner || --owner->refs) {
        return;
    }
    VMSchemaBudget *budget = owner->budget;
    budget->used -= owner->charge;
    free(owner);
    vm_schema_budget_release(budget);
}

size_t vm_schema_owner_charge(const VMSchemaOwner *owner)
{
    return owner ? owner->charge : 0;
}

const VMSchemaRecord *vm_schema_record(const VMSchemaOwner *owner, size_t index)
{
    return owner && index < owner->tables.record_count ? &owner->tables.records[index] : NULL;
}

const VMSchemaType *vm_schema_type(const VMSchemaOwner *owner, size_t index)
{
    return owner && index < owner->tables.type_count ? &owner->tables.types[index] : NULL;
}

const VMSchemaField *vm_schema_field(const VMSchemaOwner *owner, size_t index)
{
    return owner && index < owner->tables.field_count ? &owner->tables.fields[index] : NULL;
}

const VMSchemaFunction *vm_schema_function(const VMSchemaOwner *owner, size_t index)
{
    return owner && index < owner->functions.function_count ?
        &owner->functions.functions[index] : NULL;
}

const VMSchemaEnum *vm_schema_enum(const VMSchemaOwner *owner, uint32_t declaration)
{
    if (!owner) return NULL;
    size_t low = 0, high = owner->variants.enum_count;
    while (low < high) {
        size_t middle = low + (high - low) / 2;
        if (owner->variants.enums[middle].declaration < declaration) low = middle + 1;
        else high = middle;
    }
    return low < owner->variants.enum_count && owner->variants.enums[low].declaration == declaration ?
        &owner->variants.enums[low] : NULL;
}

const VMSchemaVariant *vm_schema_variant(const VMSchemaOwner *owner, size_t index)
{
    return owner && index < owner->variants.variant_count ? &owner->variants.variants[index] : NULL;
}

bool vm_schema_payload(const VMSchemaOwner *owner, size_t index, uint32_t *type)
{
    if (!owner || !type || index >= owner->variants.payload_count) return false;
    *type = owner->variants.payloads[index];
    return true;
}

bool vm_schema_binder(const VMSchemaOwner *owner, size_t index, uint32_t *arity)
{
    if (!owner || !arity || index >= owner->tables.binder_count) return false;
    *arity = owner->tables.binders[index];
    return true;
}

bool vm_schema_parameter(const VMSchemaOwner *owner, size_t index, uint32_t *type)
{
    if (!owner || !type || index >= owner->functions.parameter_count) return false;
    *type = owner->functions.parameters[index];
    return true;
}

bool vm_schema_argument(const VMSchemaOwner *owner, size_t index, uint32_t *type)
{
    if (!owner || !type || index >= owner->tables.argument_count) {
        return false;
    }
    *type = owner->tables.arguments[index];
    return true;
}

struct VMSchemaHandle {
    size_t refs, charge, count, depth;
    VMSchemaOwner *owner;
    VMSchemaTypeKind kind;
    uint32_t target;
    union {
        VMSchemaHandle **weak_slot;
        struct VMSchemaHandle *release_next;
    };
    union {
        /* Guards retain their base so closed-budget checks allocate nothing. */
        struct VMSchemaHandle *guard_base;
        /* Nominal handles borrow from their immutable owner. NULL means record. */
        const VMSchemaEnum *enum_group;
    };
    struct VMSchemaHandle *arguments[];
};

struct VMSchemaCall {
    size_t refs, charge, generic_count;
    VMSchemaOwner *owner;
    const VMSchemaFunction *function;
    /* Generic arguments, ordinary parameter types, then the result type. */
    VMSchemaHandle *types[];
};

VMSchemaStatus vm_schema_variant_payload(VMSchemaHandle *type, size_t variant,
                                       size_t payload, VMSchemaHandle **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!type || type->kind != SCHEMA_NOMINAL) return SCHEMA_INVALID;
    VMSchemaOwner *owner = type->owner;
    const VMSchemaEnum *group = type->enum_group;
    if (!group || variant >= group->variant_count) return SCHEMA_INVALID;
    const VMSchemaVariant *choice = &owner->variants.variants[group->variant_start + variant];
    if (payload >= choice->payload_count) return SCHEMA_INVALID;
    uint32_t expression = owner->variants.payloads[choice->payload_start + payload];
    uint32_t binder = owner->tables.records[type->target].binder;
    return vm_schema_resolve(owner, expression, binder, type->arguments, type->count, out);
}

VMSchemaStatus vm_schema_record_field(VMSchemaHandle *type, size_t field,
                                    VMSchemaHandle **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!type || type->kind != SCHEMA_NOMINAL) return SCHEMA_INVALID;
    VMSchemaOwner *owner = type->owner;
    if (type->enum_group) return SCHEMA_INVALID;
    const VMSchemaRecord *record = &owner->tables.records[type->target];
    if (field >= record->field_count) return SCHEMA_INVALID;
    uint32_t expression = owner->tables.fields[record->field_start + field].type;
    return vm_schema_resolve(owner, expression, record->binder, type->arguments, type->count, out);
}

bool vm_schema_scalar_accepts(const VMSchemaHandle *type, const Value *value)
{
    if (!type || !value || type->kind != SCHEMA_CORE) return false;
    switch (type->target) {
    case SCHEMA_NAT: return value->kind == V_NAT;
    case SCHEMA_INT: return value->kind == V_INT || value->kind == V_NAT;
    case SCHEMA_DEC: return value->kind == V_DEC;
    case SCHEMA_RAT: return value->kind == V_RAT;
    case SCHEMA_BOOL: return value->kind == V_BOOL;
    case SCHEMA_STR: return value->kind == V_STR;
    case SCHEMA_BYTES: return value->kind == V_BYTES;
    case SCHEMA_PATH: return value->kind == V_PATH;
    case SCHEMA_UNIT: return value->kind == V_UNIT;
    case SCHEMA_DURATION: return value->kind == V_DURATION;
    case SCHEMA_INSTANT: return value->kind == V_INSTANT;
    case SCHEMA_RANGE: return value->kind == V_RANGE;
    case SCHEMA_VOID: return value->kind == V_VOID;
    default: return false;
    }
}

static VMSchemaStatus handle_equal_work(const VMSchemaHandle *left, const VMSchemaHandle *right,
                                         bool *equal, size_t *work, size_t limit);

static bool guard_charge(size_t amount, size_t *work)
{
    if (*work > VM_SCHEMA_MAX_VALUE_WORK || amount > VM_SCHEMA_MAX_VALUE_WORK - *work) return false;
    *work += amount; return true;
}

static bool guard_text(const Value *value, bool *non_blank, bool *control_free, size_t *work)
{
    if (!guard_charge(value->as.bytes.length, work)) return false;
    *non_blank = false; *control_free = true;
    /* Values carry valid UTF-8. Match Unicode 17 White_Space and C0/C1 exactly,
     * as core.panack does, while charging each scanned byte once. */
    for (size_t i = 0; i < value->as.bytes.length;) {
        const uint8_t *bytes = value->as.bytes.data + i;
        size_t width = bytes[0] < 128 ? 1 : bytes[0] < 224 ? 2 : bytes[0] < 240 ? 3 : 4;
        uint32_t scalar = width == 1 ? bytes[0] : bytes[0] & (width == 2 ? 31u : width == 3 ? 15u : 7u);
        for (size_t j = 1; j < width; j++) scalar = scalar * 64 + (bytes[j] & 63u);
        bool white = (scalar >= 9 && scalar <= 13) || scalar == 32 || scalar == 133 || scalar == 160 ||
            scalar == 5760 || (scalar >= 8192 && scalar <= 8202) || scalar == 8232 || scalar == 8233 ||
            scalar == 8239 || scalar == 8287 || scalar == 12288;
        *non_blank = *non_blank || !white;
        *control_free = *control_free && scalar >= 32 && (scalar < 127 || scalar > 159);
        i += width;
    }
    return true;
}

static VMSchemaStatus guard_field_compare(const VMSchemaHandle *type, const Value *left,
    const Value *right, size_t *work, int *order)
{
    if (!left || !right) return SCHEMA_INVALID;
    if ((left->kind == V_NAT || left->kind == V_INT) && (right->kind == V_NAT || right->kind == V_INT)) {
        if (!guard_charge(left->as.integer.len, work) || !guard_charge(right->as.integer.len, work)) return SCHEMA_LIMIT;
        *order = pn_big_compare(&left->as.integer, &right->as.integer); return SCHEMA_OK;
    }
    if (left->kind == V_DEC && right->kind == V_DEC) {
        size_t a = left->as.decimal.coefficient.len, b = right->as.decimal.coefficient.len;
        size_t remaining = VM_SCHEMA_MAX_VALUE_WORK - *work;
        if (remaining < 18 || a > (remaining - 18) / 9 || b > (remaining - 18) / 9 - a) return SCHEMA_LIMIT;
        *work += (a + b) * 9 + 18;
        *order = decimal_compare(&left->as.decimal, &right->as.decimal); return SCHEMA_OK;
    }
    if (left->kind == V_RAT && right->kind == V_RAT) {
        /* Phase boundary: all base checks and nominal handle comparisons have
         * finished. No schema operation may reuse this union until both exact
         * cross-products have been compared. The bigint helper precharges all
         * multiplication, clearing, carry and comparison work before writing. */
        SchemaWorkspace *workspace = &type->owner->budget->workspace;
        return pn_big_compare_products(&left->as.rational.numerator, &right->as.rational.denominator,
            &right->as.rational.numerator, &left->as.rational.denominator,
            workspace->products[0], workspace->products[1], VM_SCHEMA_GUARD_PRODUCT_LIMBS,
            work, VM_SCHEMA_MAX_VALUE_WORK, order) ? SCHEMA_OK : SCHEMA_LIMIT;
    }
    return SCHEMA_INVALID;
}

typedef struct { uint8_t kind; bool boolean; PnBigInt numerator, denominator; int exponent; } GuardNumber;
typedef struct { SchemaWorkspace *workspace; size_t used; size_t *work; } GuardArithmetic;

static VMSchemaStatus guard_arithmetic_binary(GuardArithmetic *context, unsigned op,
    const PnBigInt *a, const PnBigInt *b, PnBigInt *out)
{
    size_t capacity;
    if (op == PN_FIXED_MUL) {
        if (!a->sign || !b->sign) capacity = 0;
        else {
            if (b->len > VM_SCHEMA_GUARD_ARITHMETIC_LIMBS || a->len > VM_SCHEMA_GUARD_ARITHMETIC_LIMBS - b->len) return SCHEMA_LIMIT;
            capacity = a->len + b->len;
        }
    } else {
        capacity = op == PN_FIXED_MOD ? b->len : a->len > b->len ? a->len : b->len;
        if (capacity >= VM_SCHEMA_GUARD_ARITHMETIC_LIMBS) return SCHEMA_LIMIT;
        capacity++;
    }
    if (capacity > 8192 - context->used) return SCHEMA_LIMIT;
    uint32_t *storage = context->workspace->arithmetic.arena + context->used;
    if (!pn_big_fixed_binary(op, a, b, out, storage, capacity,
        context->workspace->arithmetic.scratch + 2048, 8192 - 2048, context->work, VM_SCHEMA_MAX_VALUE_WORK)) return SCHEMA_LIMIT;
    context->used += capacity; return SCHEMA_OK;
}

/* Base-1e9 alignment uses separate scratch operands; all bounds and work are
 * checked before writing. No schema operations may reuse the workspace here. */
static VMSchemaStatus guard_decimal_align(GuardArithmetic *context, const PnBigInt *number,
    int64_t power, uint32_t *storage, PnBigInt *out)
{
    *out = *number;
    if (!number->sign || !power) return SCHEMA_OK;
    if (power < 0 || power / 9 >= VM_SCHEMA_GUARD_ARITHMETIC_LIMBS ||
        number->len > VM_SCHEMA_GUARD_ARITHMETIC_LIMBS) return SCHEMA_LIMIT;
    size_t zeros = (size_t)(power / 9), capacity = number->len + zeros + 1;
    if (capacity > VM_SCHEMA_GUARD_ARITHMETIC_LIMBS ||
        !guard_charge(capacity, context->work) || !guard_charge(number->len, context->work) ||
        !guard_charge((size_t)(power % 9), context->work)) return SCHEMA_LIMIT;
    uint32_t factor = 1;
    for (int64_t i = 0; i < power % 9; i++) factor *= 10;
    memset(storage, 0, capacity * sizeof(uint32_t));
    uint64_t carry = 0;
    for (size_t i = 0; i < number->len; i++) {
        uint64_t product = (uint64_t)number->limbs[i] * factor + carry;
        storage[zeros + i] = (uint32_t)(product % UINT32_C(1000000000));
        carry = product / UINT32_C(1000000000);
    }
    storage[zeros + number->len] = (uint32_t)carry;
    *out = (PnBigInt){number->sign, capacity - (carry == 0), storage};
    return SCHEMA_OK;
}

static VMSchemaStatus guard_arithmetic_node(GuardArithmetic *context, const GuardNode *node,
    const Value *candidate, const GuardNumber *a, const GuardNumber *b, GuardNumber *out)
{
    static uint32_t one_limb = 1;
    PnBigInt one = {1, 1, &one_limb};
    *out = (GuardNumber){.denominator = one};
    if (node->op <= GUARD_NE) {
        if (!guard_charge(candidate->as.integer.len, context->work) || !guard_charge(node->number.len, context->work)) return SCHEMA_LIMIT;
        int order = pn_big_compare(&candidate->as.integer, &node->number);
        out->boolean = node->op == GUARD_LT ? order < 0 : node->op == GUARD_LE ? order <= 0 :
            node->op == GUARD_GT ? order > 0 : node->op == GUARD_GE ? order >= 0 : node->op == GUARD_EQ ? order == 0 : order != 0;
        return SCHEMA_OK;
    }
    if (node->op == GUARD_BOOL) { out->boolean = node->left != 0; return SCHEMA_OK; }
    if (node->op == GUARD_NOT || node->op == GUARD_AND || node->op == GUARD_OR) {
        out->boolean = node->op == GUARD_NOT ? !a->boolean : node->op == GUARD_AND ? a->boolean && b->boolean : a->boolean || b->boolean;
        return SCHEMA_OK;
    }
    if (node->op == GUARD_DEC_LITERAL || (node->op == GUARD_CANDIDATE && candidate->kind == V_DEC)) {
        out->kind = GUARD_VALUE_DEC;
        out->numerator = node->op == GUARD_DEC_LITERAL ? node->number : candidate->as.decimal.coefficient;
        out->exponent = node->op == GUARD_DEC_LITERAL ? node->exponent : candidate->as.decimal.exponent;
        return SCHEMA_OK;
    }
    if (node->op == GUARD_CANDIDATE || node->op == GUARD_NAT_LITERAL) {
        out->kind = node->op == GUARD_NAT_LITERAL || candidate->kind == V_NAT ? GUARD_VALUE_NAT : GUARD_VALUE_INT;
        out->numerator = node->op == GUARD_NAT_LITERAL ? node->number : candidate->as.integer; return SCHEMA_OK;
    }
    if (node->op == GUARD_NEG) {
        *out = *a; out->kind = a->kind == GUARD_VALUE_DEC ? GUARD_VALUE_DEC : a->kind == GUARD_VALUE_RAT ? GUARD_VALUE_RAT : GUARD_VALUE_INT;
        out->numerator.sign = -out->numerator.sign; return SCHEMA_OK;
    }
    if (node->op >= GUARD_TERM_LT && node->op <= GUARD_TERM_NE) {
        int order = 0;
        if (a->kind == GUARD_VALUE_BOOL) order = (a->boolean > b->boolean) - (a->boolean < b->boolean);
        else if (a->kind == GUARD_VALUE_DEC) {
            size_t remaining = VM_SCHEMA_MAX_VALUE_WORK - *context->work;
            if (remaining < 18 || a->numerator.len > (remaining - 18) / 9 ||
                b->numerator.len > (remaining - 18) / 9 - a->numerator.len) return SCHEMA_LIMIT;
            *context->work += (a->numerator.len + b->numerator.len) * 9 + 18;
            Decimal left = {.coefficient = a->numerator, .exponent = a->exponent};
            Decimal right = {.coefficient = b->numerator, .exponent = b->exponent};
            order = decimal_compare(&left, &right);
        } else if (node->op >= GUARD_TERM_EQ && a->kind != GUARD_VALUE_RAT && b->kind != GUARD_VALUE_RAT && a->kind != b->kind) {
            order = 1; /* Ordinary integer equality preserves dynamic Nat/Int tags. */
        } else if (a->kind != GUARD_VALUE_RAT && b->kind != GUARD_VALUE_RAT) {
            if (!guard_charge(a->numerator.len, context->work) || !guard_charge(b->numerator.len, context->work)) return SCHEMA_LIMIT;
            order = pn_big_compare(&a->numerator, &b->numerator);
        } else if (!pn_big_compare_products(&a->numerator, &b->denominator, &b->numerator, &a->denominator,
            context->workspace->arithmetic.scratch, context->workspace->arithmetic.scratch + 4096,
            4096, context->work, VM_SCHEMA_MAX_VALUE_WORK, &order)) return SCHEMA_LIMIT;
        out->boolean = node->op == GUARD_TERM_LT ? order < 0 : node->op == GUARD_TERM_LE ? order <= 0 :
            node->op == GUARD_TERM_GT ? order > 0 : node->op == GUARD_TERM_GE ? order >= 0 :
            node->op == GUARD_TERM_EQ ? order == 0 : order != 0;
        return SCHEMA_OK;
    }
    if (node->op == GUARD_DIV) {
        *out = *a; out->kind = GUARD_VALUE_RAT;
        return guard_arithmetic_binary(context, PN_FIXED_MUL, &a->denominator, &node->number, &out->denominator);
    }
    if (node->op == GUARD_MOD) {
        out->kind = a->kind;
        return guard_arithmetic_binary(context, PN_FIXED_MOD, &a->numerator, &node->number, &out->numerator);
    }
    if (a->kind == GUARD_VALUE_DEC) {
        out->kind = GUARD_VALUE_DEC;
        if (node->op == GUARD_MUL) {
            int64_t exponent = (int64_t)a->exponent + b->exponent;
            if (exponent < INT_MIN || exponent > INT_MAX) return SCHEMA_LIMIT;
            out->exponent = (int)exponent;
            return guard_arithmetic_binary(context, PN_FIXED_MUL, &a->numerator, &b->numerator, &out->numerator);
        }
        out->exponent = a->exponent < b->exponent ? a->exponent : b->exponent;
        PnBigInt left, right;
        VMSchemaStatus status = guard_decimal_align(context, &a->numerator,
            (int64_t)a->exponent - out->exponent, context->workspace->arithmetic.scratch, &left);
        if (status != SCHEMA_OK) return status;
        status = guard_decimal_align(context, &b->numerator,
            (int64_t)b->exponent - out->exponent, context->workspace->arithmetic.scratch + 512, &right);
        if (status != SCHEMA_OK) return status;
        return guard_arithmetic_binary(context, node->op == GUARD_ADD ? PN_FIXED_ADD : PN_FIXED_SUB, &left, &right, &out->numerator);
    }
    out->kind = a->kind == GUARD_VALUE_RAT || b->kind == GUARD_VALUE_RAT ? GUARD_VALUE_RAT :
        a->kind == GUARD_VALUE_INT || b->kind == GUARD_VALUE_INT ? GUARD_VALUE_INT : GUARD_VALUE_NAT;
    unsigned op = node->op == GUARD_ADD ? PN_FIXED_ADD : node->op == GUARD_SUB ? PN_FIXED_SUB : PN_FIXED_MUL;
    VMSchemaStatus status;
    if (out->kind != GUARD_VALUE_RAT) {
        status = guard_arithmetic_binary(context, op, &a->numerator, &b->numerator, &out->numerator);
        if (status == SCHEMA_OK && out->kind == GUARD_VALUE_NAT && out->numerator.sign < 0) return SCHEMA_INVALID;
        return status;
    }
    if (op == PN_FIXED_MUL) status = guard_arithmetic_binary(context, op, &a->numerator, &b->numerator, &out->numerator);
    else {
        PnBigInt left, right;
        uint32_t *scratch = context->workspace->arithmetic.scratch;
        if (!pn_big_fixed_binary(PN_FIXED_MUL, &a->numerator, &b->denominator, &left,
            scratch, 512, scratch + 2048, 6144, context->work, VM_SCHEMA_MAX_VALUE_WORK) ||
            !pn_big_fixed_binary(PN_FIXED_MUL, &b->numerator, &a->denominator, &right,
            scratch + 512, 512, scratch + 2048, 6144, context->work, VM_SCHEMA_MAX_VALUE_WORK)) return SCHEMA_LIMIT;
        status = guard_arithmetic_binary(context, op, &left, &right, &out->numerator);
    }
    if (status != SCHEMA_OK) return status;
    return guard_arithmetic_binary(context, PN_FIXED_MUL, &a->denominator, &b->denominator, &out->denominator);
}

static VMSchemaStatus guard_arithmetic_check(const VMSchemaHandle *type, const VMSchemaGuard *guard,
    const Value *candidate, bool *matches, size_t *work)
{
    /* Base validation/handle comparisons are complete before occupying this
     * union. No schema calls occur until the demand evaluator has returned. */
    GuardArithmetic context = {&type->owner->budget->workspace, 0, work};
    GuardNumber values[VM_SCHEMA_MAX_GUARD_RULE] = {0};
    bool done[VM_SCHEMA_MAX_GUARD_RULE] = {false}, entered[VM_SCHEMA_MAX_GUARD_RULE] = {false};
    uint32_t stack[VM_SCHEMA_MAX_GUARD_RULE]; size_t depth = 1;
    stack[0] = guard->node_count - 1;
    while (depth) {
        uint32_t index = stack[depth - 1];
        const GuardNode *node = &type->owner->guard_nodes[guard->node_start + index];
        if (!entered[index]) { if (!guard_charge(1, work)) return SCHEMA_LIMIT; entered[index] = true; }
        unsigned children = guard_node_children(node->op);
        if (children && !done[node->left]) { stack[depth++] = node->left; continue; }
        bool skip = (node->op == GUARD_AND && !values[node->left].boolean) ||
                    (node->op == GUARD_OR && values[node->left].boolean);
        if (children == 2 && !skip && !done[node->right]) { stack[depth++] = node->right; continue; }
        VMSchemaStatus status;
        if (skip) { values[index].boolean = values[node->left].boolean; status = SCHEMA_OK; }
        else status = guard_arithmetic_node(&context, node, candidate,
            children ? &values[node->left] : NULL, children == 2 ? &values[node->right] : NULL, &values[index]);
        if (status != SCHEMA_OK) return status;
        done[index] = true; depth--;
    }
    *matches = values[guard->node_count - 1].boolean; return SCHEMA_OK;
}

/* Guard admission preserves the ordinary base representation and stamp. It
 * checks the retained closed base first; no schema resolution or allocation is
 * needed, including after the owner budget has closed. */
static VMSchemaStatus guard_check(const VMSchemaHandle *type, const Value *value,
                                  bool *matches, size_t *work)
{
    *matches = false;
    const VMSchemaGuard *guard = vm_schema_guard(type->owner, type->target);
    if (!guard || !value || !type->guard_base) return SCHEMA_INVALID;
    VMSchemaStatus status = vm_schema_runtime_check_work(type->guard_base, value, matches, work);
    if (status != SCHEMA_OK || !*matches) return status;
    *matches = false;
    if (type->owner->arithmetic_guards[type->target / 64] & (UINT64_C(1) << (type->target % 64)))
        return guard_arithmetic_check(type, guard, value, matches, work);
    bool results[VM_SCHEMA_MAX_GUARD_RULE] = {false};
    bool scanned = false, non_blank = false, control_free = true;
    for (size_t i = 0; i < guard->node_count; i++) {
        if (!guard_charge(1, work)) return SCHEMA_LIMIT;
        const GuardNode *node = &type->owner->guard_nodes[guard->node_start + i];
        if (node->op <= GUARD_NE) {
            const PnBigInt *number = &value->as.integer;
            if (!guard_charge(number->len, work) || !guard_charge(node->number.len, work)) return SCHEMA_LIMIT;
            int order = pn_big_compare(number, &node->number);
            results[i] = node->op == GUARD_LT ? order < 0 : node->op == GUARD_LE ? order <= 0 :
                node->op == GUARD_GT ? order > 0 : node->op == GUARD_GE ? order >= 0 :
                node->op == GUARD_EQ ? order == 0 : order != 0;
        } else if (node->op <= GUARD_NOT) {
            results[i] = node->op == GUARD_NOT ? !results[node->left] :
                node->op == GUARD_AND ? results[node->left] && results[node->right] : results[node->left] || results[node->right];
        } else if (node->op == GUARD_LEN_GE || node->op == GUARD_LEN_LE) {
            size_t length = value->kind == V_STR ? value->as.bytes.characters :
                value->kind == V_MAP ? value->as.sequence.count / 2 : value->as.sequence.count;
            if (!guard_charge(node->number.len, work)) return SCHEMA_LIMIT;
            size_t bound = 0; bool fits = pn_big_fits_size(&node->number, &bound);
            results[i] = node->op == GUARD_LEN_GE ? fits && length >= bound : !fits || length <= bound;
        } else if (node->op == GUARD_NON_BLANK || node->op == GUARD_CONTROL_FREE) {
            if (!scanned && !guard_text(value, &non_blank, &control_free, work)) return SCHEMA_LIMIT;
            scanned = true; results[i] = node->op == GUARD_NON_BLANK ? non_blank : control_free;
        } else {
            if (value->kind != V_RECORD || node->left >= value->as.named.count || node->right >= value->as.named.count)
                return SCHEMA_INVALID;
            int order = 0;
            status = guard_field_compare(type, value->as.named.values[node->left], value->as.named.values[node->right], work, &order);
            if (status != SCHEMA_OK) return status;
            results[i] = node->op == GUARD_FIELD_LT ? order < 0 : order <= 0;
        }
    }
    *matches = results[guard->node_count - 1];
    return SCHEMA_OK;
}

static VMSchemaStatus structural_check(const VMSchemaHandle *type,
                                       const Value *value, bool *matches, size_t *work, bool nominal)
{
    if (!matches) return SCHEMA_INVALID;
    *matches = false;
    if (!type || !value) return SCHEMA_INVALID;
    /* Validate the whole schema first: an empty value cannot hide an unsupported
     * element contract. Collection arity is at most two and handle depth <=32. */
    const VMSchemaHandle *pending[VM_SCHEMA_MAX_DEPTH + 1];
    size_t count = 1;
    pending[0] = type;
    while (count) {
        if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
        const VMSchemaHandle *next = pending[--count];
        if (next->kind == SCHEMA_CORE) continue;
        if (next->kind == SCHEMA_GUARD) {
            if (!next->guard_base) return SCHEMA_INVALID;
            if (count == VM_SCHEMA_MAX_DEPTH + 1) return SCHEMA_LIMIT;
            pending[count++] = next->guard_base; continue;
        }
        if (nominal && (next->kind == SCHEMA_NOMINAL || next->kind == SCHEMA_ENDPOINT ||
                        next->kind == SCHEMA_CALLABLE || next->kind == SCHEMA_STATE || next->kind == SCHEMA_HOST || next->kind == SCHEMA_SCOPED)) continue;
        if (next->kind != SCHEMA_COLLECTION) return SCHEMA_INVALID;
        for (size_t i = 0; i < next->count; i++) {
            if (count == VM_SCHEMA_MAX_DEPTH + 1) return SCHEMA_LIMIT;
            pending[count++] = next->arguments[i];
        }
    }
    struct { const VMSchemaHandle *type; const Value *value; size_t next; } frames[VM_SCHEMA_MAX_DEPTH];
    size_t depth = 1;
    frames[0].type = type; frames[0].value = value; frames[0].next = 0;
    while (depth) {
        size_t top = depth - 1;
        const VMSchemaHandle *expected = frames[top].type;
        const Value *actual = frames[top].value;
        if (!frames[top].next) {
            if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
            if (!actual) return SCHEMA_OK;
            if(depth>1&&actual->kind==V_VOID)return SCHEMA_OK;
            if (expected->kind == SCHEMA_GUARD) {
                bool accepted = false;
                VMSchemaStatus status = guard_check(expected, actual, &accepted, work);
                if (status != SCHEMA_OK || !accepted) return status;
                depth--; continue;
            }
            if (expected->kind == SCHEMA_CORE) {
                if (!vm_schema_scalar_accepts(expected, actual)) return SCHEMA_OK;
                depth--;
                continue;
            }
            if (expected->kind == SCHEMA_NOMINAL || expected->kind == SCHEMA_ENDPOINT ||
                expected->kind == SCHEMA_CALLABLE || expected->kind == SCHEMA_STATE || expected->kind == SCHEMA_HOST || expected->kind == SCHEMA_SCOPED) {
                ValueKind kind = expected->kind == SCHEMA_SCOPED ? V_SCOPED : expected->kind == SCHEMA_HOST ? host_value_kind(expected->target) :
                    expected->kind == SCHEMA_STATE ? V_STATE :
                    expected->kind == SCHEMA_CALLABLE ? V_CLOSURE :
                    expected->kind == SCHEMA_ENDPOINT ? V_WORKER_ENDPOINT :
                    expected->enum_group ? V_VARIANT : V_RECORD;
                if (actual->kind != kind || !value_schema(actual) ||
                    (kind == V_CLOSURE && actual->as.named.count && !actual->as.named.schema_call)) return SCHEMA_OK;
                if (expected->kind == SCHEMA_SCOPED && (actual->as.scoped.family != expected->target || !actual->as.scoped.owner || !actual->as.scoped.generation || (expected->target == SCHEMA_SCOPE ? actual->as.scoped.slot != 0 : actual->as.scoped.slot == 0))) return SCHEMA_OK;
                if (expected->kind == SCHEMA_HOST && host_value_contract(actual) != value_schema(actual)) return SCHEMA_OK;
                bool equal = false;
                VMSchemaStatus status = handle_equal_work(expected, value_schema(actual), &equal,
                                                          work, VM_SCHEMA_MAX_VALUE_WORK);
                if (status != SCHEMA_OK || !equal) return status;
                depth--;
                continue;
            }
            ValueKind kind = expected->target == SCHEMA_ARRAY ? V_ARRAY :
                             expected->target == SCHEMA_MAP ? V_MAP : V_SET;
            if (actual->kind != kind) return SCHEMA_OK;
            if (kind == V_MAP && actual->as.sequence.count % 2) return SCHEMA_OK;
            /* Flat roots need no child frames. Charge each visit immediately
             * before checking it so a mismatch still precedes a later limit. */
            if (depth == 1 && (kind == V_SET || kind == V_ARRAY) && expected->arguments[0]->kind == SCHEMA_CORE) {
                const VMSchemaHandle *element = expected->arguments[0];
                for (size_t i = 0; i < actual->as.sequence.count; i++) {
                    if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
                    const Value *item = actual->as.sequence.items[i];
                    if (!item || item->kind == V_VOID || !vm_schema_scalar_accepts(element, item))
                        return SCHEMA_OK;
                }
                *matches = true;
                return SCHEMA_OK;
            }
            if (depth == 1 && nominal && kind == V_MAP &&
                expected->arguments[0]->kind == SCHEMA_CORE &&
                expected->arguments[1]->kind == SCHEMA_NOMINAL) {
                const VMSchemaHandle *key = expected->arguments[0], *item = expected->arguments[1];
                ValueKind item_kind = item->enum_group ? V_VARIANT : V_RECORD;
                for (size_t i = 0; i < actual->as.sequence.count; i += 2) {
                    if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
                    const Value *k = actual->as.sequence.items[i];
                    if (!k || k->kind == V_VOID || !vm_schema_scalar_accepts(key, k)) return SCHEMA_OK;
                    if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
                    const Value *v = actual->as.sequence.items[i + 1];
                    if (!v || v->kind != item_kind || !value_schema(v)) return SCHEMA_OK;
                    bool equal = false;
                    VMSchemaStatus status = handle_equal_work(item, value_schema(v), &equal,
                                                             work, VM_SCHEMA_MAX_VALUE_WORK);
                    if (status != SCHEMA_OK || !equal) return status;
                }
                *matches = true;
                return SCHEMA_OK;
            }
        }
        if (frames[top].next == actual->as.sequence.count) { depth--; continue; }
        if (depth == VM_SCHEMA_MAX_DEPTH) return SCHEMA_LIMIT;
        size_t index = frames[top].next++;
        /* Constructors prove this for the whole immutable logical prefix. A
         * normal check of its first item establishes the same closed nominal
         * contract for every item, without spending work per repeated stamp.
         * Generic applications and guards retain their existing traversal. */
        if (!index && nominal && expected->target == SCHEMA_ARRAY &&
            actual->as.sequence.uniform_nominal && expected->arguments[0]->kind == SCHEMA_NOMINAL &&
            !expected->arguments[0]->count)
            frames[top].next = actual->as.sequence.count;
        frames[depth].type = expected->arguments[expected->target == SCHEMA_MAP ? index % 2 : 0];
        frames[depth].value = actual->as.sequence.items[index];
        frames[depth].next = 0;
        depth++;
    }
    *matches = true;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_structural_check(const VMSchemaHandle *type,
                                         const Value *value, bool *matches)
{
    size_t work = 0;
    return structural_check(type, value, matches, &work, false);
}

VMSchemaStatus vm_schema_runtime_check_work(const VMSchemaHandle *type, const Value *value,
                                         bool *matches, size_t *work);

/* This path needs no temporary handle: the value is empty and the validated
 * element expression is a closed leaf. Keep the ordinary resolution path when
 * its budget/refcount preconditions cannot be proved without acquiring it. */
static bool empty_array_member_check(VMSchemaHandle *type, bool is_variant,
                                     size_t variant, size_t field, size_t *work,
                                     VMSchemaStatus *status)
{
    VMSchemaOwner *owner = type->owner;
    const VMSchemaRecord *record = &owner->tables.records[type->target];
    if (record->binder != VM_SCHEMA_CLOSED &&
        (record->binder >= owner->tables.binder_count || owner->tables.binders[record->binder]))
        return false;
    uint32_t expression;
    if (is_variant) {
        const VMSchemaEnum *group = type->enum_group;
        const VMSchemaVariant *choice = &owner->variants.variants[group->variant_start + variant];
        expression = owner->variants.payloads[choice->payload_start + field];
    } else expression = owner->tables.fields[record->field_start + field].type;
    const VMSchemaType *root = &owner->tables.types[expression];
    if (root->kind != SCHEMA_COLLECTION || root->target != SCHEMA_ARRAY ||
        root->argument_count != 1 || owner->root_handles[expression]) return false;
    const VMSchemaType *element = &owner->tables.types[owner->tables.arguments[root->argument_start]];
    if ((element->kind != SCHEMA_CORE && element->kind != SCHEMA_NOMINAL) ||
        element->argument_count) return false;
    VMSchemaHandle *live = element->kind == SCHEMA_CORE ? owner->core_handles[element->target] :
                                                       owner->nominal_handles[element->target];
    size_t allocations = live ? 1 : 2;
    size_t charge = allocations * sizeof(VMSchemaHandle) + sizeof(VMSchemaHandle *);
    if (owner->refs > SIZE_MAX - allocations ||
        charge > owner->budget->limit - owner->budget->used ||
        (live && live->refs > SIZE_MAX - 2)) return false;
    /* runtime_check_work checks the initial limit without incrementing; the
     * structural path then visits the root schema, leaf schema and empty value. */
    *status = SCHEMA_LIMIT;
    if (*work >= VM_SCHEMA_MAX_VALUE_WORK) return true;
    for (size_t i = 0; i < 3; i++)
        if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return true;
    *status = SCHEMA_OK;
    return true;
}

static VMSchemaStatus members_check(VMSchemaHandle *type, bool is_variant, size_t variant,
                                    Value *const *values, size_t count, bool *matches, size_t *work)
{
    if (!matches) return SCHEMA_INVALID;
    *matches = false;
    if (!type || type->kind != SCHEMA_NOMINAL || (count && !values)) return SCHEMA_INVALID;
    VMSchemaOwner *owner = type->owner;
    const VMSchemaEnum *group = type->enum_group;
    size_t expected;
    if (is_variant) {
        if (!group || variant >= group->variant_count) return SCHEMA_INVALID;
        expected = owner->variants.variants[group->variant_start + variant].payload_count;
    } else {
        if (group) return SCHEMA_INVALID;
        expected = owner->tables.records[type->target].field_count;
    }
    if (count != expected) return SCHEMA_INVALID;
    if (owner->budget->closed) return SCHEMA_CLOSED;
    bool all_accepted = true;
    for (size_t i = 0; i < count; i++) {
        VMSchemaStatus empty_status;
        if (!type->count && values[i] && values[i]->kind == V_ARRAY &&
            !values[i]->as.sequence.count &&
            empty_array_member_check(type, is_variant, variant, i, work, &empty_status)) {
            if (empty_status != SCHEMA_OK) return empty_status;
            continue;
        }
        VMSchemaHandle *member = NULL;
        VMSchemaStatus status = is_variant ? vm_schema_variant_payload(type, variant, i, &member) :
                                            vm_schema_record_field(type, i, &member);
        if (status != SCHEMA_OK) return status;
        if(member->kind==SCHEMA_CORE&&member->target==SCHEMA_VOID){vm_schema_handle_release(member);return SCHEMA_INVALID;}
        bool accepted = false;
        if (member->kind == SCHEMA_COLLECTION || member->kind == SCHEMA_ENDPOINT || member->kind == SCHEMA_CALLABLE || member->kind == SCHEMA_STATE || member->kind == SCHEMA_HOST || member->kind == SCHEMA_SCOPED || member->kind == SCHEMA_GUARD ||
            (member->kind == SCHEMA_NOMINAL && values[i] && value_schema(values[i])))
            status = vm_schema_runtime_check_work(member, values[i], &accepted, work);
        else status = structural_check(member, values[i], &accepted, work, false);
        vm_schema_handle_release(member);
        if (status != SCHEMA_OK) return status;
        all_accepted = all_accepted && accepted;
    }
    *matches = all_accepted;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_record_fields_check(VMSchemaHandle *type, Value *const *fields,
                                            size_t count, bool *matches)
{
    size_t work = 0;
    return members_check(type, false, 0, fields, count, matches, &work);
}

VMSchemaStatus vm_schema_variant_payloads_check(VMSchemaHandle *type, size_t variant,
                                               Value *const *payloads, size_t count, bool *matches)
{
    size_t work = 0;
    return members_check(type, true, variant, payloads, count, matches, &work);
}

VMSchemaStatus vm_schema_runtime_check_work(const VMSchemaHandle *type, const Value *value,
                                         bool *matches, size_t *work)
{
    if (!matches) return SCHEMA_INVALID;
    *matches = false;
    if (!type || !value || !work) return SCHEMA_INVALID;
    if (*work >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
    if (type->kind == SCHEMA_COLLECTION) return structural_check(type, value, matches, work, true);
    if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
    if (type->kind == SCHEMA_GUARD) return guard_check(type, value, matches, work);
    if (type->kind == SCHEMA_CORE) {
        *matches = vm_schema_scalar_accepts(type, value);
        return SCHEMA_OK;
    }
    if (type->kind == SCHEMA_ENDPOINT || type->kind == SCHEMA_CALLABLE || type->kind == SCHEMA_STATE || type->kind == SCHEMA_HOST || type->kind == SCHEMA_SCOPED) {
        ValueKind kind = type->kind == SCHEMA_SCOPED ? V_SCOPED : type->kind == SCHEMA_HOST ? host_value_kind(type->target) :
            type->kind == SCHEMA_STATE ? V_STATE :
            type->kind == SCHEMA_CALLABLE ? V_CLOSURE : V_WORKER_ENDPOINT;
        if (value->kind != kind || !value_schema(value) || (kind == V_CLOSURE && value->as.named.count && !value->as.named.schema_call)) return SCHEMA_OK;
        if (type->kind == SCHEMA_SCOPED && (value->as.scoped.family != type->target || !value->as.scoped.owner || !value->as.scoped.generation || (type->target == SCHEMA_SCOPE ? value->as.scoped.slot != 0 : value->as.scoped.slot == 0))) return SCHEMA_OK;
        if (type->kind == SCHEMA_HOST && host_value_contract(value) != value_schema(value)) return SCHEMA_OK;
        return handle_equal_work(type, value_schema(value), matches, work, VM_SCHEMA_MAX_VALUE_WORK);
    }
    if (type->kind != SCHEMA_NOMINAL) return SCHEMA_INVALID;
    ValueKind kind = type->enum_group ? V_VARIANT : V_RECORD;
    if (value->kind != kind || !value_schema(value)) return SCHEMA_OK;
    return handle_equal_work(type, value_schema(value), matches, work, VM_SCHEMA_MAX_VALUE_WORK);
}

VMSchemaStatus vm_schema_nominal_members_check_work(VMSchemaHandle *type, const Value *value,
                                                    size_t variant, bool *matches, size_t *work)
{
    if (!value || !work || (value->kind != V_RECORD && value->kind != V_VARIANT)) return SCHEMA_INVALID;
    return members_check(type, value->kind == V_VARIANT, variant, value->as.named.values,
                         value->as.named.count, matches, work);
}

VMSchemaStatus vm_schema_runtime_check(const VMSchemaHandle *type, const Value *value, bool *matches)
{
    size_t work = 0;
    return vm_schema_runtime_check_work(type, value, matches, &work);
}

static VMSchemaStatus record_value(VMSchemaHandle *type, Value *const *fields,
                                   size_t count, Value **out)
{
    VMSchemaBudget *budget = type->owner->budget;
    if (!budget_fits(budget, sizeof(ExtendedValue))) return SCHEMA_LIMIT;
    if (!vm_schema_handle_retain(type)) return SCHEMA_LIMIT;
    const VMSchemaRecord *record = vm_schema_record(type->owner, type->target);
    char *names[VM_SCHEMA_MAX_ARITY];
    for (size_t i = 0; i < count; i++) names[i] = (char *)vm_schema_field(type->owner, record->field_start + i)->name;
    Value *value = extended_named_value(V_RECORD, record->name, names, (Value **)fields, count);
    if (!value) { vm_schema_handle_release(type); return SCHEMA_NO_MEMORY; }
    budget->used += sizeof(ExtendedValue);
    value_extended(value)->schema_type = type;
    *out = value;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_record_create(VMSchemaHandle *type, Value *const *fields,
                                     size_t count, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    bool matches = false;
    VMSchemaStatus status = vm_schema_record_fields_check(type, fields, count, &matches);
    if (status != SCHEMA_OK) return status;
    return matches ? record_value(type, fields, count, out) : SCHEMA_INVALID;
}

static VMSchemaStatus variant_value(VMSchemaHandle *type, size_t variant,
                                    Value *const *payloads, size_t count, Value **out)
{
    const VMSchemaEnum *group = type->enum_group;
    const VMSchemaVariant *choice = vm_schema_variant(type->owner, group->variant_start + variant);
    VMSchemaBudget *budget = type->owner->budget;
    if (!budget_fits(budget, sizeof(ExtendedValue)) || !vm_schema_handle_retain(type)) return SCHEMA_LIMIT;
    Value *value = extended_named_value(V_VARIANT, choice->name, NULL, (Value **)payloads, count);
    if (!value) { vm_schema_handle_release(type); return SCHEMA_NO_MEMORY; }
    budget->used += sizeof(ExtendedValue);
    value_extended(value)->schema_type = type;
    value->as.named.variant_index = variant;
    *out = value;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_variant_create(VMSchemaHandle *type, size_t variant,
                                      Value *const *payloads, size_t count, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    bool matches = false;
    VMSchemaStatus status = vm_schema_variant_payloads_check(type, variant, payloads, count, &matches);
    if (status != SCHEMA_OK) return status;
    return matches ? variant_value(type, variant, payloads, count, out) : SCHEMA_INVALID;
}

VMSchemaStatus vm_schema_snapshot_copy_work(VMSchemaHandle *type, bool is_variant, size_t variant,
    Value *const *values, size_t count, Value **out, size_t *work)
{
    if (!out || !work) return SCHEMA_INVALID;
    *out = NULL;
    bool matches = false;
    VMSchemaStatus status = members_check(type, is_variant, variant, values, count, &matches, work);
    if (status != SCHEMA_OK) return status;
    if (!matches) return SCHEMA_INVALID;
    return is_variant ? variant_value(type, variant, values, count, out) : record_value(type, values, count, out);
}


VMSchemaStatus vm_schema_variant_match(const VMSchemaHandle *type, size_t variant,
                                     const Value *value, bool *matches)
{
    if (!matches) return SCHEMA_INVALID;
    *matches = false;
    if (!type || type->kind != SCHEMA_NOMINAL) return SCHEMA_INVALID;
    const VMSchemaEnum *group = type->enum_group;
    if (!group || variant >= group->variant_count) return SCHEMA_INVALID;
    if (!value || value->kind != V_VARIANT) return SCHEMA_INVALID;
    if (value_schema(value) != type) {
        bool accepted = false;
        VMSchemaStatus status = vm_schema_runtime_check(type, value, &accepted);
        if (status != SCHEMA_OK || !accepted) return status == SCHEMA_OK ? SCHEMA_INVALID : status;
    }
    /* The local index is meaningful only after the enum type has matched. */
    *matches = value->as.named.variant_index == variant;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_call_variant_match(VMSchemaCall *call, uint32_t expression,
                                            size_t variant, const Value *value, bool *matches)
{
    if (!matches) return SCHEMA_INVALID;
    *matches = false;
    if (!call) return SCHEMA_INVALID;
    VMSchemaOwner *owner = call->owner;
    if (expression >= owner->tables.type_count) return SCHEMA_INVALID;
    if (owner->budget->closed) return SCHEMA_CLOSED;

    /* The subject keeps the canonical non-generic handle alive for this
     * instruction. Check the expected declaration in this call's owner.
     * Saturated handles must still follow the resolver's retain rules. */
    const VMSchemaType *root = &owner->tables.types[expression];
    if (root->kind == SCHEMA_NOMINAL && !root->argument_count) {
        VMSchemaHandle *live = owner->nominal_handles[root->target];
        if (live && live->refs != SIZE_MAX && value && value_schema(value) == live)
            return vm_schema_variant_match(live, variant, value, matches);
    }

    VMSchemaHandle *type = NULL;
    VMSchemaStatus status = vm_schema_call_resolve(call, expression, &type);
    if (status == SCHEMA_OK) status = vm_schema_variant_match(type, variant, value, matches);
    vm_schema_handle_release(type);
    return status;
}

static VMSchemaStatus conversion_types(const VMSchemaHandle *source, const VMSchemaHandle *target,
                                       size_t depth, size_t *work)
{
    if (depth >= VM_SCHEMA_MAX_DEPTH || *work >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
    (*work)++;
    if (!source || !target || source->owner != target->owner) return SCHEMA_INVALID;
    if (source->kind == SCHEMA_GUARD || target->kind == SCHEMA_GUARD) {
        return conversion_types(source->kind == SCHEMA_GUARD ? source->guard_base : source,
                                target->kind == SCHEMA_GUARD ? target->guard_base : target, depth + 1, work);
    }
    if (source->kind != target->kind) return SCHEMA_INVALID;
    if (source->kind == SCHEMA_CORE)
        return source->target == target->target || (source->target == SCHEMA_NAT && target->target == SCHEMA_INT)
            ? SCHEMA_OK : SCHEMA_INVALID;
    if (source->kind == SCHEMA_CALLABLE) {
        if (source->count != target->count ||
            (source->target != target->target && !(source->target == SCHEMA_PURE && target->target == SCHEMA_IMPURE)))
            return SCHEMA_INVALID;
        for (size_t i = 0; i < source->count; i++) {
            bool equal = false;
            VMSchemaStatus status = handle_equal_work(source->arguments[i], target->arguments[i], &equal,
                                                       work, VM_SCHEMA_MAX_VALUE_WORK);
            if (status != SCHEMA_OK || !equal) return status == SCHEMA_OK ? SCHEMA_INVALID : status;
        }
        return SCHEMA_OK;
    }
    if (source->kind == SCHEMA_ENDPOINT || source->kind == SCHEMA_STATE || source->kind == SCHEMA_HOST || source->kind == SCHEMA_SCOPED) {
        bool equal = false;
        VMSchemaStatus status = handle_equal_work(source, target, &equal, work, VM_SCHEMA_MAX_VALUE_WORK);
        return status == SCHEMA_OK && !equal ? SCHEMA_INVALID : status;
    }
    if ((source->kind != SCHEMA_NOMINAL && source->kind != SCHEMA_COLLECTION) || source->target != target->target ||
        source->count != target->count) return SCHEMA_INVALID;
    for (size_t i = 0; i < source->count; i++) {
        VMSchemaStatus status = conversion_types(source->arguments[i], target->arguments[i], depth + 1, work);
        if (status != SCHEMA_OK) return status;
    }
    return SCHEMA_OK;
}

static VMSchemaStatus callable_value(VMSchemaHandle *type, VMSchemaCall *call, const char *name,
                                      Value *const *captures, size_t count, Value **out)
{
    VMSchemaBudget *budget = type->owner->budget;
    if (budget->closed) return SCHEMA_CLOSED;
    if (!budget_fits(budget, sizeof(ExtendedValue)) || !vm_schema_handle_retain(type)) return SCHEMA_LIMIT;
    if (call && !vm_schema_call_retain(call)) { vm_schema_handle_release(type); return SCHEMA_LIMIT; }
    CaptureCheck checked;
    Value *value = value_closure(name, captures, count, &checked);
    if (!value) {
        vm_schema_handle_release(type); vm_schema_call_release(call);
        return checked == CAPTURE_OUT_OF_MEMORY ? SCHEMA_NO_MEMORY : SCHEMA_INVALID;
    }
    budget->used += sizeof(ExtendedValue);
    value_extended(value)->schema_type = type;
    value->as.named.schema_call = call;
    *out = value;
    return SCHEMA_OK;
}

static VMSchemaStatus convert_value(VMSchemaHandle *source, VMSchemaHandle *target,
                                    const Value *value, Value **out, size_t depth, size_t *work)
{
    if (depth >= VM_SCHEMA_MAX_DEPTH || *work >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
    (*work)++;
    bool matches = false;
    VMSchemaStatus status = vm_schema_runtime_check_work(source, value, &matches, work);
    if (status != SCHEMA_OK || !matches) return status == SCHEMA_OK ? SCHEMA_INVALID : status;
    status = conversion_types(source, target, 0, work);
    if (status != SCHEMA_OK) return status;
    bool equal = false;
    status = handle_equal_work(source, target, &equal, work, VM_SCHEMA_MAX_VALUE_WORK);
    if (status != SCHEMA_OK) return status;
    if (source->kind == SCHEMA_GUARD || target->kind == SCHEMA_GUARD) {
        Value *converted = NULL;
        status = convert_value(source->kind == SCHEMA_GUARD ? source->guard_base : source,
                               target->kind == SCHEMA_GUARD ? target->guard_base : target,
                               value, &converted, depth + 1, work);
        if (status == SCHEMA_OK) status = vm_schema_runtime_check_work(target, converted, &matches, work);
        if (status != SCHEMA_OK || !matches) {
            release(converted); return status == SCHEMA_OK ? SCHEMA_INVALID : status;
        }
        *out = converted; return SCHEMA_OK;
    }
    if (equal || source->kind == SCHEMA_CORE) {
        *out = retain((Value *)value); /* Nat stays Nat even through an Int contract. */
        return SCHEMA_OK;
    }
    if (source->kind == SCHEMA_CALLABLE) {
        /* Slots have already been checked invariantly. Only the effect stamp changes. */
        return callable_value(target, value->as.named.schema_call, value->as.named.name,
                              value->as.named.values, value->as.named.count, out);
    }
    if (source->kind == SCHEMA_COLLECTION) {
        size_t count = value->as.sequence.count;
        /* Bound allocation before copying. Every item consumes at least one
         * remaining work unit; sequence storage is payload, not schema storage. */
        if (count > VM_SCHEMA_MAX_VALUE_WORK - *work || count > SIZE_MAX / sizeof(Value *)) return SCHEMA_LIMIT;
        Value **items = count ? calloc(count, sizeof(*items)) : NULL;
        if (count && !items) return SCHEMA_NO_MEMORY;
        for (size_t i = 0; i < count; i++) {
            size_t argument = source->target == SCHEMA_MAP ? i % 2 : 0;
            status = convert_value(source->arguments[argument], target->arguments[argument],
                                   value->as.sequence.items[i], &items[i], depth + 1, work);
            if (status != SCHEMA_OK) break;
        }
        if (status == SCHEMA_OK) {
            *out = value_sequence(value->kind, items, count);
            if (!*out) status = SCHEMA_NO_MEMORY;
        }
        for (size_t i = 0; i < count; i++) release(items[i]);
        free(items);
        return status;
    }
    const VMSchemaRecord *record = vm_schema_record(source->owner, source->target);
    const VMSchemaEnum *group = source->enum_group;
    size_t variant = 0, count = record->field_count;
    if (group) {
        for (; variant < group->variant_count; variant++) {
            if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return SCHEMA_LIMIT;
            const VMSchemaVariant *choice = vm_schema_variant(source->owner, group->variant_start + variant);
            if (!strcmp(value->as.named.name, choice->name)) { count = choice->payload_count; break; }
        }
        if (variant == group->variant_count) return SCHEMA_INVALID;
    }
    if (value->as.named.count != count) return SCHEMA_INVALID;
    Value *fields[VM_SCHEMA_MAX_ARITY] = {0};
    for (size_t i = 0; i < count; i++) {
        VMSchemaHandle *from = NULL, *to = NULL;
        status = group ? vm_schema_variant_payload(source, variant, i, &from) : vm_schema_record_field(source, i, &from);
        if (status == SCHEMA_OK) status = group ? vm_schema_variant_payload(target, variant, i, &to) : vm_schema_record_field(target, i, &to);
        if (status == SCHEMA_OK)
            status = convert_value(from, to, value->as.named.values[i], &fields[i], depth + 1, work);
        vm_schema_handle_release(from); vm_schema_handle_release(to);
        if (status != SCHEMA_OK) break;
    }
    /* Every converted field has already been checked against its target. */
    if (status == SCHEMA_OK) status = group ? variant_value(target, variant, fields, count, out) : record_value(target, fields, count, out);
    for (size_t i = 0; i < count; i++) release(fields[i]);
    return status;
}

VMSchemaStatus vm_schema_convert(VMSchemaHandle *source, VMSchemaHandle *target,
                                 const Value *value, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!source || !target || !value) return SCHEMA_INVALID;
    if (source->owner->budget->closed || target->owner->budget->closed) return SCHEMA_CLOSED;
    size_t work = 0;
    return convert_value(source, target, value, out, 0, &work);
}

/* Function references are monomorphic: compare closed expression trees without
 * allocations or substituting the caller's generic environment. */
static bool expression_equal(const VMSchemaOwner *owner, uint32_t left, uint32_t right,
                              size_t depth, size_t *work)
{
    if (depth >= VM_SCHEMA_MAX_DEPTH || (*work)++ >= VM_SCHEMA_MAX_COMPARE_WORK) return false;
    const VMSchemaType *a = vm_schema_type(owner, left), *b = vm_schema_type(owner, right);
    if (!a || !b || a->kind == SCHEMA_PARAMETER || b->kind == SCHEMA_PARAMETER ||
        a->kind != b->kind || a->target != b->target || a->argument_count != b->argument_count) return false;
    for (size_t i = 0; i < a->argument_count; i++)
        if (!expression_equal(owner, owner->tables.arguments[a->argument_start + i],
                               owner->tables.arguments[b->argument_start + i], depth + 1, work)) return false;
    return true;
}

bool vm_schema_callable_expression(const VMSchemaOwner *owner, uint32_t expression, uint32_t function)
{
    const VMSchemaType *type = vm_schema_type(owner, expression);
    const VMSchemaFunction *contract = vm_schema_function(owner, function);
    uint32_t arity;
    if (!type || type->kind != SCHEMA_CALLABLE || !contract || contract->function != function ||
        !vm_schema_binder(owner, contract->binder, &arity) || arity ||
        type->target != (uint32_t)contract->effect || type->argument_count != contract->parameter_count + 1)
        return false;
    size_t work = 0;
    for (size_t i = 0; i < type->argument_count; i++) {
        uint32_t expected = i == contract->parameter_count ? contract->result :
            owner->functions.parameters[contract->parameter_start + i];
        if (!expression_equal(owner, owner->tables.arguments[type->argument_start + i], expected, 0, &work)) return false;
    }
    return true;
}

static bool handle_expression_equal(const VMSchemaHandle *type, uint32_t expression,
                                     size_t depth, size_t *work)
{
    if (!type || depth >= VM_SCHEMA_MAX_DEPTH || (*work)++ >= VM_SCHEMA_MAX_COMPARE_WORK) return false;
    const VMSchemaType *expected = vm_schema_type(type->owner, expression);
    if (!expected || expected->kind != type->kind || expected->target != type->target ||
        expected->argument_count != type->count) return false;
    for (size_t i = 0; i < type->count; i++)
        if (!handle_expression_equal(type->arguments[i], type->owner->tables.arguments[expected->argument_start + i],
                                      depth + 1, work)) return false;
    return true;
}

bool vm_schema_callable_contract(const VMSchemaHandle *type, uint32_t function)
{
    if (!type || type->kind != SCHEMA_CALLABLE) return false;
    const VMSchemaFunction *contract = vm_schema_function(type->owner, function);
    uint32_t arity;
    if (!contract || contract->function != function ||
        !vm_schema_binder(type->owner, contract->binder, &arity) || arity ||
        type->count != contract->parameter_count + 1 ||
        (type->target != (uint32_t)contract->effect &&
         !(type->target == SCHEMA_IMPURE && contract->effect == SCHEMA_PURE))) return false;
    size_t work = 0;
    for (size_t i = 0; i < type->count; i++) {
        uint32_t expected = i == contract->parameter_count ? contract->result :
            type->owner->functions.parameters[contract->parameter_start + i];
        if (!handle_expression_equal(type->arguments[i], expected, 0, &work)) return false;
    }
    return true;
}

/* Compare the callable in the enclosing binder with body slots after replacing
 * body generic parameters by the instruction's explicit type expressions. */
static bool closure_expression_equal(const VMSchemaOwner *owner, uint32_t left, uint32_t right,
    uint32_t binder, const uint32_t *generics, size_t count, size_t depth, size_t *work)
{
    if (depth >= VM_SCHEMA_MAX_DEPTH || (*work)++ >= VM_SCHEMA_MAX_COMPARE_WORK) return false;
    const VMSchemaType *a = vm_schema_type(owner, left), *b = vm_schema_type(owner, right);
    if (!a || !b) return false;
    if (b->kind == SCHEMA_PARAMETER && b->binder == binder) {
        if (b->target >= count) return false;
        /* The substituted expression belongs to the enclosing frame, including
         * recursive closures where its binder may be the same body binder. */
        return closure_expression_equal(owner, left, generics[b->target], VM_SCHEMA_CLOSED,
                                         NULL, 0, depth, work);
    }
    if (a->kind != b->kind || a->target != b->target || a->argument_count != b->argument_count ||
        (a->kind == SCHEMA_PARAMETER && a->binder != b->binder)) return false;
    for (size_t i = 0; i < a->argument_count; i++)
        if (!closure_expression_equal(owner, owner->tables.arguments[a->argument_start + i],
                owner->tables.arguments[b->argument_start + i], binder, generics, count, depth + 1, work)) return false;
    return true;
}

bool vm_schema_closure_expression(const VMSchemaOwner *owner, uint32_t expression, uint32_t function,
    size_t captures, const uint32_t *generics, size_t count)
{
    const VMSchemaType *type = vm_schema_type(owner, expression);
    const VMSchemaFunction *contract = vm_schema_function(owner, function);
    uint32_t arity;
    if (!type || type->kind != SCHEMA_CALLABLE || !contract || contract->function != function ||
        !vm_schema_binder(owner, contract->binder, &arity) || arity != count || (count && !generics) ||
        captures > contract->parameter_count || type->target != (uint32_t)contract->effect ||
        type->argument_count != contract->parameter_count - captures + 1) return false;
    size_t work = 0;
    for (size_t i = 0; i < type->argument_count; i++) {
        size_t slot = captures + i;
        uint32_t expected = slot == contract->parameter_count ? contract->result :
            owner->functions.parameters[contract->parameter_start + slot];
        if (!closure_expression_equal(owner, owner->tables.arguments[type->argument_start + i],
                expected, contract->binder, generics, count, 0, &work)) return false;
    }
    return true;
}

bool vm_schema_closure_contract(const VMSchemaHandle *type, const VMSchemaCall *call, size_t captures)
{
    if (!type || type->kind != SCHEMA_CALLABLE || !call || type->owner != call->owner ||
        captures > call->function->parameter_count ||
        type->count != call->function->parameter_count - captures + 1 ||
        (type->target != (uint32_t)call->function->effect &&
         !(type->target == SCHEMA_IMPURE && call->function->effect == SCHEMA_PURE))) return false;
    size_t work = 0;
    for (size_t i = 0; i < type->count; i++) {
        size_t slot = captures + i;
        VMSchemaHandle *expected = slot == call->function->parameter_count
            ? vm_schema_call_result(call) : vm_schema_call_parameter(call, slot);
        bool equal = false;
        if (handle_equal_work(type->arguments[i], expected, &equal, &work, VM_SCHEMA_MAX_COMPARE_WORK) != SCHEMA_OK || !equal)
            return false;
    }
    return true;
}

VMSchemaStatus vm_schema_closure_create(VMSchemaHandle *type, VMSchemaCall *call, const char *name,
    Value *const *captures, size_t count, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!name || !*name || (count && !captures) || !vm_schema_closure_contract(type, call, count)) return SCHEMA_INVALID;
    size_t work = 0;
    for (size_t i = 0; i < count; i++) {
        bool matches = false;
        if(!captures[i]||captures[i]->kind==V_VOID)return SCHEMA_INVALID;
        VMSchemaStatus status = vm_schema_runtime_check_work(vm_schema_call_parameter(call, i), captures[i], &matches, &work);
        if (status != SCHEMA_OK || !matches) return status == SCHEMA_OK ? SCHEMA_INVALID : status;
    }
    return callable_value(type, call, name, captures, count, out);
}

VMSchemaStatus vm_schema_callable_create(VMSchemaHandle *type, uint32_t function,
                                         const char *name, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!name || !*name || !vm_schema_callable_contract(type, function)) return SCHEMA_INVALID;
    return callable_value(type, NULL, name, NULL, 0, out);
}

VMSchemaStatus vm_schema_state_create(VMSchemaHandle *type, Value *initial, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!type || type->kind != SCHEMA_STATE || !initial || !vm_schema_snapshot_eligible(type->arguments[0]))
        return SCHEMA_INVALID;
    VMSchemaBudget *budget = type->owner->budget;
    if (budget->closed) return SCHEMA_CLOSED;
    bool matches = false;
    VMSchemaStatus status = vm_schema_runtime_check(type->arguments[0], initial, &matches);
    if (status != SCHEMA_OK || !matches) return status == SCHEMA_OK ? SCHEMA_INVALID : status;
    if (!budget_fits(budget, sizeof(ExtendedValue)) || !vm_schema_handle_retain(type)) return SCHEMA_LIMIT;
    StateStatus state_status;
    Value *cell = state_create(initial, &state_status);
    if (!cell) {
        vm_schema_handle_release(type);
        return state_status == STATE_OUT_OF_MEMORY ? SCHEMA_NO_MEMORY : SCHEMA_INVALID;
    }
    budget->used += sizeof(ExtendedValue);
    value_extended(cell)->schema_type = type;
    *out = cell;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_host_create(VMSchemaHandle *type, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!type || type->kind != SCHEMA_HOST || type->target > SCHEMA_DIRECTORY_STAGE) return SCHEMA_INVALID;
    VMSchemaBudget *budget = type->owner->budget;
    if (budget->closed) return SCHEMA_CLOSED;
    if (!budget_fits(budget, sizeof(ExtendedValue)) || !vm_schema_handle_retain(type)) return SCHEMA_LIMIT;
    Value *value = value_new_extended(host_value_kind(type->target));
    if (!value) { vm_schema_handle_release(type); return SCHEMA_NO_MEMORY; }
    budget->used += sizeof(ExtendedValue); value_extended(value)->schema_type = type;
    value->key_forbidden = true;
    *out = value;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_scoped_create(VMSchemaHandle *type, uint64_t owner,
    size_t slot, uint64_t generation, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!type || type->kind != SCHEMA_SCOPED || type->target > SCHEMA_RECEIVER || !owner || !generation ||
        (type->target == SCHEMA_SCOPE ? slot != 0 : slot == 0)) return SCHEMA_INVALID;
    VMSchemaBudget *budget = type->owner->budget;
    if (budget->closed) return SCHEMA_CLOSED;
    if (!budget_fits(budget, sizeof(ExtendedValue)) || !vm_schema_handle_retain(type)) return SCHEMA_LIMIT;
    Value *value = value_new_extended(V_SCOPED);
    if (!value) { vm_schema_handle_release(type); return SCHEMA_NO_MEMORY; }
    budget->used += sizeof(ExtendedValue);
    value_extended(value)->schema_type = type;
    value->as.scoped.owner = owner; value->as.scoped.slot = slot;
    value->as.scoped.generation = generation; value->as.scoped.family = type->target;
    *out = value;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_endpoint_create(VMSchemaHandle *type, uint64_t service,
    uint64_t generation, size_t queue, Value **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!type || type->kind != SCHEMA_ENDPOINT || !service || !generation) return SCHEMA_INVALID;
    VMSchemaBudget *budget = type->owner->budget;
    if (budget->closed) return SCHEMA_CLOSED;
    if (!budget_fits(budget, sizeof(ExtendedValue)) || !vm_schema_handle_retain(type)) return SCHEMA_LIMIT;
    Value *value = value_new_extended(V_WORKER_ENDPOINT);
    if (!value) { vm_schema_handle_release(type); return SCHEMA_NO_MEMORY; }
    budget->used += sizeof(ExtendedValue);
    value_extended(value)->schema_type = type;
    value->as.worker_endpoint.service = service;
    value->as.worker_endpoint.generation = generation;
    value->as.worker_endpoint.queue = queue;
    *out = value;
    return SCHEMA_OK;
}

static void snapshot_expression(SchemaWorkspace *workspace, uint32_t expression)
{
    if (workspace->snapshot.types[expression]) return;
    workspace->snapshot.types[expression] = true;
    workspace->snapshot.pending[workspace->snapshot.count++] = expression;
}

static void snapshot_declaration(const VMSchemaOwner *owner, uint32_t declaration,
                                  SchemaWorkspace *workspace)
{
    if (workspace->snapshot.declarations[declaration]) return;
    workspace->snapshot.declarations[declaration] = true;
    const VMSchemaRecord *record = vm_schema_record(owner, declaration);
    for (size_t i = 0; i < record->field_count; i++)
        snapshot_expression(workspace, owner->tables.fields[record->field_start + i].type);
    const VMSchemaEnum *group = vm_schema_enum(owner, declaration);
    if (group) for (size_t i = 0; i < group->variant_count; i++) {
        const VMSchemaVariant *variant = vm_schema_variant(owner, group->variant_start + i);
        for (size_t j = 0; j < variant->payload_count; j++)
            snapshot_expression(workspace, owner->variants.payloads[variant->payload_start + j]);
    }
}

/* Discover the finite declaration graph, including recursive applications. No
 * instantiated recursive handles or persistent eligibility cache are needed. */
static bool snapshot_discover(const VMSchemaHandle *type, SchemaWorkspace *workspace, size_t *work)
{
    if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return false;
    if (type->kind == SCHEMA_NOMINAL) snapshot_declaration(type->owner, type->target, workspace);
    if (type->kind == SCHEMA_GUARD && type->guard_base &&
        !snapshot_discover(type->guard_base, workspace, work)) return false;
    for (size_t i = 0; i < type->count; i++)
        if (!snapshot_discover(type->arguments[i], workspace, work)) return false;
    return true;
}

static bool snapshot_parameters(const VMSchemaHandle *type, SchemaWorkspace *workspace, size_t *work)
{
    const VMSchemaOwner *owner = type->owner;
    if (!snapshot_discover(type, workspace, work)) return false;
    for (size_t i = 0; i < workspace->snapshot.count; i++) {
        if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return false;
        const VMSchemaType *next = vm_schema_type(owner, workspace->snapshot.pending[i]);
        if (next->kind == SCHEMA_NOMINAL) snapshot_declaration(owner, next->target, workspace);
        if (next->kind == SCHEMA_GUARD) snapshot_expression(workspace, vm_schema_guard(owner, next->target)->base);
        for (size_t j = 0; j < next->argument_count; j++)
            snapshot_expression(workspace, owner->tables.arguments[next->argument_start + j]);
    }
    memset(workspace->snapshot.stored, 0, owner->tables.record_count * sizeof(uint64_t));
    if (!workspace->snapshot.count) return true;
    memset(workspace->snapshot.parameters, 0, owner->tables.type_count * sizeof(uint64_t));
    /* Least fixed point: a parameter matters only if some finite stored path
     * reaches it. Masks are local to each expression's validated binder. Nominal
     * applications substitute masks through their argument expressions. */
    bool changed;
    do {
        changed = false;
        for (size_t i = 0; i < workspace->snapshot.count; i++) {
            if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return false;
            uint32_t index = workspace->snapshot.pending[i];
            const VMSchemaType *next = vm_schema_type(owner, index);
            uint64_t mask = next->kind == SCHEMA_PARAMETER ? UINT64_C(1) << next->target : 0;
            if (next->kind == SCHEMA_GUARD)
                mask = workspace->snapshot.parameters[vm_schema_guard(owner, next->target)->base];
            for (size_t j = 0; j < next->argument_count; j++) {
                if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return false;
                if (next->kind != SCHEMA_NOMINAL || (workspace->snapshot.stored[next->target] & (UINT64_C(1) << j)))
                    mask |= workspace->snapshot.parameters[owner->tables.arguments[next->argument_start + j]];
            }
            if (mask != workspace->snapshot.parameters[index]) {
                workspace->snapshot.parameters[index] = mask; changed = true;
            }
        }
        for (uint32_t i = 0; i < owner->tables.record_count; i++) {
            if (!workspace->snapshot.declarations[i]) continue;
            if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return false;
            const VMSchemaRecord *record = vm_schema_record(owner, i);
            uint64_t mask = 0;
            for (size_t j = 0; j < record->field_count; j++) {
                if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return false;
                mask |= workspace->snapshot.parameters[owner->tables.fields[record->field_start + j].type];
            }
            const VMSchemaEnum *group = vm_schema_enum(owner, i);
            if (group) for (size_t j = 0; j < group->variant_count; j++) {
                if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return false;
                const VMSchemaVariant *variant = vm_schema_variant(owner, group->variant_start + j);
                for (size_t k = 0; k < variant->payload_count; k++) {
                    if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK) return false;
                    mask |= workspace->snapshot.parameters[owner->variants.payloads[variant->payload_start + k]];
                }
            }
            if (mask != workspace->snapshot.stored[i]) { workspace->snapshot.stored[i] = mask; changed = true; }
        }
    } while (changed);
    return true;
}

typedef enum { SNAPSHOT_PLAIN, SNAPSHOT_CONTEXT, SNAPSHOT_MESSAGE } SnapshotMode;
static bool snapshot_capability(SnapshotMode mode,unsigned kind,unsigned family)
{
    return kind!=SCHEMA_SCOPED || mode==SNAPSHOT_CONTEXT ||
        (mode==SNAPSHOT_MESSAGE && (family==SCHEMA_SENDER || family==SCHEMA_RECEIVER));
}
static bool snapshot_handle(const VMSchemaHandle *type, SchemaWorkspace *workspace, size_t *work, SnapshotMode scoped)
{
    if ((*work)++ >= VM_SCHEMA_MAX_VALUE_WORK ||
        (type->kind==SCHEMA_CORE&&type->target==SCHEMA_VOID)||
        type->kind == SCHEMA_CALLABLE || type->kind == SCHEMA_ENDPOINT || type->kind == SCHEMA_STATE || type->kind == SCHEMA_HOST || !snapshot_capability(scoped,type->kind,type->target)) return false;
    if (type->kind == SCHEMA_GUARD && (!type->guard_base || !snapshot_handle(type->guard_base, workspace, work, scoped))) return false;
    if (type->kind == SCHEMA_NOMINAL) snapshot_declaration(type->owner, type->target, workspace);
    for (size_t i = 0; i < type->count; i++)
        if ((type->kind != SCHEMA_NOMINAL || (workspace->snapshot.stored[type->target] & (UINT64_C(1) << i))) &&
            !snapshot_handle(type->arguments[i], workspace, work, scoped)) return false;
    return true;
}

static bool snapshot_eligible(const VMSchemaHandle *type, SnapshotMode scoped)
{
    if (!type) return false;
    SchemaWorkspace *workspace = &type->owner->budget->workspace;
    memset(workspace->snapshot.types, 0, type->owner->tables.type_count * sizeof(bool));
    memset(workspace->snapshot.declarations, 0, type->owner->tables.record_count * sizeof(bool));
    workspace->snapshot.count = 0;
    size_t work = 0;
    if (!snapshot_parameters(type, workspace, &work)) return false;
    memset(workspace->snapshot.types, 0, type->owner->tables.type_count * sizeof(bool));
    memset(workspace->snapshot.declarations, 0, type->owner->tables.record_count * sizeof(bool));
    workspace->snapshot.count = 0;
    if (!snapshot_handle(type, workspace, &work, scoped)) return false;
    /* Inspect unused variants, empty collections and recursive declarations as
     * contracts, so absent children cannot hide a callable, endpoint or State type. */
    for (size_t i = 0; i < workspace->snapshot.count; i++) {
        const VMSchemaType *next = vm_schema_type(type->owner, workspace->snapshot.pending[i]);
        if(next->kind==SCHEMA_CORE&&next->target==SCHEMA_VOID)return false;
        if (next->kind == SCHEMA_CALLABLE || next->kind == SCHEMA_ENDPOINT || next->kind == SCHEMA_STATE || next->kind == SCHEMA_HOST || !snapshot_capability(scoped,next->kind,next->target)) return false;
        if (next->kind == SCHEMA_GUARD) snapshot_expression(workspace, vm_schema_guard(type->owner, next->target)->base);
        if (next->kind == SCHEMA_NOMINAL) snapshot_declaration(type->owner, next->target, workspace);
        for (size_t j = 0; j < next->argument_count; j++)
            if (next->kind != SCHEMA_NOMINAL || (workspace->snapshot.stored[next->target] & (UINT64_C(1) << j)))
                snapshot_expression(workspace, type->owner->tables.arguments[next->argument_start + j]);
    }
    return true;
}

bool vm_schema_snapshot_eligible(const VMSchemaHandle *type)
{ return snapshot_eligible(type, SNAPSHOT_PLAIN); }
bool vm_schema_scoped_snapshot_eligible(const VMSchemaHandle *type)
{ return snapshot_eligible(type, SNAPSHOT_CONTEXT); }
bool vm_schema_channel_snapshot_eligible(const VMSchemaHandle *type)
{ return snapshot_eligible(type, SNAPSHOT_MESSAGE); }

void vm_schema_value_release(VMSchemaHandle *type)
{
    if (!type) return;
    type->owner->budget->used -= sizeof(ExtendedValue);
    vm_schema_handle_release(type);
}

bool vm_schema_call_retain(VMSchemaCall *call)
{
    if (!call || call->refs == SIZE_MAX) return false;
    call->refs++;
    return true;
}

/* Only transfer the last frame reference. Live recursive and captured
 * calls continue to use the owner's weak lookup. */
void vm_schema_call_finish(VMSchemaCall *call)
{
    VMSchemaOwner *owner = call->owner;
    VMSchemaBudget *budget = owner->budget;
    if (call->refs == 1 && !call->generic_count && budget->active_owner == owner && !budget->closed) {
        size_t index = (size_t)(call->function - owner->functions.functions);
        VMSchemaCall **slot = &budget->idle[index % IDLE_CALL_SLOTS];
        VMSchemaCall *old = *slot;
        *slot = call;
        call = old;
    }
    vm_schema_call_release(call);
}

void vm_schema_call_release(VMSchemaCall *call)
{
    if (!call || --call->refs) return;
    VMSchemaOwner *owner = call->owner;
    if (!call->generic_count) {
        size_t index = (size_t)(call->function - owner->functions.functions);
        if (owner->calls[index] == call) owner->calls[index] = NULL;
    }
    size_t count = call->generic_count + call->function->parameter_count + 1;
    for (size_t i = 0; i < count; i++) vm_schema_handle_release(call->types[i]);
    owner->budget->used -= call->charge;
    free(call);
    vm_schema_owner_release(owner);
}

const VMSchemaFunction *vm_schema_call_function(const VMSchemaCall *call)
{
    return call ? call->function : NULL;
}

VMSchemaHandle *vm_schema_call_generic(const VMSchemaCall *call, size_t index)
{
    return call && index < call->generic_count ? call->types[index] : NULL;
}

VMSchemaHandle *vm_schema_call_parameter(const VMSchemaCall *call, size_t index)
{
    return call && index < call->function->parameter_count ?
        call->types[call->generic_count + index] : NULL;
}

VMSchemaHandle *vm_schema_call_result(const VMSchemaCall *call)
{
    return call ? call->types[call->generic_count + call->function->parameter_count] : NULL;
}

VMSchemaStatus vm_schema_call_resolve(VMSchemaCall *call, uint32_t expression,
                                    VMSchemaHandle **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!call) return SCHEMA_INVALID;
    if (expression == call->function->result && !call->owner->budget->closed) {
        VMSchemaHandle *result = vm_schema_call_result(call);
        /* Construction leaves this slot empty. A saturated retained result
         * still permits the resolver to build a distinct compound handle. */
        if (result && vm_schema_handle_retain(result)) {
            *out = result;
            return SCHEMA_OK;
        }
    }
    return vm_schema_resolve(call->owner, expression, call->function->binder,
                             call->types, call->generic_count, out);
}

static VMSchemaStatus resolve_validated(VMSchemaOwner *owner, uint32_t expression, uint32_t binder,
    VMSchemaHandle *const *arguments, size_t count, VMSchemaHandle **out);

VMSchemaStatus vm_schema_call_create(VMSchemaOwner *owner, uint32_t function,
    VMSchemaHandle *const *arguments, size_t count, VMSchemaCall **out)
{
    if (!out) return SCHEMA_INVALID;
    *out = NULL;
    if (!owner || (count && !arguments)) return SCHEMA_INVALID;
    if (owner->budget->closed) return SCHEMA_CLOSED;
    /* Dense tables put each contract at its function ID. Sparse tables can
     * have a different contract at that position, even for a valid ID. */
    size_t low = function;
    if (low >= owner->functions.function_count || owner->functions.functions[low].function != function) {
        low = 0;
        size_t high = owner->functions.function_count;
        while (low < high) {
            size_t middle = low + (high - low) / 2;
            if (owner->functions.functions[middle].function < function) low = middle + 1;
            else high = middle;
        }
        if (low == owner->functions.function_count ||
            owner->functions.functions[low].function != function) return SCHEMA_INVALID;
    }
    const VMSchemaFunction *contract = &owner->functions.functions[low];
    if (count != owner->tables.binders[contract->binder]) return SCHEMA_INVALID;
    for (size_t i = 0; i < count; i++) {
        if (!arguments[i] || arguments[i]->owner != owner) return SCHEMA_INVALID;
    }
    if (!count && owner->calls[low]) {
        VMSchemaCall *shared = owner->calls[low];
        VMSchemaCall **slot = &owner->budget->idle[low % IDLE_CALL_SLOTS];
        if (*slot == shared) *slot = NULL; /* Transfer the idle reference. */
        else if (!vm_schema_call_retain(shared)) return SCHEMA_LIMIT;
        *out = shared;
        return SCHEMA_OK;
    }
    /* Validated arities cap this at 129 pointers, including the result slot. */
    size_t charge = sizeof(VMSchemaCall) +
        (count + contract->parameter_count + 1) * sizeof(VMSchemaHandle *);
    if (!budget_fits(owner->budget, charge) || owner->refs == SIZE_MAX)
        return SCHEMA_LIMIT;
    VMSchemaCall *call = calloc(1, charge);
    if (!call) return SCHEMA_NO_MEMORY;
    call->refs = 1;
    call->charge = charge;
    call->owner = owner;
    call->function = contract;
    call->generic_count = count;
    owner->refs++;
    owner->budget->used += charge;
    VMSchemaStatus status = SCHEMA_OK;
    for (size_t i = 0; i < count; i++) {
        if (!vm_schema_handle_retain(arguments[i])) { status = SCHEMA_LIMIT; goto failed; }
        call->types[i] = arguments[i];
    }
    /* The owner validates its signature indices and binders at creation.
     * We checked the budget, generic arity and argument owners above. The
     * call is still private, with zeroed slots and no result to reuse. */
    for (size_t i = 0; i < contract->parameter_count; i++) {
        uint32_t expression = owner->functions.parameters[contract->parameter_start + i];
        status = resolve_validated(owner, expression, contract->binder, call->types, count,
                                   &call->types[count + i]);
        if (status != SCHEMA_OK) goto failed;
    }
    status = resolve_validated(owner, contract->result, contract->binder, call->types, count,
                               &call->types[count + contract->parameter_count]);
    if (status != SCHEMA_OK) goto failed;
    /* Publish only complete environments. Shared compound handles still pass
     * every value check; identity comparisons can consume less bounded work. */
    if (!count) owner->calls[low] = call;
    *out = call;
    return SCHEMA_OK;
failed:
    vm_schema_call_release(call);
    return status;
}

bool vm_schema_handle_retain(VMSchemaHandle *handle)
{
    if (!handle || handle->refs == SIZE_MAX) {
        return false;
    }
    handle->refs++;
    return true;
}

static void clear_root_slot(VMSchemaHandle *handle)
{
    if (handle->weak_slot && *handle->weak_slot == handle) *handle->weak_slot = NULL;
}

void vm_schema_handle_release(VMSchemaHandle *handle)
{
    if (!handle || --handle->refs) {
        return;
    }
    clear_root_slot(handle);
    handle->release_next = NULL;
    while (handle) {
        VMSchemaHandle *next = handle->release_next;
        for (size_t i = 0; i < handle->count; i++) {
            VMSchemaHandle *child = handle->arguments[i];
            if (!--child->refs) {
                clear_root_slot(child);
                child->release_next = next;
                next = child;
            }
        }
        if (handle->kind == SCHEMA_GUARD && handle->guard_base && !--handle->guard_base->refs) {
            clear_root_slot(handle->guard_base);
            handle->guard_base->release_next = next; next = handle->guard_base;
        }
        VMSchemaOwner *owner = handle->owner;
        if (handle->kind == SCHEMA_NOMINAL && !handle->count &&
            owner->nominal_handles[handle->target] == handle)
            owner->nominal_handles[handle->target] = NULL;
        if (handle->kind == SCHEMA_CORE && !handle->count &&
            owner->core_handles[handle->target] == handle)
            owner->core_handles[handle->target] = NULL;
        owner->budget->used -= handle->charge;
        free(handle);
        vm_schema_owner_release(owner);
        handle = next;
    }
}

static VMSchemaStatus new_handle(VMSchemaOwner *owner, VMSchemaTypeKind kind, uint32_t target,
                                 VMSchemaHandle *const *arguments, size_t count, VMSchemaHandle *base,
                                 VMSchemaHandle **out)
{
    if (base && base->depth >= VM_SCHEMA_MAX_DEPTH) return SCHEMA_LIMIT;
    size_t depth = base ? base->depth + 1 : 1;
    for (size_t i = 0; i < count; i++) {
        if (arguments[i]->depth >= VM_SCHEMA_MAX_DEPTH) {
            return SCHEMA_LIMIT;
        }
        if (depth <= arguments[i]->depth) {
            depth = arguments[i]->depth + 1;
        }
    }
    size_t charge = sizeof(VMSchemaHandle) + count * sizeof(VMSchemaHandle *);
    VMSchemaBudget *budget = owner->budget;
    if (budget->closed) {
        return SCHEMA_CLOSED;
    }
    VMSchemaHandle **shared_slot = count ? NULL : kind == SCHEMA_CORE
        ? &owner->core_handles[target] : kind == SCHEMA_NOMINAL ? &owner->nominal_handles[target] : NULL;
    if (shared_slot && *shared_slot) {
        VMSchemaHandle *shared = *shared_slot;
        if (!vm_schema_handle_retain(shared)) return SCHEMA_LIMIT;
        *out = shared;
        return SCHEMA_OK;
    }
    if (!budget_fits(budget, charge) || owner->refs == SIZE_MAX) {
        return SCHEMA_LIMIT;
    }
    VMSchemaHandle *handle = malloc(charge);
    if (!handle) {
        return SCHEMA_NO_MEMORY;
    }
    *handle = (VMSchemaHandle){.refs = 1,
                               .charge = charge,
                               .depth = depth,
                               .owner = owner,
                               .kind = kind,
                               .target = target};
    owner->refs++;
    budget->used += charge;
    for (size_t i = 0; i < count; i++) {
        if (!vm_schema_handle_retain(arguments[i])) {
            vm_schema_handle_release(handle);
            return SCHEMA_LIMIT;
        }
        handle->arguments[handle->count++] = arguments[i];
    }
    if (base) {
        if (!vm_schema_handle_retain(base)) { vm_schema_handle_release(handle); return SCHEMA_LIMIT; }
        handle->guard_base = base;
    }
    if (kind == SCHEMA_NOMINAL) handle->enum_group = vm_schema_enum(owner, target);
    if (shared_slot) *shared_slot = handle;
    *out = handle;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_http_response_type(VMSchemaOwner *owner, VMSchemaHandle **out)
{
    if (!owner || !out) return SCHEMA_INVALID;
    *out = NULL;
    return new_handle(owner, SCHEMA_HOST, SCHEMA_HTTP_RESPONSE, NULL, 0, NULL, out);
}

VMSchemaStatus vm_schema_resolve(VMSchemaOwner *owner, uint32_t expression, uint32_t binder,
                                 VMSchemaHandle *const *arguments, size_t count,
                                 VMSchemaHandle **out)
{
    if (!out) {
        return SCHEMA_INVALID;
    }
    *out = NULL;
    if (!owner || expression >= owner->tables.type_count || (count && !arguments)) {
        return SCHEMA_INVALID;
    }
    if (owner->budget->closed) {
        return SCHEMA_CLOSED;
    }
    if (binder == VM_SCHEMA_CLOSED) {
        if (count) {
            return SCHEMA_INVALID;
        }
    } else if (binder >= owner->tables.binder_count || count != owner->tables.binders[binder]) {
        return SCHEMA_INVALID;
    }
    for (size_t i = 0; i < count; i++) {
        if (!arguments[i] || arguments[i]->owner != owner) {
            return SCHEMA_INVALID;
        }
    }
    return resolve_validated(owner, expression, binder, arguments, count, out);
}

static VMSchemaStatus resolve_validated(VMSchemaOwner *owner, uint32_t expression, uint32_t binder,
    VMSchemaHandle *const *arguments, size_t count, VMSchemaHandle **out)
{
    const VMSchemaType *root = &owner->tables.types[expression];
    /* Validated leaves have no handle dependencies. Keep the common path out of
     * shared scratch, after the same call and owner checks as compound types. */
    if (root->kind == SCHEMA_PARAMETER) {
        if (root->binder != binder || root->target >= count) {
            return SCHEMA_INVALID;
        }
        if (!vm_schema_handle_retain(arguments[root->target])) {
            return SCHEMA_LIMIT;
        }
        *out = arguments[root->target];
        return SCHEMA_OK;
    }
    if (root->kind != SCHEMA_GUARD && !root->argument_count) {
        return new_handle(owner, root->kind, root->target, NULL, 0, NULL, out);
    }
    VMSchemaHandle **slot = owner->closed_types[expression / 64] & (UINT64_C(1) << (expression % 64))
        ? &owner->root_handles[expression] : NULL;
    if (slot && *slot && vm_schema_handle_retain(*slot)) {
        *out = *slot;
        return SCHEMA_OK;
    }

    SchemaWorkspace *workspace = &owner->budget->workspace;
    size_t ordered = 0;
    VMSchemaStatus status =
        schema_graph_order(&owner->tables, NULL, owner, expression, workspace, &ordered);
    if (status != SCHEMA_OK) {
        return status;
    }
    VMSchemaHandle **resolved = workspace->resolution.resolved;
    /* Only the successfully resolved prefix owns references. Dependency order
     * writes every consumed slot before use, even after other workspace users. */
    size_t completed = 0;
    for (; completed < ordered; completed++) {
        uint32_t i = workspace->resolution.order[completed];
        const VMSchemaType *type = &owner->tables.types[i];
        if (type->kind == SCHEMA_PARAMETER) {
            if (type->binder != binder || type->target >= count) {
                status = SCHEMA_INVALID;
                break;
            }
            if (!vm_schema_handle_retain(arguments[type->target])) {
                status = SCHEMA_LIMIT;
                break;
            }
            resolved[i] = arguments[type->target];
        } else {
            VMSchemaHandle *children[VM_SCHEMA_MAX_ARITY + 1];
            for (size_t j = 0; j < type->argument_count; j++) {
                children[j] = resolved[owner->tables.arguments[type->argument_start + j]];
            }
            VMSchemaHandle *base = type->kind == SCHEMA_GUARD
                                       ? resolved[owner->guard_by_declaration[type->target]->base]
                                       : NULL;
            status = new_handle(owner, type->kind, type->target, children, type->argument_count,
                                base, &resolved[i]);
            if (status != SCHEMA_OK) {
                break;
            }
        }
    }
    if (status == SCHEMA_OK) {
        *out = resolved[expression];
        resolved[expression] = NULL;
    }
    for (size_t item = 0; item < completed; item++) {
        uint32_t i = workspace->resolution.order[item];
        vm_schema_handle_release(resolved[i]);
        resolved[i] = NULL;
    }
    if (status == SCHEMA_OK && slot) {
        /* Only a completed fresh root owns this slot; graph children never
         * consult or publish it. A failed retain may replace a saturated root. */
        (*out)->weak_slot = slot;
        *slot = *out;
    }
    return status;
}

VMSchemaOwner *vm_schema_handle_owner(const VMSchemaHandle *handle)
{
    return handle ? handle->owner : NULL;
}

VMSchemaTypeKind vm_schema_handle_kind(const VMSchemaHandle *handle)
{
    return handle ? handle->kind : SCHEMA_PARAMETER; /* Closed handles never have this kind. */
}

uint32_t vm_schema_handle_target(const VMSchemaHandle *handle)
{
    return handle ? handle->target : UINT32_MAX;
}

size_t vm_schema_handle_arity(const VMSchemaHandle *handle)
{
    return handle ? handle->count : 0;
}

VMSchemaHandle *vm_schema_handle_argument(const VMSchemaHandle *handle, size_t index)
{
    return handle && index < handle->count ? handle->arguments[index] : NULL;
}

static VMSchemaStatus handle_equal_work(const VMSchemaHandle *left, const VMSchemaHandle *right,
                                         bool *equal, size_t *work, size_t limit)
{
    if (!equal) {
        return SCHEMA_INVALID;
    }
    *equal = false;
    if (!left || !right) {
        return SCHEMA_INVALID;
    }

    SchemaPair *pairs = left->owner->budget->workspace.pairs;
    size_t count = 1;
    pairs[0] = (SchemaPair){left, right};
    for (size_t i = 0; i < count; i++) {
        if (*work >= limit) return SCHEMA_LIMIT;
        (*work)++;
        const VMSchemaHandle *a = pairs[i].left, *b = pairs[i].right;
        if (a == b) {
            continue;
        }
        if (a->owner != b->owner || a->kind != b->kind || a->target != b->target ||
            a->count != b->count) {
            return SCHEMA_OK;
        }
        for (size_t j = 0; j < a->count; j++) {
            const VMSchemaHandle *x = a->arguments[j], *y = b->arguments[j];
            if (x == y) {
                continue;
            }
            bool seen = false;
            for (size_t k = 0; k < count; k++) {
                if (*work >= limit) {
                    return SCHEMA_LIMIT;
                }
                (*work)++;
                if (pairs[k].left == x && pairs[k].right == y) {
                    seen = true;
                    break;
                }
            }
            if (!seen) {
                if (count == VM_SCHEMA_MAX_TYPES) {
                    return SCHEMA_LIMIT;
                }
                pairs[count++] = (SchemaPair){x, y};
            }
        }
    }
    *equal = true;
    return SCHEMA_OK;
}

VMSchemaStatus vm_schema_handle_equal(const VMSchemaHandle *left, const VMSchemaHandle *right,
                                      bool *equal)
{
    size_t work = 0;
    return handle_equal_work(left, right, equal, &work, VM_SCHEMA_MAX_COMPARE_WORK);
}

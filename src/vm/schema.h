#ifndef PANACKELTY_SCHEMA_H
#define PANACKELTY_SCHEMA_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Internal native schema metadata. This is not a wire format or source API.
 * All operations use the owning VM/service thread. Native inputs must supply
 * valid readable arrays and NUL-terminated strings; validation is not a C memory
 * safety boundary. Owners copy every input and expose only borrowed const data. */
typedef struct VMSchemaBudget VMSchemaBudget;
typedef struct VMSchemaOwner VMSchemaOwner;
typedef struct VMSchemaHandle VMSchemaHandle;
typedef struct VMSchemaCall VMSchemaCall;
typedef struct Value Value;

enum {
    VM_SCHEMA_MAX_DECLARATIONS = 256,
    VM_SCHEMA_MAX_TYPES = 4096,
    VM_SCHEMA_MAX_ARGUMENTS = 16384,
    VM_SCHEMA_MAX_FIELDS = 4096,
    VM_SCHEMA_MAX_BINDERS = 2048,
    VM_SCHEMA_MAX_FUNCTIONS = 4096,
    VM_SCHEMA_MAX_PARAMETERS = 16384,
    VM_SCHEMA_MAX_VARIANTS = 4096,
    VM_SCHEMA_MAX_PAYLOADS = 16384,
    VM_SCHEMA_MAX_ARITY = 64,
    VM_SCHEMA_MAX_DEPTH = 32,
    VM_SCHEMA_MAX_NAME = 1024,
    VM_SCHEMA_MAX_TEXT = 65536,
    VM_SCHEMA_MAX_COMPARE_WORK = 65536,
    VM_SCHEMA_MAX_VALUE_WORK = 65536,
    VM_SCHEMA_MAX_GUARD_NODES = 4096,
    VM_SCHEMA_MAX_GUARD_RULE = 64,
    VM_SCHEMA_MAX_GUARD_DIGITS = 256,
    VM_SCHEMA_GUARD_PRODUCT_LIMBS = 8192,
    VM_SCHEMA_GUARD_ARITHMETIC_LIMBS = 512
};

#define VM_SCHEMA_CLOSED UINT32_MAX

typedef enum {
    SCHEMA_OK,
    SCHEMA_INVALID,
    SCHEMA_LIMIT,
    SCHEMA_CLOSED,
    SCHEMA_NO_MEMORY
} VMSchemaStatus;

typedef enum { SCHEMA_STANDALONE, SCHEMA_MANIFEST, SCHEMA_TOOLCHAIN } VMSchemaPackage;

typedef enum {
    SCHEMA_CORE, SCHEMA_NOMINAL, SCHEMA_PARAMETER, SCHEMA_COLLECTION, SCHEMA_ENDPOINT, SCHEMA_CALLABLE, SCHEMA_STATE, SCHEMA_GUARD, SCHEMA_HOST, SCHEMA_SCOPED
} VMSchemaTypeKind;

/* v11 scoped families are not nominal records or legacy endpoints. */
typedef enum { SCHEMA_SCOPE, SCHEMA_TASK, SCHEMA_CHANNEL_CONTROL, SCHEMA_SENDER, SCHEMA_RECEIVER } VMSchemaScoped;

typedef enum { SCHEMA_HTTP_SERVER, SCHEMA_HTTP_CONNECTION, SCHEMA_HTTP_RESPONSE, SCHEMA_HTTP_STREAM, SCHEMA_SHA256_CONTEXT, SCHEMA_GZIP_DECODER, SCHEMA_DIRECTORY_STAGE } VMSchemaHost;

typedef enum { SCHEMA_ARRAY, SCHEMA_MAP, SCHEMA_SET } VMSchemaCollection;

typedef enum {
    SCHEMA_NAT,
    SCHEMA_INT,
    SCHEMA_DEC,
    SCHEMA_RAT,
    SCHEMA_BOOL,
    SCHEMA_STR,
    SCHEMA_BYTES,
    SCHEMA_PATH,
    SCHEMA_UNIT,
    SCHEMA_DURATION,
    SCHEMA_INSTANT,
    SCHEMA_RANGE,
    SCHEMA_VOID
} VMSchemaCore;

/* State target is zero with one invariant payload argument.
 * Callable target is a VMSchemaEffect; arguments are parameters then result
 * (one through 65 slots). Callable contracts carry no executable authority.
 * Endpoint target is zero and has one payload argument; it carries no authority.
 * Core target is a VMSchemaCore; collection target is a VMSchemaCollection
 * (Array/Set take one argument, Map takes key then value); nominal target is a declaration index;
 * parameter target is an index in binder. Only parameters may name a binder.
 * Nominal and collection argument references must precede this expression in the type table.
 * This bounds expression traversal without prohibiting recursive declarations. */
typedef struct {
    VMSchemaTypeKind kind;
    uint32_t target, binder, argument_start, argument_count;
} VMSchemaType;

typedef struct {
    const char *name;
    uint32_t type;
} VMSchemaField;

typedef struct {
    VMSchemaPackage package;
    const char *package_name, *package_version, *module, *name;
    uint32_t binder, field_start, field_count;
    bool opaque;
} VMSchemaRecord;

typedef struct {
    const VMSchemaRecord *records;
    size_t record_count;
    const VMSchemaType *types;
    size_t type_count;
    const uint32_t *arguments;
    size_t argument_count;
    const VMSchemaField *fields;
    size_t field_count;
    const uint32_t *binders; /* Ordered generic arities, including zero. */
    size_t binder_count;
} VMSchemaInput;

typedef enum { SCHEMA_IMPURE, SCHEMA_PURE, SCHEMA_ASYNC } VMSchemaEffect;

/* Contracts are ordered by executable function index. Each owns a distinct
 * binder, including non-generic functions, separate from declaration binders.
 * Parameter/result indexes refer to this owner's type-expression table.
 * A contract describes a signature; it does not grant typed entry permission. */
typedef struct {
    uint32_t function, binder, parameter_start, parameter_count, result;
    VMSchemaEffect effect;
} VMSchemaFunction;

typedef struct {
    const VMSchemaFunction *functions;
    size_t function_count;
    const uint32_t *parameters;
    size_t parameter_count;
} VMSchemaFunctions;

/* Enum groups identify nominal declarations whose record-field slice is empty.
 * Groups are ordered by declaration index and partition the variant table in
 * order; an empty group describes an uninhabited enum, not an empty record. */
typedef struct {
    uint32_t declaration, variant_start, variant_count;
} VMSchemaEnum;
typedef struct {
    const char *name;
    uint32_t payload_start, payload_count;
} VMSchemaVariant;
typedef struct {
    const VMSchemaEnum *enums;
    size_t enum_count;
    const VMSchemaVariant *variants;
    size_t variant_count;
    const uint32_t *payloads;
    size_t payload_count;
} VMSchemaVariants;

/* Declarative refinements: Boolean node references are local predecessors;
 * field-comparison operands are direct record field indexes. The final node is
 * the root. Numeric/length literals are canonical signed/natural decimal.
 * Guard declarations have zero fields and a closed supported scalar, collection
 * or concrete record base. Handles retain that base privately, preserving zero
 * public type arguments and allocation-free checks after budget closure. */
typedef enum { GUARD_LT, GUARD_LE, GUARD_GT, GUARD_GE, GUARD_EQ, GUARD_NE,
               GUARD_AND, GUARD_OR, GUARD_NOT, GUARD_LEN_GE, GUARD_LEN_LE,
               GUARD_NON_BLANK, GUARD_CONTROL_FREE, GUARD_FIELD_LT, GUARD_FIELD_LE,
               GUARD_CANDIDATE, GUARD_NAT_LITERAL, GUARD_NEG, GUARD_ADD, GUARD_SUB, GUARD_MUL,
               GUARD_DIV, GUARD_MOD, GUARD_TERM_LT, GUARD_TERM_LE, GUARD_TERM_GT, GUARD_TERM_GE,
               GUARD_TERM_EQ, GUARD_TERM_NE, GUARD_BOOL, GUARD_DEC_LITERAL } VMSchemaGuardOp;
typedef struct { uint32_t declaration, base, node_start, node_count; } VMSchemaGuard;
typedef struct { VMSchemaGuardOp op; uint32_t left, right; const char *literal; } VMSchemaGuardNode;
typedef struct {
    const VMSchemaGuard *guards; size_t guard_count;
    const VMSchemaGuardNode *nodes; size_t node_count;
} VMSchemaGuards;

/* One fixed-size budget controller, retained by every live schema owner.
 * used counts the exact requested owner allocation sizes, including all names,
 * arrays and alignment padding. The controller includes one reusable heap
 * workspace (64 KiB on 64-bit hosts), outside used as fixed host overhead.
 * Validation, resolution and comparison reuse it synchronously on the owning
 * thread; these operations are not reentrant. There are no user callbacks.
 * Closing rejects new owners while preserving existing owners and charges. */
VMSchemaBudget *vm_schema_budget_create(size_t limit);
void vm_schema_budget_close(VMSchemaBudget *budget);
void vm_schema_budget_release(VMSchemaBudget *budget);
size_t vm_schema_budget_used(const VMSchemaBudget *budget);

/* Validate declaration identity, expression shape/arity/binders, record field
 * scopes, UTF-8, depth and limits. This does not establish data eligibility,
 * runtime value validity or guard obligations. The basic constructor supplies no
 * function contracts; use the extended constructor to validate those together. */
VMSchemaOwner *vm_schema_owner_create(VMSchemaBudget *budget, const VMSchemaInput *input,
                                      VMSchemaStatus *status);
/* Atomically validate and copy schema and function metadata into one allocation.
 * NULL functions means no contracts. Function indexes/effects are structurally
 * checked here; matching the actual executable table is a separate verifier step. */
VMSchemaOwner *vm_schema_owner_create_with_functions(VMSchemaBudget *budget,
    const VMSchemaInput *input, const VMSchemaFunctions *functions, VMSchemaStatus *status);
/* NULL optional tables mean no function contracts/enum groups. All declaration,
 * field and variant names share the aggregate text limit and one owner charge. */
VMSchemaOwner *vm_schema_owner_create_full(VMSchemaBudget *budget, const VMSchemaInput *input,
    const VMSchemaFunctions *functions, const VMSchemaVariants *variants, VMSchemaStatus *status);
VMSchemaOwner *vm_schema_owner_create_guarded(VMSchemaBudget *budget, const VMSchemaInput *input,
    const VMSchemaFunctions *functions, const VMSchemaVariants *variants,
    const VMSchemaGuards *guards, VMSchemaStatus *status);
const VMSchemaGuard *vm_schema_guard(const VMSchemaOwner *owner, uint32_t declaration);
bool vm_schema_owner_retain(VMSchemaOwner *owner);
void vm_schema_owner_release(VMSchemaOwner *owner);
size_t vm_schema_owner_charge(const VMSchemaOwner *owner);
const VMSchemaRecord *vm_schema_record(const VMSchemaOwner *owner, size_t index);
const VMSchemaType *vm_schema_type(const VMSchemaOwner *owner, size_t index);
const VMSchemaField *vm_schema_field(const VMSchemaOwner *owner, size_t index);
bool vm_schema_argument(const VMSchemaOwner *owner, size_t index, uint32_t *type);
/* Borrowed entry by contract-table position, not by executable function index. */
const VMSchemaFunction *vm_schema_function(const VMSchemaOwner *owner, size_t index);
bool vm_schema_parameter(const VMSchemaOwner *owner, size_t index, uint32_t *type);
bool vm_schema_binder(const VMSchemaOwner *owner, size_t index, uint32_t *arity);
/* Enum lookup uses a nominal declaration index. Variant/payload lookups use
 * positions in their respective tables. All returned metadata is borrowed. */
const VMSchemaEnum *vm_schema_enum(const VMSchemaOwner *owner, uint32_t declaration);
const VMSchemaVariant *vm_schema_variant(const VMSchemaOwner *owner, size_t index);
bool vm_schema_payload(const VMSchemaOwner *owner, size_t index, uint32_t *type);
/* Resolve a payload in a closed nominal enum's own generic environment. Variant
 * and payload positions here are local to the enum and variant respectively.
 * Returns an owned handle, or clears out on failure. Does not validate a value. */
VMSchemaStatus vm_schema_variant_payload(VMSchemaHandle *type, size_t variant,
                                       size_t payload, VMSchemaHandle **out);
/* Resolve a record-local field in the closed record's own generic environment.
 * Enum handles are not records. Returns an owned handle; failure clears out. */
VMSchemaStatus vm_schema_record_field(VMSchemaHandle *type, size_t field,
                                    VMSchemaHandle **out);
/* Representation check for an existing, valid VM scalar value. Int accepts Nat
 * without converting it; other core types require their own runtime kind.
 * NULL and non-core schemas reject. No allocation, retention, conversion or
 * nominal authority is created. Native callers must uphold Value invariants. */
bool vm_schema_scalar_accepts(const VMSchemaHandle *type, const Value *value);
/* Read-only structural check of core types and Array/Map/Set combinations,
 * including refinements whose underlying bases stay in that structural subset.
 * Unsupported schemas (including nominal types inside empty collections) return
 * INVALID; supported value mismatches return OK with matches=false. Work counts
 * schema and value visits, including repeated aliases, and is bounded. No
 * allocation, conversion or identity stamp. Valid native Value invariants apply. */
VMSchemaStatus vm_schema_structural_check(const VMSchemaHandle *type,
                                         const Value *value, bool *matches);
/* Check ordered construction inputs against a record/variant's member contracts.
 * Exact arity is required. Core/collection members and directly stored checked
 * records/variants are supported, including checked nominal children in collections.
 * Ordinary records cannot acquire identity through this check. Temporary resolved
 * schemas share the owner's quota and are released on every path; a closed
 * budget rejects even empty inputs. One traversal-work limit covers all members,
 * including nominal handle-pair visits and comparison-workspace lookups.
 * Values are borrowed, never retagged. Success grants no nominal authority and
 * does not validate an existing record/variant's identity or guards. */
VMSchemaStatus vm_schema_record_fields_check(VMSchemaHandle *type, Value *const *fields,
                                            size_t count, bool *matches);
VMSchemaStatus vm_schema_variant_payloads_check(VMSchemaHandle *type, size_t variant,
                                               Value *const *payloads, size_t count, bool *matches);
/* Typed execution profile: core values, checked record/enum identities and recursively
 * checked endpoint/callable/State stamps, Array/Map/Set contents and declarative
 * guard obligations, with bounded depth and shared traversal work.
 * No implicit nominal conversion or structural adoption of ordinary records. */
/* Snapshot admission shares one VM_SCHEMA_MAX_VALUE_WORK counter across the
 * root and all stored nominal members; initialise work to zero. */
VMSchemaStatus vm_schema_runtime_check_work(const VMSchemaHandle *type, const Value *value,
                                           bool *matches, size_t *work);
VMSchemaStatus vm_schema_nominal_members_check_work(VMSchemaHandle *type, const Value *value,
                                                    size_t variant, bool *matches, size_t *work);
VMSchemaStatus vm_schema_snapshot_copy_work(VMSchemaHandle *type, bool is_variant, size_t variant,
    Value *const *values, size_t count, Value **out, size_t *work);
VMSchemaStatus vm_schema_runtime_check(const VMSchemaHandle *type, const Value *value, bool *matches);
VMSchemaStatus vm_schema_record_create(VMSchemaHandle *type, Value *const *fields,
                                     size_t count, Value **out);
/* Variant indexes are local to the enum. Construction checks all payloads before
 * publishing an owned value; matching requires exact loaded-universe identity. */
VMSchemaStatus vm_schema_variant_create(VMSchemaHandle *type, size_t variant,
                                      Value *const *payloads, size_t count, Value **out);
VMSchemaStatus vm_schema_variant_match(const VMSchemaHandle *type, size_t variant,
                                     const Value *value, bool *matches);
/* Immutable core/record/variant/collection conversion within one owner. Only Nat-to-Int,
 * same-declaration generic widening, same-kind collection widening and PureFn-to-Fn
 * with invariant parameter/result slots are supported.
 * New record views retain target
 * identities; source aliases and numeric representation remain unchanged. One work
 * allowance and a 32-level stored-value depth bound cover the whole conversion.
 * Failure clears out and releases partial values/handles; inputs are borrowed. */
VMSchemaStatus vm_schema_convert(VMSchemaHandle *source, VMSchemaHandle *target,
                                 const Value *value, Value **out);
/* State cells retain one invariant closed payload contract. The payload must
 * also satisfy the existing immutable-data admission rules. */
VMSchemaStatus vm_schema_state_create(VMSchemaHandle *, Value *initial, Value **out);
/* Trusted native owner only. Metadata alone never validates live service authority. */
/* Allocate a fresh empty opaque shell Value; native HTTP code initializes its
 * backing state before publication. This never adopts an existing raw value. */
VMSchemaStatus vm_schema_http_response_type(VMSchemaOwner *owner, VMSchemaHandle **out);
VMSchemaStatus vm_schema_host_create(VMSchemaHandle *type, Value **out);
/* Native mint only; no bytecode constructor. Scope has zero type arguments;
 * Task has invariant success/error arguments. IDs carry no native pointers. */
VMSchemaStatus vm_schema_scoped_create(VMSchemaHandle *, uint64_t owner,
    size_t slot, uint64_t generation, Value **);
VMSchemaStatus vm_schema_endpoint_create(VMSchemaHandle *, uint64_t service,
    uint64_t generation, size_t queue, Value **out);
/* Value destruction only: drops its charged header and retained type. */
void vm_schema_value_release(VMSchemaHandle *type);

/* Resolve an expression into a closed internal type handle. A hidden environment
 * belongs to one binder and this owner; foreign handles or missing arguments
 * reject. Handles retain their owner and children, including after Program and
 * host-budget release. Instantiations are charged to the same closed budget.
 * There is no cache: separately resolved equivalent handles need not be pointer
 * identical. Failure releases all partial instantiations and leaves out NULL. */
VMSchemaStatus vm_schema_resolve(VMSchemaOwner *owner, uint32_t expression, uint32_t binder,
                                 VMSchemaHandle *const *arguments, size_t count,
                                 VMSchemaHandle **out);
/* Named callable construction checks a non-generic function contract. Values own
 * the target name and retain their contract, never a pointer into Program. The
 * native caller supplies the executable name for that function index; invocation
 * independently checks its actual target. Expression checks require exact effect;
 * closed contract checks also accept the explicit PureFn-to-Fn widening. */
bool vm_schema_callable_expression(const VMSchemaOwner *, uint32_t expression, uint32_t function);
bool vm_schema_callable_contract(const VMSchemaHandle *, uint32_t function);
/* Captures occupy the leading body parameters. Generic expressions are in the
 * enclosing binder; the retained closed call supplies the body's environment.
 * Expression checks substitute the explicit generic expressions exactly. Closed
 * contract checks permit only the established PureFn-to-Fn effect widening.
 * Creation checks capture types and the existing resource-free capture graph,
 * then retains values and call atomically. It owns no executable Program pointer. */
bool vm_schema_closure_expression(const VMSchemaOwner *, uint32_t expression, uint32_t function,
    size_t captures, const uint32_t *generics, size_t generic_count);
bool vm_schema_closure_contract(const VMSchemaHandle *, const VMSchemaCall *, size_t captures);
VMSchemaStatus vm_schema_closure_create(VMSchemaHandle *, VMSchemaCall *, const char *name,
    Value *const *captures, size_t capture_count, Value **out);
VMSchemaStatus vm_schema_callable_create(VMSchemaHandle *, uint32_t function,
                                         const char *name, Value **out);
/* Closed contract graph, including unused variants and empty containers.
 * Callables, endpoints and State are excluded. Bounded scratch space is owner-local. */
/* Scoped transfers permit capability contracts; the snapshot traversal still
 * checks every capability against its owning scope. */
bool vm_schema_scoped_snapshot_eligible(const VMSchemaHandle *type);
bool vm_schema_channel_snapshot_eligible(const VMSchemaHandle *type);
bool vm_schema_snapshot_eligible(const VMSchemaHandle *);
bool vm_schema_handle_retain(VMSchemaHandle *handle);
void vm_schema_handle_release(VMSchemaHandle *handle);
VMSchemaOwner *vm_schema_handle_owner(const VMSchemaHandle *handle);
VMSchemaTypeKind vm_schema_handle_kind(const VMSchemaHandle *handle);
uint32_t vm_schema_handle_target(const VMSchemaHandle *handle);
size_t vm_schema_handle_arity(const VMSchemaHandle *handle);
VMSchemaHandle *vm_schema_handle_argument(const VMSchemaHandle *handle, size_t index);
/* Bounded structural comparison, scoped to this artifact universe. */
VMSchemaStatus vm_schema_handle_equal(const VMSchemaHandle *left, const VMSchemaHandle *right,
                                      bool *equal);

/* Internal hidden call environment, distinct from ordinary source arguments.
 * Looks up the executable function index (not the contract-table position),
 * copies/retains the exact generic environment, and resolves all parameter/result
 * contracts atomically. Every allocation is charged to the owner's budget.
 * This describes required types; it does not validate actual values or grant
 * execution permission. Borrowed getters remain valid while call is retained. */
VMSchemaStatus vm_schema_call_create(VMSchemaOwner *owner, uint32_t function,
    VMSchemaHandle *const *arguments, size_t count, VMSchemaCall **out);
/* A verified execution may keep returned nongeneric calls until advance
 * stops. The program keeps the owner alive. Pair each successful begin
 * with end, even on error. A nested advance cannot take over the budget. */
bool vm_schema_calls_begin(VMSchemaOwner *owner);
void vm_schema_calls_end(VMSchemaOwner *owner);
void vm_schema_call_finish(VMSchemaCall *call);
bool vm_schema_call_retain(VMSchemaCall *call);
void vm_schema_call_release(VMSchemaCall *call);
const VMSchemaFunction *vm_schema_call_function(const VMSchemaCall *call);
VMSchemaHandle *vm_schema_call_generic(const VMSchemaCall *call, size_t index);
VMSchemaHandle *vm_schema_call_parameter(const VMSchemaCall *call, size_t index);
VMSchemaHandle *vm_schema_call_result(const VMSchemaCall *call);
VMSchemaStatus vm_schema_call_variant_match(VMSchemaCall *call, uint32_t expression,
                                            size_t variant, const Value *value, bool *matches);
VMSchemaStatus vm_schema_call_resolve(VMSchemaCall *call, uint32_t expression,
                                    VMSchemaHandle **out);

#endif

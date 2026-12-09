#include "typed_native.h"
#include "value.h"
#include <string.h>

int typed_native_result_id(const char *name)
{
    if (!name) return -1;
    static const char *const names[] = {"path_to_text", "path_append", "path_filename", "duration_from_seconds", "path_from_text", "path_from_native"};
    for (int i = 0; i < TYPED_NATIVE_RESULT_COUNT; i++) if (!strcmp(name, names[i])) return i;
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
    return value && value->kind == V_VARIANT && !value->schema_type &&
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
        !strcmp(name, "worker_send_value_async") || !strcmp(name, "worker_receive_value_async"));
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

static bool worker_result_type(VMSchemaHandle *type)
{
    static const char *const names[] = {"Ok", "Error"};
    if (!type || vm_schema_handle_kind(type) != SCHEMA_NOMINAL || vm_schema_handle_arity(type) != 2 ||
        !enum_contract(vm_schema_handle_owner(type), vm_schema_handle_target(type), "Result", 2,
                       names, 2, false, true)) return false;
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

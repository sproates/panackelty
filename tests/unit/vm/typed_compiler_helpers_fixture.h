#ifndef PANACKELTY_TYPED_COMPILER_HELPERS_FIXTURE_H
#define PANACKELTY_TYPED_COMPILER_HELPERS_FIXTURE_H
#include "typed_native.h"
#include "verify.h"
#include <string.h>

enum { CH_NAT, CH_STR, CH_BYTES, CH_BOOL, CH_VOID, CH_UNIT, CH_ARRAY, CH_RECORD, CH_TYPE_COUNT };
typedef struct {
    Program program;
    Function functions[2];
    Instruction main[2], code[4];
    char *parameters[2];
    uint32_t arguments[2];
    VMSchemaBudget *budget;
    VMSchemaHandle *types[CH_TYPE_COUNT];
} TypedCompilerHelpersFixture;

static void typed_compiler_helpers_fixture_destroy(TypedCompilerHelpersFixture *f)
{
    for (size_t i = 0; i < CH_TYPE_COUNT; i++) vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner);
    vm_schema_budget_release(f->budget);
}

static bool typed_compiler_helpers_fixture_init(TypedCompilerHelpersFixture *f,
                                               const char *operation, uint32_t printed, size_t limit)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_BYTES, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_BOOL, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_VOID, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_UNIT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0}
    };
    uint32_t argument = CH_NAT, binders[] = {0, 0, 0};
    VMSchemaField field = {"value", CH_NAT};
    VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "fixture.panack", "Box", 2, 0, 1, false};
    VMSchemaInput input = {&record, 1, types, CH_TYPE_COUNT, &argument, 1, &field, 1, binders, 3};
    int op = typed_host_native(operation);
    if (op < 77 || op >= 85) return false;
    size_t count = op == 80 ? 2 : 1;
    uint32_t parameters[] = {op == 84 ? CH_NAT : op == 82 || op == 83 ? printed : CH_STR, CH_BYTES};
    uint32_t result = op == 77 || op == 78 ? CH_STR : op == 79 ? CH_BYTES : op == 81 ? CH_BOOL : CH_VOID;
    VMSchemaFunction contracts[] = {
        {0, 0, 0, 0, CH_VOID, SCHEMA_PURE},
        {1, 1, 0, (uint32_t)count, result, SCHEMA_IMPURE}
    };
    VMSchemaFunctions functions = {contracts, 2, parameters, count};
    f->budget = vm_schema_budget_create(limit);
    if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner = vm_schema_owner_create_full(f->budget, &input, &functions, NULL, &status);
    if (!f->program.schema_owner) return false;
    for (size_t i = 0; i < CH_TYPE_COUNT; i++) {
        if (vm_schema_resolve(f->program.schema_owner, (uint32_t)i, VM_SCHEMA_CLOSED,
                              NULL, 0, &f->types[i]) != SCHEMA_OK) return false;
    }
    f->main[0] = (Instruction){.op = OP_CONST, .constant = {.tag = 5}};
    f->main[1] = (Instruction){.op = OP_RETURN};
    f->functions[0] = (Function){.name = "main", .pure = true, .ins = f->main, .ins_count = 2};
    static char *names[] = {"a", "b"};
    for (size_t i = 0; i < count; i++) {
        f->parameters[i] = names[i];
        f->arguments[i] = parameters[i];
        f->code[i] = (Instruction){.op = OP_LOAD, .name = names[i]};
    }
    f->code[count] = (Instruction){.op = OP_TYPED_HOST_CALL, .name = (char *)operation,
        .arity = (uint8_t)count, .count = count, .type_arguments = f->arguments, .target = result};
    f->code[count + 1] = (Instruction){.op = OP_RETURN};
    f->functions[1] = (Function){.name = "operation", .params = f->parameters,
        .param_count = (uint8_t)count, .ins = f->code, .ins_count = count + 2};
    f->program.functions = f->functions;
    f->program.count = 2;
    f->program.typed_version = 10;
    const char *error = NULL;
    return verify(&f->program, &error);
}
#endif

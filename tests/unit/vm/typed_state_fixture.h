#ifndef PANACKELTY_TYPED_STATE_FIXTURE_H
#define PANACKELTY_TYPED_STATE_FIXTURE_H
#include "vm.h"
#include "verify.h"
#include "state.h"
#include <string.h>

typedef struct {
    Program program;
    Function functions[4];
    Instruction create[3], read[3], transform[2], update[4];
    char *cell_parameter[1], *value_parameter[1], *update_parameters[2];
    VMSchemaBudget *budget;
    VMSchemaHandle *cell, *pure, *array, *nested, *other, *ordinary, *choice, *choice_cell;
} TypedStateFixture;

static void typed_state_fixture_destroy(TypedStateFixture *f)
{
    vm_schema_handle_release(f->cell); vm_schema_handle_release(f->pure);
    vm_schema_handle_release(f->array); vm_schema_handle_release(f->nested);
    vm_schema_handle_release(f->other); vm_schema_handle_release(f->ordinary);
    vm_schema_handle_release(f->choice); vm_schema_handle_release(f->choice_cell);
    vm_schema_owner_release(f->program.schema_owner); vm_schema_budget_release(f->budget);
}

static bool typed_state_fixture_init_limit(TypedStateFixture *f, size_t limit)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 0, 2},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 2, 1},
        {SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 3, 1},
        {SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 4, 1},
        {SCHEMA_CALLABLE, SCHEMA_IMPURE, VM_SCHEMA_CLOSED, 0, 2},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 5, 1}};
    uint32_t arguments[] = {0, 0, 2, 4, 1, 8}, binders[] = {0, 0, 0, 0, 0};
    VMSchemaRecord record = {SCHEMA_STANDALONE, "", "", "fixture", "Choice", 4, 0, 0, false};
    VMSchemaInput input = {&record, 1, types, 10, arguments, 6, NULL, 0, binders, 5};
    VMSchemaEnum group = {0, 0, 2};
    VMSchemaVariant variants[] = {{"None", 0, 0}, {"Some", 0, 1}};
    uint32_t payload = 2;
    VMSchemaVariants choices = {&group, 1, variants, 2, &payload, 1};
    VMSchemaFunction contracts[] = {{0, 0, 0, 0, 2, SCHEMA_IMPURE},
        {1, 1, 0, 1, 0, SCHEMA_ASYNC}, {2, 2, 1, 1, 0, SCHEMA_PURE},
        {3, 3, 2, 2, 0, SCHEMA_ASYNC}};
    uint32_t parameters[] = {2, 0, 2, 3};
    VMSchemaFunctions functions = {contracts, 4, parameters, 4};
    f->budget = vm_schema_budget_create(limit); if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner = vm_schema_owner_create_full(f->budget, &input, &functions, &choices, &status);
    if (!f->program.schema_owner) return false;
    VMSchemaHandle **handles[] = {&f->cell, &f->pure, &f->array, &f->nested, &f->other, &f->ordinary, &f->choice, &f->choice_cell};
    uint32_t expressions[] = {2, 3, 4, 5, 6, 7, 8, 9};
    for (size_t i = 0; i < 8; i++)
        if (vm_schema_resolve(f->program.schema_owner, expressions[i], VM_SCHEMA_CLOSED,
                              NULL, 0, handles[i]) != SCHEMA_OK) return false;
    f->cell_parameter[0] = "cell"; f->value_parameter[0] = "value";
    f->update_parameters[0] = "cell"; f->update_parameters[1] = "transform";
    f->create[0] = (Instruction){.op = OP_CONST}; /* Nat zero. */
    f->create[1] = (Instruction){.op = OP_TYPED_STATE_CREATE, .name = "state_create", .arity = 1, .target = 2};
    f->create[2] = (Instruction){.op = OP_RETURN};
    f->read[0] = (Instruction){.op = OP_LOAD, .name = "cell"};
    f->read[1] = (Instruction){.op = OP_AWAIT_CALL, .name = "state_read_async", .arity = 1};
    f->read[2] = (Instruction){.op = OP_RETURN};
    f->transform[0] = (Instruction){.op = OP_LOAD, .name = "value"};
    f->transform[1] = (Instruction){.op = OP_RETURN};
    f->update[0] = f->read[0];
    f->update[1] = (Instruction){.op = OP_LOAD, .name = "transform"};
    f->update[2] = (Instruction){.op = OP_AWAIT_CALL, .name = "state_update_async", .arity = 2};
    f->update[3] = (Instruction){.op = OP_RETURN};
    f->functions[0] = (Function){.name = "main", .ins = f->create, .ins_count = 3};
    f->functions[1] = (Function){.name = "read", .is_async = true, .params = f->cell_parameter,
        .param_count = 1, .ins = f->read, .ins_count = 3};
    f->functions[2] = (Function){.name = "transform", .pure = true, .params = f->value_parameter,
        .param_count = 1, .ins = f->transform, .ins_count = 2};
    f->functions[3] = (Function){.name = "update", .is_async = true, .params = f->update_parameters,
        .param_count = 2, .ins = f->update, .ins_count = 4};
    f->program.functions = f->functions; f->program.count = 4; f->program.typed_version = 10;
    const char *error = NULL;
    return verify(&f->program, &error);
}
static bool typed_state_fixture_init(TypedStateFixture *f)
{
    return typed_state_fixture_init_limit(f, SIZE_MAX);
}
#endif

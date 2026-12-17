#ifndef PANACKELTY_TYPED_GUARD_FIXTURE_H
#define PANACKELTY_TYPED_GUARD_FIXTURE_H
#include "vm.h"
#include "verify.h"
#include "state.h"
#include <string.h>

typedef struct {
    Program program;
    Function functions[3];
    Instruction main[2], transform[2], update[4];
    char *parameter[1], *update_parameters[2];
    uint32_t literal;
    VMSchemaBudget *budget;
    VMSchemaHandle *nat, *integer, *range, *array, *box, *state, *callback, *other;
} TypedGuardFixture;

static void typed_guard_fixture_destroy(TypedGuardFixture *f)
{
    vm_schema_handle_release(f->nat); vm_schema_handle_release(f->integer);
    vm_schema_handle_release(f->range); vm_schema_handle_release(f->array);
    vm_schema_handle_release(f->box); vm_schema_handle_release(f->state);
    vm_schema_handle_release(f->callback); vm_schema_handle_release(f->other);
    vm_schema_owner_release(f->program.schema_owner); vm_schema_budget_release(f->budget);
}

static bool typed_guard_fixture_init_limit(TypedGuardFixture *f, size_t limit)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_INT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_GUARD, 0, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_STATE, 0, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 0, 2},
        {SCHEMA_GUARD, 1, VM_SCHEMA_CLOSED, 0, 0}};
    uint32_t arguments[] = {2, 2}, binders[] = {0, 0, 0, 0, 0, 0};
    VMSchemaField field = {"value", 2};
    VMSchemaRecord records[] = {
        {SCHEMA_STANDALONE, "", "", "fixture", "Small", 0, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "fixture", "NotSeven", 1, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "fixture", "Box", 2, 0, 1, false}};
    VMSchemaInput input = {records, 3, types, 8, arguments, 2, &field, 1, binders, 6};
    VMSchemaGuard guards[] = {{0, 0, 0, 3}, {1, 1, 3, 2}};
    VMSchemaGuardNode nodes[] = {{GUARD_GE, 0, 0, "1"}, {GUARD_LE, 0, 0, "10"},
        {GUARD_AND, 0, 1, ""}, {GUARD_EQ, 0, 0, "7"}, {GUARD_NOT, 0, 0, ""}};
    VMSchemaGuards predicates = {guards, 2, nodes, 5};
    VMSchemaFunction contracts[] = {{0, 3, 0, 0, 2, SCHEMA_PURE},
        {1, 4, 0, 1, 2, SCHEMA_PURE}, {2, 5, 1, 2, 2, SCHEMA_ASYNC}};
    uint32_t parameters[] = {2, 5, 6};
    VMSchemaFunctions functions = {contracts, 3, parameters, 3};
    f->budget = vm_schema_budget_create(limit); if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner = vm_schema_owner_create_guarded(f->budget, &input, &functions, NULL, &predicates, &status);
    if (!f->program.schema_owner) return false;
    VMSchemaHandle **handles[] = {&f->nat, &f->integer, &f->range, &f->array, &f->box, &f->state, &f->callback, &f->other};
    for (size_t i = 0; i < 8; i++)
        if (vm_schema_resolve(f->program.schema_owner, (uint32_t)i, VM_SCHEMA_CLOSED,
                              NULL, 0, handles[i]) != SCHEMA_OK) return false;
    f->literal = 7;
    f->main[0] = (Instruction){.op = OP_CONST, .constant = {.number = {1, 1, &f->literal}}};
    f->main[1] = (Instruction){.op = OP_RETURN};
    f->parameter[0] = "value"; f->update_parameters[0] = "cell"; f->update_parameters[1] = "transform";
    f->transform[0] = (Instruction){.op = OP_LOAD, .name = "value"};
    f->transform[1] = (Instruction){.op = OP_RETURN};
    f->update[0] = (Instruction){.op = OP_LOAD, .name = "cell"};
    f->update[1] = (Instruction){.op = OP_LOAD, .name = "transform"};
    f->update[2] = (Instruction){.op = OP_AWAIT_CALL, .name = "state_update_async", .arity = 2};
    f->update[3] = (Instruction){.op = OP_RETURN};
    f->functions[0] = (Function){.name = "main", .pure = true, .ins = f->main, .ins_count = 2};
    f->functions[1] = (Function){.name = "transform", .pure = true, .params = f->parameter,
        .param_count = 1, .ins = f->transform, .ins_count = 2};
    f->functions[2] = (Function){.name = "update", .is_async = true, .params = f->update_parameters,
        .param_count = 2, .ins = f->update, .ins_count = 4};
    f->program.functions = f->functions; f->program.count = 3; f->program.typed_version = 10;
    const char *error = NULL;
    return verify(&f->program, &error);
}
static bool typed_guard_fixture_init(TypedGuardFixture *f)
{
    return typed_guard_fixture_init_limit(f, SIZE_MAX);
}
#endif

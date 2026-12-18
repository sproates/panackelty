#ifndef PANACKELTY_TYPED_CALLABLE_FIXTURE_H
#define PANACKELTY_TYPED_CALLABLE_FIXTURE_H
#include "vm.h"
#include "verify.h"
#include <string.h>

/* A self-contained owner: callable slots, empty callable containers and five
 * non-generic source functions. No pointer in an escaped value refers here. */
typedef struct {
    Program program;
    Function functions[5];
    Instruction main_code[2], identity_code[2], run_code[4];
    char *identity_parameters[1], *run_parameters[2];
    VMSchemaBudget *budget;
    VMSchemaHandle *pure, *ordinary, *async, *array, *option, *wrong, *endpoint_array, *endpoint_option, *fixed_callable, *fixed_endpoint;
} TypedCallableFixture;

static void typed_callable_fixture_destroy(TypedCallableFixture *f)
{
    vm_schema_handle_release(f->pure); vm_schema_handle_release(f->ordinary);
    vm_schema_handle_release(f->async); vm_schema_handle_release(f->array);
    vm_schema_handle_release(f->option); vm_schema_handle_release(f->wrong);
    vm_schema_handle_release(f->endpoint_array); vm_schema_handle_release(f->endpoint_option);
    vm_schema_handle_release(f->fixed_callable); vm_schema_handle_release(f->fixed_endpoint);
    vm_schema_owner_release(f->program.schema_owner);
    vm_schema_budget_release(f->budget);
}

static bool typed_callable_fixture_init_limit(TypedCallableFixture *f, size_t limit)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 0, 2},
        {SCHEMA_CALLABLE, SCHEMA_IMPURE, VM_SCHEMA_CLOSED, 0, 2},
        {SCHEMA_CALLABLE, SCHEMA_ASYNC, VM_SCHEMA_CLOSED, 0, 2},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 2, 1},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 2, 1},
        {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 3, 2},
        {SCHEMA_PARAMETER, 0, 0, 0, 0},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 5, 1},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 6, 1},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 6, 1},
        {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 0, 0}};
    uint32_t arguments[] = {0, 0, 2, 0, 1, 0, 9}, binders[] = {1, 0, 0, 0, 0, 0, 0, 0};
    VMSchemaRecord records[] = {
        {SCHEMA_STANDALONE, "", "", "fixture", "Option", 0, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "fixture", "CallbackChoice", 6, 0, 0, false},
        {SCHEMA_STANDALONE, "", "", "fixture", "EndpointChoice", 7, 0, 0, false}};
    VMSchemaInput input = {records, 3, types, 14, arguments, 7, NULL, 0, binders, 8};
    VMSchemaEnum groups[] = {{0, 0, 2}, {1, 2, 2}, {2, 4, 2}};
    VMSchemaVariant choices[] = {{"None", 0, 0}, {"Some", 0, 1},
        {"None", 1, 0}, {"Some", 1, 1}, {"None", 2, 0}, {"Some", 2, 1}};
    uint32_t payloads[] = {8, 2, 9};
    VMSchemaVariants variants = {groups, 3, choices, 6, payloads, 3};
    VMSchemaFunction contracts[] = {
        {0, 1, 0, 1, 0, SCHEMA_ASYNC}, {1, 2, 1, 0, 2, SCHEMA_PURE},
        {2, 3, 1, 1, 0, SCHEMA_IMPURE}, {3, 4, 2, 1, 0, SCHEMA_PURE},
        {4, 5, 3, 2, 0, SCHEMA_ASYNC}};
    uint32_t parameters[] = {0, 0, 0, 4, 0};
    VMSchemaFunctions functions = {contracts, 5, parameters, 5};
    f->budget = vm_schema_budget_create(limit);
    if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner = vm_schema_owner_create_full(f->budget, &input, &functions, &variants, &status);
    if (!f->program.schema_owner) return false;
    VMSchemaHandle **handles[] = {&f->pure, &f->ordinary, &f->async, &f->array, &f->option,
        &f->wrong, &f->endpoint_array, &f->endpoint_option, &f->fixed_callable, &f->fixed_endpoint};
    uint32_t expressions[] = {2, 3, 4, 5, 6, 7, 10, 11, 12, 13};
    for (size_t i = 0; i < 10; i++)
        if (vm_schema_resolve(f->program.schema_owner, expressions[i], VM_SCHEMA_CLOSED,
                               NULL, 0, handles[i]) != SCHEMA_OK) return false;
    f->identity_parameters[0] = "value";
    f->run_parameters[0] = "function"; f->run_parameters[1] = "value";
    f->identity_code[0] = (Instruction){.op = OP_LOAD, .name = "value"};
    f->identity_code[1] = (Instruction){.op = OP_RETURN};
    f->main_code[0] = (Instruction){.op = OP_TYPED_FUNCTION, .name = "pure_fn", .target = 2};
    f->main_code[1] = (Instruction){.op = OP_RETURN};
    f->run_code[0] = (Instruction){.op = OP_LOAD, .name = "function"};
    f->run_code[1] = (Instruction){.op = OP_LOAD, .name = "value"};
    f->run_code[2] = (Instruction){.op = OP_AWAIT_VALUE, .arity = 1};
    f->run_code[3] = (Instruction){.op = OP_RETURN};
    f->functions[0] = (Function){.name = "async_fn", .is_async = true,
        .params = f->identity_parameters, .param_count = 1, .ins = f->identity_code, .ins_count = 2};
    f->functions[1] = (Function){.name = "main", .pure = true, .ins = f->main_code, .ins_count = 2};
    f->functions[2] = (Function){.name = "ordinary", .params = f->identity_parameters,
        .param_count = 1, .ins = f->identity_code, .ins_count = 2};
    f->functions[3] = (Function){.name = "pure_fn", .pure = true, .params = f->identity_parameters,
        .param_count = 1, .ins = f->identity_code, .ins_count = 2};
    f->functions[4] = (Function){.name = "run", .is_async = true, .params = f->run_parameters,
        .param_count = 2, .ins = f->run_code, .ins_count = 4};
    f->program.functions = f->functions; f->program.count = 5; f->program.typed_version = 10;
    const char *error = NULL;
    return verify(&f->program, &error);
}
static bool typed_callable_fixture_init(TypedCallableFixture *f)
{
    return typed_callable_fixture_init_limit(f, SIZE_MAX);
}
#endif

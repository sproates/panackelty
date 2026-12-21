#ifndef PANACKELTY_TYPED_CLOSURE_FIXTURE_H
#define PANACKELTY_TYPED_CLOSURE_FIXTURE_H
#include "vm.h"
#include "verify.h"
#include <string.h>

typedef struct {
    Program program;
    Function functions[6];
    Instruction body_code[2], entry_code[3], invoke_code[4], main_code[2], zero_code[2];
    char *body_parameters[2], *entry_parameters[1], *invoke_parameters[2], *zero_parameters[1];
    uint32_t generics[2];
    VMSchemaBudget *budget;
    VMSchemaHandle *nat, *str, *pure, *ordinary, *async, *endpoint;
} TypedClosureFixture;

static void typed_closure_fixture_destroy(TypedClosureFixture *f)
{
    vm_schema_handle_release(f->nat); vm_schema_handle_release(f->str);
    vm_schema_handle_release(f->pure); vm_schema_handle_release(f->ordinary);
    vm_schema_handle_release(f->async); vm_schema_handle_release(f->endpoint);
    vm_schema_owner_release(f->program.schema_owner); vm_schema_budget_release(f->budget);
}

static bool typed_closure_fixture_init_limit(TypedClosureFixture *f, size_t limit)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_PARAMETER, 0, 0, 0, 0}, {SCHEMA_PARAMETER, 0, 1, 0, 0},
        {SCHEMA_PARAMETER, 0, 2, 0, 0},
        {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 0, 2},
        {SCHEMA_CALLABLE, SCHEMA_PURE, VM_SCHEMA_CLOSED, 2, 2},
        {SCHEMA_CALLABLE, SCHEMA_IMPURE, VM_SCHEMA_CLOSED, 2, 2},
        {SCHEMA_CALLABLE, SCHEMA_ASYNC, VM_SCHEMA_CLOSED, 2, 2},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 4, 1}};
    uint32_t arguments[] = {4, 4, 0, 0, 0}, binders[] = {1, 2, 1, 0, 0, 1};
    VMSchemaInput input = {NULL, 0, types, 10, arguments, 5, NULL, 0, binders, 6};
    VMSchemaFunction contracts[] = {
        {0, 0, 0, 2, 2, SCHEMA_ASYNC}, {1, 1, 2, 2, 3, SCHEMA_PURE},
        {2, 2, 4, 1, 5, SCHEMA_PURE}, {3, 3, 5, 2, 0, SCHEMA_PURE},
        {4, 4, 7, 0, 0, SCHEMA_PURE}, {5, 5, 7, 1, 0, SCHEMA_PURE}};
    uint32_t parameters[] = {2, 2, 3, 3, 4, 6, 0, 0};
    VMSchemaFunctions signatures = {contracts, 6, parameters, 8};
    f->budget = vm_schema_budget_create(limit);
    if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner = vm_schema_owner_create_with_functions(f->budget, &input, &signatures, &status);
    if (!f->program.schema_owner) return false;
    VMSchemaHandle **handles[] = {&f->nat, &f->str, &f->pure, &f->ordinary, &f->async, &f->endpoint};
    uint32_t expressions[] = {0, 1, 6, 7, 8, 9};
    for (size_t i = 0; i < 6; i++)
        if (vm_schema_resolve(f->program.schema_owner, expressions[i], VM_SCHEMA_CLOSED,
                               NULL, 0, handles[i]) != SCHEMA_OK) return false;
    f->body_parameters[0] = "captured"; f->body_parameters[1] = "argument";
    f->entry_parameters[0] = "captured";
    f->invoke_parameters[0] = "function"; f->invoke_parameters[1] = "argument";
    f->zero_parameters[0] = "argument";
    f->body_code[0] = (Instruction){.op = OP_LOAD, .name = "captured"};
    f->body_code[1] = (Instruction){.op = OP_RETURN};
    f->generics[0] = 4; f->generics[1] = 1;
    f->entry_code[0] = f->body_code[0];
    f->entry_code[1] = (Instruction){.op = OP_TYPED_CLOSURE, .name = "body", .arity = 1,
        .count = 2, .type_arguments = f->generics, .target = 5};
    f->entry_code[2] = f->body_code[1];
    f->invoke_code[0] = (Instruction){.op = OP_LOAD, .name = "function"};
    f->invoke_code[1] = (Instruction){.op = OP_LOAD, .name = "argument"};
    f->invoke_code[2] = (Instruction){.op = OP_CALL_VALUE, .arity = 1};
    f->invoke_code[3] = f->body_code[1];
    f->main_code[0] = (Instruction){.op = OP_CONST};
    f->main_code[1] = f->body_code[1];
    f->zero_code[0] = f->invoke_code[1]; f->zero_code[1] = f->body_code[1];
    f->functions[0] = (Function){.name = "async_body", .is_async = true, .params = f->body_parameters,
        .param_count = 2, .ins = f->body_code, .ins_count = 2};
    f->functions[1] = (Function){.name = "body", .pure = true, .params = f->body_parameters,
        .param_count = 2, .ins = f->body_code, .ins_count = 2};
    f->functions[2] = (Function){.name = "entry", .pure = true, .params = f->entry_parameters,
        .param_count = 1, .ins = f->entry_code, .ins_count = 3};
    f->functions[3] = (Function){.name = "invoke", .pure = true, .params = f->invoke_parameters,
        .param_count = 2, .ins = f->invoke_code, .ins_count = 4};
    f->functions[4] = (Function){.name = "main", .pure = true, .ins = f->main_code, .ins_count = 2};
    f->functions[5] = (Function){.name = "zero_body", .pure = true, .params = f->zero_parameters,
        .param_count = 1, .ins = f->zero_code, .ins_count = 2};
    f->program.functions = f->functions; f->program.count = 6; f->program.typed_version = 10;
    const char *error = NULL;
    return verify(&f->program, &error);
}

static bool typed_closure_fixture_init(TypedClosureFixture *f)
{
    return typed_closure_fixture_init_limit(f, SIZE_MAX);
}
#endif

#ifndef PANACKELTY_TYPED_WORKER_FIXTURE_H
#define PANACKELTY_TYPED_WORKER_FIXTURE_H
#include "worker_service.h"
#include "verify.h"
#include <string.h>

typedef struct {
    Program program;
    Function functions[3];
    Instruction main_code[2], receive_code[3], send_code[4];
    char *receive_parameters[1], *send_parameters[2];
    VMSchemaBudget *budget;
    VMSchemaHandle *endpoint, *payload, *received, *sent;
} TypedWorkerFixture;

static void typed_worker_fixture_destroy(TypedWorkerFixture *f)
{
    vm_schema_handle_release(f->endpoint); vm_schema_handle_release(f->payload);
    vm_schema_handle_release(f->received); vm_schema_handle_release(f->sent);
    vm_schema_owner_release(f->program.schema_owner);
    vm_schema_budget_release(f->budget);
}

static bool typed_worker_fixture_init(TypedWorkerFixture *f)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_UNIT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_PARAMETER, 0, 0, 0, 0}, {SCHEMA_PARAMETER, 1, 0, 0, 0},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 0, 1},
        {SCHEMA_ENDPOINT, 0, VM_SCHEMA_CLOSED, 1, 1},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 2, 2},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 4, 2}};
    uint32_t arguments[] = {0, 4, 4, 0, 1, 0}, binders[] = {2, 0, 0, 0};
    VMSchemaRecord record = {SCHEMA_TOOLCHAIN, "", "", "core.panack", "Result", 0, 0, 0, false};
    VMSchemaInput input = {&record, 1, types, 8, arguments, 6, NULL, 0, binders, 4};
    VMSchemaEnum group = {0, 0, 2};
    VMSchemaVariant choices[] = {{"Ok", 0, 1}, {"Error", 1, 1}};
    uint32_t payloads[] = {2, 3};
    VMSchemaVariants variants = {&group, 1, choices, 2, payloads, 2};
    VMSchemaFunction contracts[] = {{0, 1, 0, 0, 0, SCHEMA_PURE},
        {1, 2, 0, 1, 6, SCHEMA_ASYNC}, {2, 3, 1, 2, 7, SCHEMA_ASYNC}};
    uint32_t parameters[] = {5, 5, 4};
    VMSchemaFunctions functions = {contracts, 3, parameters, 3};
    f->budget = vm_schema_budget_create(SIZE_MAX);
    if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner = vm_schema_owner_create_full(f->budget, &input, &functions, &variants, &status);
    if (!f->program.schema_owner) return false;
    if (vm_schema_resolve(f->program.schema_owner, 5, VM_SCHEMA_CLOSED, NULL, 0, &f->endpoint) != SCHEMA_OK ||
        vm_schema_resolve(f->program.schema_owner, 4, VM_SCHEMA_CLOSED, NULL, 0, &f->payload) != SCHEMA_OK ||
        vm_schema_resolve(f->program.schema_owner, 6, VM_SCHEMA_CLOSED, NULL, 0, &f->received) != SCHEMA_OK ||
        vm_schema_resolve(f->program.schema_owner, 7, VM_SCHEMA_CLOSED, NULL, 0, &f->sent) != SCHEMA_OK) return false;
    f->main_code[0] = (Instruction){.op = OP_CONST, .constant = {.tag = 3, .text = "ok", .text_length = 2}};
    f->main_code[1] = (Instruction){.op = OP_RETURN};
    f->receive_parameters[0] = "endpoint";
    f->send_parameters[0] = "endpoint"; f->send_parameters[1] = "data";
    f->receive_code[0] = (Instruction){.op = OP_LOAD, .name = "endpoint"};
    f->receive_code[1] = (Instruction){.op = OP_AWAIT_CALL, .name = "worker_receive_async", .arity = 1};
    f->receive_code[2] = (Instruction){.op = OP_RETURN};
    f->send_code[0] = f->receive_code[0];
    f->send_code[1] = (Instruction){.op = OP_LOAD, .name = "data"};
    f->send_code[2] = (Instruction){.op = OP_AWAIT_CALL, .name = "worker_send_async", .arity = 2};
    f->send_code[3] = (Instruction){.op = OP_RETURN};
    f->functions[0] = (Function){.name = "main", .pure = true, .ins = f->main_code, .ins_count = 2};
    f->functions[1] = (Function){.name = "receive", .is_async = true, .params = f->receive_parameters,
        .param_count = 1, .ins = f->receive_code, .ins_count = 3};
    f->functions[2] = (Function){.name = "send", .is_async = true, .params = f->send_parameters,
        .param_count = 2, .ins = f->send_code, .ins_count = 4};
    f->program.functions = f->functions; f->program.count = 3; f->program.typed_version = 10;
    const char *error = NULL;
    return verify(&f->program, &error);
}
#endif

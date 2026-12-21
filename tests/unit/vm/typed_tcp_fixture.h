#ifndef PANACKELTY_TYPED_TCP_FIXTURE_H
#define PANACKELTY_TYPED_TCP_FIXTURE_H
#include "tcp_server.h"
#include "typed_native.h"
#include "verify.h"
#include <string.h>

enum { TCP_BOOL, TCP_NAT, TCP_STR, TCP_BYTES, TCP_UNIT, TCP_P0, TCP_P1,
    TCP_RESULT_BYTES, TCP_RESULT_UNIT, TCP_OUTCOMES, TCP_RESULT_OUTCOMES,
    TCP_LIMITS, TCP_SERVICE_LIMITS, TCP_READY, TCP_SUMMARY, TCP_RESULT_SUMMARY,
    TCP_CALLBACK, TCP_READY_CALLBACK, TCP_TYPE_COUNT };
typedef struct {
    Program program;
    Function functions[4];
    Instruction main[2], echo[3], ready[3], read[3];
    char *parameters[3];
    uint32_t read_types[1];
    VMSchemaBudget *budget;
    VMSchemaHandle *types[TCP_TYPE_COUNT];
} TypedTcpFixture;
static void typed_tcp_fixture_destroy(TypedTcpFixture *f)
{
    for (size_t i = 0; i < TCP_TYPE_COUNT; i++) vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner);
    vm_schema_budget_release(f->budget);
}
static bool typed_tcp_fixture_init_limit(TypedTcpFixture *f, size_t quota)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE, SCHEMA_BOOL, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_NAT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_STR, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_BYTES, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_CORE, SCHEMA_UNIT, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_PARAMETER, 0, 0, 0, 0}, {SCHEMA_PARAMETER, 1, 0, 0, 0},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 0, 2},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 2, 2},
        {SCHEMA_COLLECTION, SCHEMA_ARRAY, VM_SCHEMA_CLOSED, 4, 1},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 5, 2},
        {SCHEMA_NOMINAL, 1, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 2, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 3, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 4, VM_SCHEMA_CLOSED, 0, 0},
        {SCHEMA_NOMINAL, 0, VM_SCHEMA_CLOSED, 7, 2},
        {SCHEMA_CALLABLE, SCHEMA_ASYNC, VM_SCHEMA_CLOSED, 9, 2},
        {SCHEMA_CALLABLE, SCHEMA_ASYNC, VM_SCHEMA_CLOSED, 11, 2}};
    uint32_t arguments[] = {TCP_BYTES,TCP_STR,TCP_UNIT,TCP_STR,TCP_RESULT_UNIT,TCP_OUTCOMES,TCP_STR,
        TCP_SUMMARY,TCP_STR,TCP_BYTES,TCP_RESULT_BYTES,TCP_READY,TCP_RESULT_UNIT};
    uint32_t binders[] = {2,0,0,0,0,0,0,0,0};
    VMSchemaRecord records[] = {
        {SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0, false},
        {SCHEMA_TOOLCHAIN,"","","tcp.panack","TcpServerLimits",1,0,7, false},
        {SCHEMA_TOOLCHAIN,"","","tcp_service.panack","TcpServiceLimits",2,7,5, false},
        {SCHEMA_TOOLCHAIN,"","","tcp_service.panack","TcpServiceReady",3,12,2, false},
        {SCHEMA_TOOLCHAIN,"","","tcp_service.panack","TcpServiceSummary",4,14,3, false}};
    VMSchemaField fields[] = {{"clients",TCP_NAT},{"concurrency",TCP_NAT},{"request_limit",TCP_NAT},
        {"response_limit",TCP_NAT},{"client_timeout_ms",TCP_NAT},{"admission_timeout_ms",TCP_NAT},{"drain_ms",TCP_NAT},
        {"concurrency",TCP_NAT},{"request_limit",TCP_NAT},{"response_limit",TCP_NAT},{"client_timeout_ms",TCP_NAT},{"drain_ms",TCP_NAT},
        {"address",TCP_STR},{"port",TCP_NAT},{"accepted",TCP_NAT},{"succeeded",TCP_NAT},{"failed",TCP_NAT}};
    VMSchemaInput input = {records,5,types,TCP_TYPE_COUNT,arguments,13,fields,17,binders,9};
    VMSchemaEnum group = {0,0,2}; VMSchemaVariant choices[] = {{"Ok",0,1},{"Error",1,1}};
    uint32_t payloads[] = {TCP_P0,TCP_P1}; VMSchemaVariants variants = {&group,1,choices,2,payloads,2};
    VMSchemaFunction contracts[] = {{0,5,0,0,TCP_BOOL,SCHEMA_PURE}, {1,6,0,1,TCP_RESULT_BYTES,SCHEMA_ASYNC},
        {2,7,1,1,TCP_RESULT_UNIT,SCHEMA_ASYNC},{3,8,2,1,TCP_RESULT_BYTES,SCHEMA_ASYNC}};
    uint32_t parameters[] = {TCP_BYTES,TCP_READY,TCP_NAT}; VMSchemaFunctions functions = {contracts,4,parameters,3};
    f->budget = vm_schema_budget_create(quota); if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner = vm_schema_owner_create_full(f->budget,&input,&functions,&variants,&status);
    if (!f->program.schema_owner) return false;
    for (size_t i = 0; i < TCP_TYPE_COUNT; i++) if (i != TCP_P0 && i != TCP_P1 &&
        vm_schema_resolve(f->program.schema_owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&f->types[i]) != SCHEMA_OK) return false;
    f->main[0] = (Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=true}};
    f->main[1] = (Instruction){.op=OP_RETURN};
    f->parameters[0]="bytes"; f->parameters[1]="ready"; f->parameters[2]="limit";
    f->echo[0]=(Instruction){.op=OP_LOAD,.name="bytes"};
    f->echo[1]=(Instruction){.op=OP_TYPED_VARIANT,.target=TCP_RESULT_BYTES,.count=1};
    f->echo[2]=(Instruction){.op=OP_RETURN};
    f->ready[0]=(Instruction){.op=OP_CONST,.constant={.tag=3,.text="stop",.text_length=4}};
    f->ready[1]=(Instruction){.op=OP_TYPED_VARIANT,.target=TCP_RESULT_UNIT,.arity=1,.count=1};
    f->ready[2]=(Instruction){.op=OP_RETURN};
    f->read_types[0]=TCP_NAT;
    f->read[0]=(Instruction){.op=OP_LOAD,.name="limit"};
    f->read[1]=(Instruction){.op=OP_TYPED_TCP_AWAIT,.name="tcp_server_read_chunk",.arity=1,
        .count=1,.type_arguments=f->read_types,.target=TCP_RESULT_BYTES};
    f->read[2]=(Instruction){.op=OP_RETURN};
    f->functions[0]=(Function){.name="main",.pure=true,.ins=f->main,.ins_count=2};
    f->functions[1]=(Function){.name="peer",.is_async=true,.params=&f->parameters[0],.param_count=1,.ins=f->echo,.ins_count=3};
    f->functions[2]=(Function){.name="ready",.is_async=true,.params=&f->parameters[1],.param_count=1,.ins=f->ready,.ins_count=3};
    f->functions[3]=(Function){.name="zread",.is_async=true,.params=&f->parameters[2],.param_count=1,.ins=f->read,.ins_count=3};
    f->program.functions=f->functions; f->program.count=4; f->program.typed_version=10;
    const char *error=NULL; return verify(&f->program,&error);
}
static bool typed_tcp_fixture_init(TypedTcpFixture *f)
{ return typed_tcp_fixture_init_limit(f, SIZE_MAX); }
#endif

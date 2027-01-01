#ifndef PANACKELTY_SCOPED_WORKER_FIXTURE_H
#define PANACKELTY_SCOPED_WORKER_FIXTURE_H
#include "worker_scope.h"
#include "verify.h"
#include <string.h>
#include <stdio.h>

enum { SCOPED_BODY_STEPS = 4096 };
typedef struct {
    Program program;
    Function functions[5];
    Instruction body[SCOPED_BODY_STEPS + 2], echo[2], loop[2], trap[2], main[2];
    char *parameter[1];
    VMSchemaBudget *budget;
    VMSchemaHandle *result, *nat, *str, *scope, *task, *wrong_task;
} ScopedWorkerFixture;
static void scoped_fixture_destroy(ScopedWorkerFixture *f)
{
    vm_schema_handle_release(f->result); vm_schema_handle_release(f->nat); vm_schema_handle_release(f->str);
    vm_schema_handle_release(f->scope); vm_schema_handle_release(f->task); vm_schema_handle_release(f->wrong_task);
    vm_schema_owner_release(f->program.schema_owner); vm_schema_budget_release(f->budget);
}
static bool scoped_fixture_init(ScopedWorkerFixture *f)
{
    memset(f, 0, sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_PARAMETER,0,0,0,0}, {SCHEMA_PARAMETER,1,0,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,2},
        {SCHEMA_PARAMETER,0,2,0,0}, {SCHEMA_PARAMETER,1,2,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,2,2},
        {SCHEMA_SCOPED,SCHEMA_SCOPE,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_SCOPED,SCHEMA_TASK,VM_SCHEMA_CLOSED,0,2},
        {SCHEMA_SCOPED,SCHEMA_TASK,VM_SCHEMA_CLOSED,4,2}};
    uint32_t arguments[]={0,0,5,6,1,0}, binders[]={2,0,2,0,0,0}, payloads[]={2,3}, parameters[]={4,7,4,4};
    VMSchemaRecord record={SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0,false};
    VMSchemaInput input={&record,1,types,11,arguments,6,NULL,0,binders,6};
    VMSchemaEnum group={0,0,2}; VMSchemaVariant variants[]={{"Ok",0,1},{"Error",1,1}};
    VMSchemaVariants choices={&group,1,variants,2,payloads,2};
    VMSchemaFunction contracts[]={{0,1,0,1,4,SCHEMA_ASYNC},{1,2,1,1,7,SCHEMA_ASYNC},
        {2,3,2,1,4,SCHEMA_ASYNC},{3,4,3,1,4,SCHEMA_ASYNC},{4,5,4,0,0,SCHEMA_PURE}};
    VMSchemaFunctions functions={contracts,5,parameters,4};
    f->budget=vm_schema_budget_create(SIZE_MAX);
    if (!f->budget) return false;
    VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&choices,&status);
    if (!f->program.schema_owner) { fprintf(stderr,"scoped fixture schema: %d\n",status); return false; }
    if (vm_schema_resolve(f->program.schema_owner,4,VM_SCHEMA_CLOSED,NULL,0,&f->result)!=SCHEMA_OK ||
        vm_schema_resolve(f->program.schema_owner,0,VM_SCHEMA_CLOSED,NULL,0,&f->nat)!=SCHEMA_OK ||
        vm_schema_resolve(f->program.schema_owner,1,VM_SCHEMA_CLOSED,NULL,0,&f->str)!=SCHEMA_OK) return false;
    if (vm_schema_resolve(f->program.schema_owner,8,VM_SCHEMA_CLOSED,NULL,0,&f->scope)!=SCHEMA_OK ||
        vm_schema_resolve(f->program.schema_owner,9,VM_SCHEMA_CLOSED,NULL,0,&f->task)!=SCHEMA_OK ||
        vm_schema_resolve(f->program.schema_owner,10,VM_SCHEMA_CLOSED,NULL,0,&f->wrong_task)!=SCHEMA_OK) return false;
    f->parameter[0]="value";
    f->echo[0]=(Instruction){.op=OP_LOAD,.name="value"}; f->echo[1]=(Instruction){.op=OP_RETURN};
    for (size_t i=0;i<SCOPED_BODY_STEPS;i++) f->body[i]=(Instruction){.op=OP_JUMP,.target=i+1};
    f->body[SCOPED_BODY_STEPS]=f->echo[0]; f->body[SCOPED_BODY_STEPS+1]=f->echo[1];
    f->loop[0]=(Instruction){.op=OP_JUMP,.target=0}; f->trap[0]=(Instruction){.op=OP_MATCH_FAIL}; f->loop[1]=f->echo[1]; f->trap[1]=f->echo[1];
    f->functions[0]=(Function){.name="a_body",.is_async=true,.params=f->parameter,.param_count=1,
        .ins=f->body,.ins_count=SCOPED_BODY_STEPS+2};
    f->functions[1]=(Function){.name="b_worker",.is_async=true,.params=f->parameter,.param_count=1,.ins=f->echo,.ins_count=2};
    f->functions[2]=(Function){.name="c_loop",.is_async=true,.params=f->parameter,.param_count=1,.ins=f->loop,.ins_count=2};
    f->functions[3]=(Function){.name="d_trap",.is_async=true,.params=f->parameter,.param_count=1,.ins=f->trap,.ins_count=2};
    f->main[0]=(Instruction){.op=OP_CONST,.constant={.tag=0,.text="42",.text_length=2}};
    f->main[1]=(Instruction){.op=OP_RETURN};
    f->functions[4]=(Function){.name="main",.pure=true,.ins=f->main,.ins_count=2};
    f->program.functions=f->functions; f->program.count=5;
    f->program.typed_version=11;
    const char *error=NULL;
    bool valid=verify(&f->program,&error); if (!valid) fprintf(stderr,"scoped fixture verify: %s\n",error); return valid;
}
static Value *scoped_fixture_value(ScopedWorkerFixture *f, bool failed)
{
    Value *number=value_size(42), *result=NULL;
    if (number) vm_schema_variant_create(f->result,failed?1:0,&number,1,&result);
    release(number);
    return result;
}
#endif

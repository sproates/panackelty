#ifndef PANACKELTY_TYPED_INVOCATION_FIXTURE_H
#define PANACKELTY_TYPED_INVOCATION_FIXTURE_H
#include "typed_native.h"
#include "verify.h"
#include <string.h>
enum { INV_NAT,INV_BOOL,INV_STR,INV_BYTES,INV_UNIT,INV_DURATION,INV_INSTANT,INV_ERROR,INV_CLOCK,
    INV_P0,INV_P1,INV_OPTION_P0,INV_RESULT_UNIT,INV_RESULT_INSTANT,INV_OPTION_STR,INV_ARRAY_STR,INV_TYPE_COUNT };
typedef struct {
    Program program;Function functions[2];Instruction main[2],code[3];char *parameters[1];uint32_t arguments[1];
    VMSchemaBudget *budget;VMSchemaHandle *types[INV_TYPE_COUNT];
} TypedInvocationFixture;
static void typed_invocation_fixture_destroy(TypedInvocationFixture *f)
{
    for(size_t i=0;i<INV_TYPE_COUNT;i++)vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner);vm_schema_budget_release(f->budget);
}
static bool typed_invocation_fixture_init(TypedInvocationFixture *f,const char *operation,size_t limit)
{
    memset(f,0,sizeof(*f));
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BOOL,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BYTES,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_UNIT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_DURATION,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_INSTANT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_NOMINAL,1,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_NOMINAL,2,VM_SCHEMA_CLOSED,0,0},{SCHEMA_PARAMETER,0,0,0,0},{SCHEMA_PARAMETER,1,0,0,0},
        {SCHEMA_PARAMETER,0,3,0,0},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,2,2},
        {SCHEMA_NOMINAL,3,VM_SCHEMA_CLOSED,4,1},{SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,4,1}};
    uint32_t args[]={INV_UNIT,INV_ERROR,INV_INSTANT,INV_CLOCK,INV_STR},binders[]={2,0,0,1,0,0};
    VMSchemaRecord records[]={{SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0, false},
        {SCHEMA_TOOLCHAIN,"","","host.panack","HostError",1,0,3, false},{SCHEMA_TOOLCHAIN,"","","time.panack","ClockError",2,0,0, false},
        {SCHEMA_TOOLCHAIN,"","","core.panack","Option",3,0,0, false}};
    VMSchemaField fields[]={{"operation",INV_STR},{"code",INV_STR},{"native_code",INV_NAT}};
    VMSchemaInput input={records,4,types,INV_TYPE_COUNT,args,5,fields,3,binders,6};
    VMSchemaEnum enums[]={{0,0,2},{2,2,1},{3,3,2}};VMSchemaVariant variants[]={{"Ok",0,1},{"Error",1,1},{"ClockUnavailable",2,0},{"None",2,0},{"Some",2,1}};
    uint32_t payloads[]={INV_P0,INV_P1,INV_OPTION_P0};VMSchemaVariants choices={enums,3,variants,5,payloads,3};
    int op=typed_host_native(operation);if(op<66||op>=77)return false;
    size_t count=op==68||op==69||op==73||op==74?0:1;bool async=op==67||op==69||op==72||op>=74;
    uint32_t parameter=op<68?INV_DURATION:INV_STR;
    uint32_t result=op==68||op==69?INV_RESULT_INSTANT:op==70?INV_STR:op==71?INV_BOOL:op==72?INV_OPTION_STR:op==73||op==74?INV_ARRAY_STR:INV_RESULT_UNIT;
    VMSchemaFunction contracts[]={{0,4,0,0,INV_BOOL,SCHEMA_PURE},{1,5,0,(uint32_t)count,result,async?SCHEMA_ASYNC:SCHEMA_IMPURE}};
    VMSchemaFunctions functions={contracts,2,&parameter,count};f->budget=vm_schema_budget_create(limit);if(!f->budget)return false;VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&choices,&status);if(!f->program.schema_owner)return false;
    for(size_t i=0;i<INV_TYPE_COUNT;i++)if(i!=INV_P0&&i!=INV_P1&&i!=INV_OPTION_P0&&vm_schema_resolve(f->program.schema_owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&f->types[i])!=SCHEMA_OK)return false;
    f->main[0]=(Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=true}};f->main[1]=(Instruction){.op=OP_RETURN};f->functions[0]=(Function){.name="main",.pure=true,.ins=f->main,.ins_count=2};
    if(count){f->parameters[0]="a";f->arguments[0]=parameter;f->code[0]=(Instruction){.op=OP_LOAD,.name="a"};}
    f->code[count]=(Instruction){.op=OP_TYPED_HOST_CALL,.name=(char *)operation,.arity=(uint8_t)count,.count=count,.type_arguments=count?f->arguments:NULL,.target=result};
    f->code[count+1]=(Instruction){.op=OP_RETURN};f->functions[1]=(Function){.name="operation",.is_async=async,.param_count=(uint8_t)count,.params=f->parameters,.ins=f->code,.ins_count=count+2};
    f->program.functions=f->functions;f->program.count=2;f->program.typed_version=10;const char *error=NULL;return verify(&f->program,&error);
}
#endif

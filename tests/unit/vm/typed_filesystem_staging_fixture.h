#ifndef PANACKELTY_TYPED_FILESYSTEM_STAGING_FIXTURE_H
#define PANACKELTY_TYPED_FILESYSTEM_STAGING_FIXTURE_H
#include "typed_native.h"
#include "filesystem_stage.h"
#include "verify.h"
#include <string.h>
enum { STG_NAT,STG_BOOL,STG_STR,STG_BYTES,STG_UNIT,STG_PATH,STG_STAGE,STG_ERROR,
    STG_P0,STG_P1,STG_OPTION_P0,STG_RESULT_STAGE,STG_RESULT_PATH,STG_RESULT_UNIT,
    STG_ARRAY,STG_OPTION,STG_TYPE_COUNT };
typedef struct {
    Program program;Function functions[2];Instruction main[2],code[6];char *parameters[4];uint32_t arguments[4];
    VMSchemaBudget *budget;VMSchemaHandle *types[STG_TYPE_COUNT];
} TypedStageFixture;
static void typed_stage_fixture_destroy(TypedStageFixture *f)
{
    for(size_t i=0;i<STG_TYPE_COUNT;i++)vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner);vm_schema_budget_release(f->budget);
}
static bool typed_stage_fixture_init(TypedStageFixture *f,const char *operation,size_t limit)
{
    memset(f,0,sizeof(*f));
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BOOL,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BYTES,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_UNIT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_PATH,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_HOST,SCHEMA_DIRECTORY_STAGE,VM_SCHEMA_CLOSED,0,0},{SCHEMA_NOMINAL,1,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_PARAMETER,0,0,0,0},{SCHEMA_PARAMETER,1,0,0,0},{SCHEMA_PARAMETER,0,2,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,2,2},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,4,2},{SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,6,1},
        {SCHEMA_NOMINAL,2,VM_SCHEMA_CLOSED,6,1}};
    uint32_t args[]={STG_STAGE,STG_ERROR,STG_PATH,STG_ERROR,STG_UNIT,STG_ERROR,STG_STAGE},binders[]={2,0,1,0,0};
    VMSchemaRecord records[]={{SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0, false},
        {SCHEMA_TOOLCHAIN,"","","host.panack","HostError",1,0,3, false},{SCHEMA_TOOLCHAIN,"","","core.panack","Option",2,0,0, false}};
    VMSchemaField fields[]={{"operation",STG_STR},{"code",STG_STR},{"native_code",STG_NAT}};
    VMSchemaInput input={records,3,types,STG_TYPE_COUNT,args,7,fields,3,binders,5};
    VMSchemaEnum enums[]={{0,0,2},{2,2,2}};VMSchemaVariant variants[]={{"Ok",0,1},{"Error",1,1},{"None",2,0},{"Some",2,1}};
    uint32_t payloads[]={STG_P0,STG_P1,STG_OPTION_P0};VMSchemaVariants choices={enums,2,variants,4,payloads,3};
    int op=typed_host_native(operation);if(op<52||op>=66)return false;unsigned kind=(unsigned)(op-52)/2;
    size_t count=kind==2?2:kind==3?4:kind==4||kind==5?3:1;
    uint32_t parameters[]={kind==0?STG_PATH:STG_STAGE,STG_PATH,kind==3?STG_BYTES:kind==5?STG_BOOL:STG_PATH,STG_NAT};
    uint32_t result=kind==0?STG_RESULT_STAGE:kind==1?STG_RESULT_PATH:STG_RESULT_UNIT;
    VMSchemaFunction contracts[]={{0,3,0,0,STG_BOOL,SCHEMA_PURE},{1,4,0,(uint32_t)count,result,op%2?SCHEMA_ASYNC:SCHEMA_IMPURE}};
    VMSchemaFunctions functions={contracts,2,parameters,count};f->budget=vm_schema_budget_create(limit);if(!f->budget)return false;VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&choices,&status);if(!f->program.schema_owner)return false;
    for(size_t i=0;i<STG_TYPE_COUNT;i++)if(i!=STG_P0&&i!=STG_P1&&i!=STG_OPTION_P0&&vm_schema_resolve(f->program.schema_owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&f->types[i])!=SCHEMA_OK)return false;
    f->main[0]=(Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=true}};f->main[1]=(Instruction){.op=OP_RETURN};f->functions[0]=(Function){.name="main",.pure=true,.ins=f->main,.ins_count=2};
    static char *names[]={"a","b","c","d"};for(size_t i=0;i<count;i++){f->parameters[i]=names[i];f->arguments[i]=parameters[i];f->code[i]=(Instruction){.op=OP_LOAD,.name=names[i]};}
    f->code[count]=(Instruction){.op=OP_TYPED_HOST_CALL,.name=(char *)operation,.arity=(uint8_t)count,.count=count,.type_arguments=f->arguments,.target=result};
    f->code[count+1]=(Instruction){.op=OP_RETURN};f->functions[1]=(Function){.name="operation",.is_async=op%2!=0,.param_count=(uint8_t)count,.params=f->parameters,.ins=f->code,.ins_count=count+2};
    f->program.functions=f->functions;f->program.count=2;f->program.typed_version=10;const char *error=NULL;return verify(&f->program,&error);
}
#endif

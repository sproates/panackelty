#ifndef PANACKELTY_TYPED_CPU_RESOURCES_FIXTURE_H
#define PANACKELTY_TYPED_CPU_RESOURCES_FIXTURE_H
#include "typed_native.h"
#include "digest.h"
#include "gzip_stream.h"
#include "verify.h"
#include <string.h>
enum { CPU_NAT,CPU_BOOL,CPU_STR,CPU_BYTES,CPU_UNIT,CPU_SHA,CPU_GZIP,CPU_ERROR,CPU_CHUNK,
    CPU_P0,CPU_P1,CPU_OPTION_P0,CPU_RESULT_SHA,CPU_RESULT_GZIP,CPU_RESULT_UNIT,CPU_RESULT_BYTES,CPU_RESULT_CHUNK,
    CPU_ARRAY_SHA,CPU_ARRAY_GZIP,CPU_OPTION_SHA,CPU_OPTION_GZIP,CPU_TYPE_COUNT };
typedef struct {
    Program program;Function functions[2];Instruction main[2],code[5];char *parameters[3];uint32_t arguments[3];
    VMSchemaBudget *budget;VMSchemaHandle *types[CPU_TYPE_COUNT];
} TypedCpuFixture;
static void typed_cpu_fixture_destroy(TypedCpuFixture *f)
{
    for(size_t i=0;i<CPU_TYPE_COUNT;i++)vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner);vm_schema_budget_release(f->budget);
}
static bool typed_cpu_fixture_init(TypedCpuFixture *f,const char *operation,size_t limit)
{
    memset(f,0,sizeof(*f));
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BOOL,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BYTES,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_UNIT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_HOST,SCHEMA_SHA256_CONTEXT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_HOST,SCHEMA_GZIP_DECODER,VM_SCHEMA_CLOSED,0,0},{SCHEMA_NOMINAL,1,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_NOMINAL,2,VM_SCHEMA_CLOSED,0,0},{SCHEMA_PARAMETER,0,0,0,0},{SCHEMA_PARAMETER,1,0,0,0},
        {SCHEMA_PARAMETER,0,3,0,0},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,2,2},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,4,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,6,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,8,2},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,10,1},{SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,11,1},
        {SCHEMA_NOMINAL,3,VM_SCHEMA_CLOSED,10,1},{SCHEMA_NOMINAL,3,VM_SCHEMA_CLOSED,11,1}};
    uint32_t args[]={CPU_SHA,CPU_ERROR,CPU_GZIP,CPU_ERROR,CPU_UNIT,CPU_ERROR,CPU_BYTES,CPU_ERROR,CPU_CHUNK,CPU_ERROR,CPU_SHA,CPU_GZIP};
    uint32_t binders[]={2,0,0,1,0,0};
    VMSchemaRecord records[]={{SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0, false},
        {SCHEMA_TOOLCHAIN,"","","host.panack","HostError",1,0,3, false},{SCHEMA_TOOLCHAIN,"","","gzip.panack","GzipChunk",2,3,3, false},
        {SCHEMA_TOOLCHAIN,"","","core.panack","Option",3,0,0, false}};
    VMSchemaField fields[]={{"operation",CPU_STR},{"code",CPU_STR},{"native_code",CPU_NAT},{"consumed",CPU_NAT},{"data",CPU_BYTES},{"finished",CPU_BOOL}};
    VMSchemaInput input={records,4,types,CPU_TYPE_COUNT,args,12,fields,6,binders,6};
    VMSchemaEnum enums[]={{0,0,2},{3,2,2}};VMSchemaVariant variants[]={{"Ok",0,1},{"Error",1,1},{"None",2,0},{"Some",2,1}};
    uint32_t payloads[]={CPU_P0,CPU_P1,CPU_OPTION_P0};VMSchemaVariants choices={enums,2,variants,4,payloads,3};
    int op=typed_host_native(operation);if(op<38||op>=52)return false;unsigned kind=(unsigned)(op-38)/2;
    size_t count=kind==0?0:kind==1?2:kind==5?3:1;
    uint32_t parameters[]={kind<4?CPU_SHA:kind==4?CPU_NAT:CPU_GZIP,CPU_BYTES,CPU_BOOL};
    uint32_t result=kind==0?CPU_RESULT_SHA:kind==4?CPU_RESULT_GZIP:kind==2?CPU_RESULT_BYTES:kind==5?CPU_RESULT_CHUNK:CPU_RESULT_UNIT;
    VMSchemaFunction contracts[]={{0,4,0,0,CPU_BOOL,SCHEMA_PURE},{1,5,0,(uint32_t)count,result,op%2?SCHEMA_ASYNC:SCHEMA_IMPURE}};
    VMSchemaFunctions functions={contracts,2,parameters,count};f->budget=vm_schema_budget_create(limit);if(!f->budget)return false;VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&choices,&status);if(!f->program.schema_owner)return false;
    for(size_t i=0;i<CPU_TYPE_COUNT;i++)if(i!=CPU_P0&&i!=CPU_P1&&i!=CPU_OPTION_P0&&vm_schema_resolve(f->program.schema_owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&f->types[i])!=SCHEMA_OK)return false;
    f->main[0]=(Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=true}};f->main[1]=(Instruction){.op=OP_RETURN};f->functions[0]=(Function){.name="main",.pure=true,.ins=f->main,.ins_count=2};
    static char *names[]={"a","b","c"};for(size_t i=0;i<count;i++){f->parameters[i]=names[i];f->arguments[i]=parameters[i];f->code[i]=(Instruction){.op=OP_LOAD,.name=names[i]};}
    f->code[count]=(Instruction){.op=OP_TYPED_HOST_CALL,.name=(char *)operation,.arity=(uint8_t)count,.count=count,.type_arguments=count?f->arguments:NULL,.target=result};
    f->code[count+1]=(Instruction){.op=OP_RETURN};f->functions[1]=(Function){.name="operation",.is_async=op%2!=0,.param_count=(uint8_t)count,.params=f->parameters,.ins=f->code,.ins_count=count+2};
    f->program.functions=f->functions;f->program.count=2;f->program.typed_version=10;const char *error=NULL;return verify(&f->program,&error);
}
#endif

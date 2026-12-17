#ifndef PANACKELTY_TYPED_HTTP_FIXTURE_H
#define PANACKELTY_TYPED_HTTP_FIXTURE_H
#include "http_state.h"
#include "http_runtime.h"
#include "typed_native.h"
#include "verify.h"
#include <string.h>
enum { HTTP_UNIT,HTTP_BOOL,HTTP_NAT,HTTP_STR,HTTP_BYTES,HTTP_P0,HTTP_P1,HTTP_RESULT,
       HTTP_RESPONSE,HTTP_CONNECTION,HTTP_HANDLER,HTTP_SERVER,HTTP_WORKER,HTTP_ARRAY,HTTP_CHOICE,HTTP_TYPE_COUNT };
typedef struct {
    Program program; Function functions[3]; Instruction main[2],handler[3],worker[3];
    char *parameters[3]; VMSchemaBudget *budget; VMSchemaHandle *types[HTTP_TYPE_COUNT];
} TypedHttpFixture;
static void typed_http_fixture_destroy(TypedHttpFixture *f)
{
    for(size_t i=0;i<HTTP_TYPE_COUNT;i++) vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner);vm_schema_budget_release(f->budget);
}
static bool typed_http_fixture_init_limit(TypedHttpFixture *f,size_t quota)
{
    memset(f,0,sizeof(*f));
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_UNIT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BOOL,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_BYTES,VM_SCHEMA_CLOSED,0,0},{SCHEMA_PARAMETER,0,0,0,0},{SCHEMA_PARAMETER,1,0,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,2},{SCHEMA_HOST,SCHEMA_HTTP_RESPONSE,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_HOST,SCHEMA_HTTP_CONNECTION,VM_SCHEMA_CLOSED,2,2},{SCHEMA_CALLABLE,SCHEMA_ASYNC,VM_SCHEMA_CLOSED,4,3},
        {SCHEMA_HOST,SCHEMA_HTTP_SERVER,VM_SCHEMA_CLOSED,7,2},{SCHEMA_CALLABLE,SCHEMA_ASYNC,VM_SCHEMA_CLOSED,9,2},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,11,1},{SCHEMA_NOMINAL,1,VM_SCHEMA_CLOSED,0,0}};
    uint32_t arguments[]={HTTP_UNIT,HTTP_STR,HTTP_STR,HTTP_RESPONSE,HTTP_STR,HTTP_RESPONSE,HTTP_RESULT,
        HTTP_UNIT,HTTP_HANDLER,HTTP_CONNECTION,HTTP_RESULT,HTTP_SERVER};
    uint32_t binders[]={2,0,0,0,0};
    VMSchemaRecord records[]={{SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0, false},
        {SCHEMA_STANDALONE,"","","fixture","Choice",1,0,0, false}};
    VMSchemaInput input={records,2,types,HTTP_TYPE_COUNT,arguments,12,NULL,0,binders,5};
    VMSchemaEnum groups[]={{0,0,2},{1,2,2}};
    VMSchemaVariant choices[]={{"Ok",0,1},{"Error",1,1},{"None",2,0},{"Some",2,1}};
    uint32_t payloads[]={HTTP_P0,HTTP_P1,HTTP_SERVER}; VMSchemaVariants variants={groups,2,choices,4,payloads,3};
    VMSchemaFunction contracts[]={{0,2,0,2,HTTP_RESULT,SCHEMA_ASYNC},{1,3,2,0,HTTP_BOOL,SCHEMA_PURE},
        {2,4,2,1,HTTP_RESULT,SCHEMA_ASYNC}};
    uint32_t parameters[]={HTTP_STR,HTTP_RESPONSE,HTTP_CONNECTION}; VMSchemaFunctions functions={contracts,3,parameters,3};
    f->budget=vm_schema_budget_create(quota);if(!f->budget)return false;
    VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&variants,&status);
    if(!f->program.schema_owner)return false;
    for(size_t i=0;i<HTTP_TYPE_COUNT;i++) if(i!=HTTP_P0 && i!=HTTP_P1 &&
        vm_schema_resolve(f->program.schema_owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&f->types[i])!=SCHEMA_OK)return false;
    f->main[0]=(Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=true}};f->main[1]=(Instruction){.op=OP_RETURN};
    f->handler[0]=(Instruction){.op=OP_CONST,.constant={.tag=3,.text="handler",.text_length=7}};
    f->handler[1]=(Instruction){.op=OP_TYPED_VARIANT,.target=HTTP_RESULT,.arity=1,.count=1};
    f->handler[2]=(Instruction){.op=OP_RETURN}; memcpy(f->worker,f->handler,sizeof(f->worker));
    f->parameters[0]="request";f->parameters[1]="writer";f->parameters[2]="connection";
    f->functions[0]=(Function){.name="handler",.is_async=true,.params=f->parameters,.param_count=2,.ins=f->handler,.ins_count=3};
    f->functions[1]=(Function){.name="main",.pure=true,.ins=f->main,.ins_count=2};
    f->functions[2]=(Function){.name="worker",.is_async=true,.params=&f->parameters[2],.param_count=1,.ins=f->worker,.ins_count=3};
    f->program.functions=f->functions;f->program.count=3;f->program.typed_version=10;
    const char *error=NULL;return verify(&f->program,&error);
}
static bool typed_http_fixture_init(TypedHttpFixture *f)
{ return typed_http_fixture_init_limit(f,SIZE_MAX); }
static Value *typed_http_server(TypedHttpFixture *f,Value *address,Value *port)
{
    Value *value=NULL;
    if(vm_schema_host_create(f->types[HTTP_SERVER],&value)!=SCHEMA_OK)return NULL;
    value->as.http_state=http_state_create(address,port,value_unit());
    if(!value->as.http_state || !http_value_bind(value)){release(value);return NULL;}
    return value;
}
#endif

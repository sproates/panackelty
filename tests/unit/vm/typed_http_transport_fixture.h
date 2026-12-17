#ifndef PANACKELTY_TYPED_HTTP_TRANSPORT_FIXTURE_H
#define PANACKELTY_TYPED_HTTP_TRANSPORT_FIXTURE_H
#include "http_transport.h"
#include "typed_native.h"
#include "verify.h"
#include <string.h>
enum { TRANSPORT_BOOL,TRANSPORT_NAT,TRANSPORT_STR,TRANSPORT_BYTES,TRANSPORT_UNIT,TRANSPORT_DURATION,
    TRANSPORT_P0,TRANSPORT_P1,TRANSPORT_RESULT_NAT,TRANSPORT_RESULT_BYTES,TRANSPORT_RESULT_UNIT,
    TRANSPORT_STREAM,TRANSPORT_RESULT_STREAM,TRANSPORT_ARRAY,TRANSPORT_TYPE_COUNT };
typedef struct {
    Program program;Function functions[2];Instruction code[2],read[3];char *parameter;uint32_t read_type;VMSchemaBudget *budget;
    VMSchemaHandle *types[TRANSPORT_TYPE_COUNT];
} TypedHttpTransportFixture;
static void typed_http_transport_fixture_destroy(TypedHttpTransportFixture *f)
{
    for(size_t i=0;i<TRANSPORT_TYPE_COUNT;i++)vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner);vm_schema_budget_release(f->budget);
}
static bool typed_http_transport_fixture_init_limit(TypedHttpTransportFixture *f,size_t limit)
{
    memset(f,0,sizeof(*f));
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_BOOL,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BYTES,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_UNIT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_DURATION,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_PARAMETER,0,0,0,0},{SCHEMA_PARAMETER,1,0,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,0,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,2,2},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,4,2},{SCHEMA_HOST,SCHEMA_HTTP_STREAM,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,6,2},{SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,8,1}};
    uint32_t arguments[]={TRANSPORT_NAT,TRANSPORT_STR,TRANSPORT_BYTES,TRANSPORT_STR,TRANSPORT_UNIT,TRANSPORT_STR,
        TRANSPORT_STREAM,TRANSPORT_STR,TRANSPORT_STREAM},binders[]={2,0,0};
    VMSchemaRecord record={SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0, false};
    VMSchemaInput input={&record,1,types,TRANSPORT_TYPE_COUNT,arguments,9,NULL,0,binders,3};
    VMSchemaEnum group={0,0,2};VMSchemaVariant variants[]={{"Ok",0,1},{"Error",1,1}};
    uint32_t payloads[]={TRANSPORT_P0,TRANSPORT_P1};VMSchemaVariants choices={&group,1,variants,2,payloads,2};
    VMSchemaFunction contracts[]={{0,1,0,0,TRANSPORT_BOOL,SCHEMA_PURE},{1,2,0,1,TRANSPORT_RESULT_BYTES,SCHEMA_ASYNC}};
    uint32_t parameter=TRANSPORT_STREAM;VMSchemaFunctions functions={contracts,2,&parameter,1};
    f->budget=vm_schema_budget_create(limit);if(!f->budget)return false;VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&choices,&status);
    if(!f->program.schema_owner)return false;
    for(size_t i=0;i<TRANSPORT_TYPE_COUNT;i++)if(i!=TRANSPORT_P0&&i!=TRANSPORT_P1&&
        vm_schema_resolve(f->program.schema_owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&f->types[i])!=SCHEMA_OK)return false;
    f->code[0]=(Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=true}};f->code[1]=(Instruction){.op=OP_RETURN};
    f->functions[0]=(Function){.name="main",.pure=true,.ins=f->code,.ins_count=2};
    f->parameter="stream";f->read_type=TRANSPORT_STREAM;
    f->read[0]=(Instruction){.op=OP_LOAD,.name="stream"};
    f->read[1]=(Instruction){.op=OP_TYPED_HTTP_CALL,.name="http_stream_read_async",.arity=1,.count=1,
        .type_arguments=&f->read_type,.target=TRANSPORT_RESULT_BYTES};
    f->read[2]=(Instruction){.op=OP_RETURN};
    f->functions[1]=(Function){.name="read",.is_async=true,.param_count=1,.params=&f->parameter,.ins=f->read,.ins_count=3};
    f->program.functions=f->functions;f->program.count=2;f->program.typed_version=10;
    const char *error=NULL;return verify(&f->program,&error);
}
static bool typed_http_transport_fixture_init(TypedHttpTransportFixture *f)
{ return typed_http_transport_fixture_init_limit(f,SIZE_MAX); }
static bool typed_http_transport_arguments(Value **args)
{
    args[0]=value_data(V_STR,(const uint8_t *)"127.0.0.1",9);args[1]=value_size(1);args[2]=value_bool(false);
    args[3]=value_data(V_BYTES,(const uint8_t *)"GET / HTTP/1.0\r\n\r\n",18);args[4]=value_size(4096);
    args[5]=value_size(1000000000);if(args[5])args[5]->kind=V_DURATION;
    for(size_t i=0;i<6;i++)if(!args[i])return false;
    return true;
}
#endif

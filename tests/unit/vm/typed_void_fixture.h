#ifndef PANACKELTY_TYPED_VOID_FIXTURE_H
#define PANACKELTY_TYPED_VOID_FIXTURE_H
#include "verify.h"
#include "schema.h"
#include <string.h>
enum { VOID_COMPLETION,VOID_UNIT,VOID_BOOL,VOID_T,VOID_SINK_T,VOID_FIELD_T,VOID_FN,VOID_FN_ARRAY,
    VOID_T_ARRAY,VOID_T_STATE,VOID_T_ENDPOINT,VOID_T_PARAMETER_FN,VOID_T_BOX,VOID_T_RESULT_FN,
    VOID_CALLBACK_PARAMETER,VOID_OPTION_PARAMETER,VOID_CALLBACK_FIELD,VOID_T_CALLBACK,VOID_T_OPTION,VOID_T_PHANTOM,VOID_TYPE_COUNT };
typedef struct {Program program;Function functions[4];Instruction code[4][2];char *parameter[1];uint32_t invocation_type;VMSchemaBudget *budget;VMSchemaHandle *types[VOID_TYPE_COUNT];} TypedVoidFixture;
static void typed_void_fixture_destroy(TypedVoidFixture *f)
{
    for(size_t i=0;i<VOID_TYPE_COUNT;i++)vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner);
    vm_schema_budget_release(f->budget);
}
static bool typed_void_fixture_init_mode(TypedVoidFixture *f,size_t limit,bool async)
{
    memset(f,0,sizeof(*f));
    VMSchemaType types[]={
        {SCHEMA_CORE,SCHEMA_VOID,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_UNIT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BOOL,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_PARAMETER,0,1,0,0},{SCHEMA_PARAMETER,0,2,0,0},{SCHEMA_PARAMETER,0,3,0,0},
        {SCHEMA_CALLABLE,SCHEMA_PURE,VM_SCHEMA_CLOSED,0,1},{SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,1,1},
        {SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,2,1},{SCHEMA_STATE,0,VM_SCHEMA_CLOSED,2,1},
        {SCHEMA_ENDPOINT,0,VM_SCHEMA_CLOSED,2,1},{SCHEMA_CALLABLE,SCHEMA_PURE,VM_SCHEMA_CLOSED,2,2},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,2,1},{SCHEMA_CALLABLE,SCHEMA_PURE,VM_SCHEMA_CLOSED,2,1},
        {SCHEMA_PARAMETER,0,4,0,0},{SCHEMA_PARAMETER,0,5,0,0},{SCHEMA_CALLABLE,SCHEMA_PURE,VM_SCHEMA_CLOSED,4,1},
        {SCHEMA_NOMINAL,1,VM_SCHEMA_CLOSED,2,1},{SCHEMA_NOMINAL,2,VM_SCHEMA_CLOSED,2,1},{SCHEMA_NOMINAL,3,VM_SCHEMA_CLOSED,2,1}};
    uint32_t arguments[]={VOID_COMPLETION,VOID_FN,VOID_T,VOID_COMPLETION,VOID_CALLBACK_PARAMETER},binders[]={0,1,1,1,1,1,1,0};
    VMSchemaRecord records[]={{SCHEMA_STANDALONE,"","","fixture.panack","Box",3,0,1, false},
        {SCHEMA_STANDALONE,"","","fixture.panack","Callback",4,1,1, false},{SCHEMA_TOOLCHAIN,"","","core.panack","Option",5,0,0, false},
        {SCHEMA_STANDALONE,"","","fixture.panack","Phantom",6,0,0, false}};
    VMSchemaField fields[]={{"value",VOID_FIELD_T},{"callback",VOID_CALLBACK_FIELD}};
    VMSchemaInput input={records,4,types,VOID_TYPE_COUNT,arguments,5,fields,2,binders,8};
    VMSchemaEnum group={2,0,2};VMSchemaVariant choices[]={{"None",0,0},{"Some",0,1}};uint32_t payload=VOID_OPTION_PARAMETER;
    VMSchemaVariants variants={&group,1,choices,2,&payload,1};
    uint32_t parameter=VOID_SINK_T;VMSchemaFunction contracts[4]={{0,0,0,0,VOID_COMPLETION,SCHEMA_PURE},{1,1,0,0,VOID_T,SCHEMA_PURE},{2,2,0,1,VOID_SINK_T,SCHEMA_PURE}};
    if(async){contracts[3]=contracts[2];contracts[3].function=3;contracts[2]=contracts[1];contracts[2].function=2;contracts[2].effect=SCHEMA_ASYNC;contracts[1]=contracts[0];contracts[1].function=1;contracts[0]=(VMSchemaFunction){0,7,0,0,VOID_COMPLETION,SCHEMA_ASYNC};}
    size_t function_count=async?4:3;VMSchemaFunctions functions={contracts,function_count,&parameter,1};f->budget=vm_schema_budget_create(limit);if(!f->budget)return false;VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&variants,&status);if(!f->program.schema_owner)return false;
    const uint32_t closed[]={VOID_COMPLETION,VOID_UNIT,VOID_BOOL,VOID_FN,VOID_FN_ARRAY};
    for(size_t i=0;i<sizeof(closed)/sizeof(*closed);i++)if(vm_schema_resolve(f->program.schema_owner,closed[i],VM_SCHEMA_CLOSED,NULL,0,&f->types[closed[i]])!=SCHEMA_OK)return false;
    f->parameter[0]="value";const char *names[]={"main","result","sink"},*async_names[]={"entry","main","result","sink"};
    for(size_t i=0;i<function_count;i++) {
        f->code[i][0]=(Instruction){.op=OP_CONST,.constant={.tag=5}};f->code[i][1]=(Instruction){.op=OP_RETURN};
        f->functions[i]=(Function){.name=(char *)(async?async_names[i]:names[i]),.pure=contracts[i].effect==SCHEMA_PURE,.is_async=contracts[i].effect==SCHEMA_ASYNC,.ins=f->code[i],.ins_count=2,.param_count=contracts[i].parameter_count,.params=contracts[i].parameter_count?f->parameter:NULL};
    }
    if(async){f->invocation_type=VOID_COMPLETION;f->code[0][0]=(Instruction){.op=OP_TYPED_AWAIT_CALL,.name="result",.count=1,.type_arguments=&f->invocation_type};}
    f->program.functions=f->functions;f->program.count=function_count;f->program.typed_version=10;const char *error=NULL;return verify(&f->program,&error);
}
static bool typed_void_fixture_init(TypedVoidFixture *f,size_t limit)
{
    return typed_void_fixture_init_mode(f,limit,false);
}
#endif

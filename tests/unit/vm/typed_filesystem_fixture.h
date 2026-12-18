#ifndef PANACKELTY_TYPED_FILESYSTEM_FIXTURE_H
#define PANACKELTY_TYPED_FILESYSTEM_FIXTURE_H
#include "typed_native.h"
#include "verify.h"
#include "root_read.h"
#include <string.h>

enum { FS_BOOL, FS_NAT, FS_STR, FS_BYTES, FS_UNIT, FS_PATH, FS_P0, FS_P1,
    FS_ERROR, FS_IDENTITY, FS_ROOT_READ, FS_KIND, FS_METADATA, FS_PATHS,
    FS_RESULT_BYTES, FS_RESULT_UNIT, FS_RESULT_BOOL, FS_RESULT_PATH, FS_RESULT_IDENTITY,
    FS_RESULT_ROOT_READ, FS_RESULT_METADATA, FS_RESULT_PATHS, FS_DURATION, FS_STRINGS, FS_OPTION_BYTES, FS_PROCESS, FS_RESULT_INPUT, FS_RESULT_PROCESS, FS_OPTION_P0, FS_TYPE_COUNT };
typedef struct {
    Program program; Function functions[2]; Instruction main[2], code[9]; char *parameters[7];
    uint32_t arguments[7]; VMSchemaBudget *budget; VMSchemaHandle *types[FS_TYPE_COUNT];
} TypedFilesystemFixture;
static void typed_filesystem_fixture_destroy(TypedFilesystemFixture *f)
{
    for (size_t i=0;i<FS_TYPE_COUNT;i++) vm_schema_handle_release(f->types[i]);
    vm_schema_owner_release(f->program.schema_owner); vm_schema_budget_release(f->budget);
}
static bool typed_filesystem_fixture_init(TypedFilesystemFixture *f,const char *operation,uint32_t result,size_t limit)
{
    memset(f,0,sizeof(*f));
    VMSchemaType types[] = {
        {SCHEMA_CORE,SCHEMA_BOOL,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_NAT,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_STR,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_BYTES,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_CORE,SCHEMA_UNIT,VM_SCHEMA_CLOSED,0,0},{SCHEMA_CORE,SCHEMA_PATH,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_PARAMETER,0,0,0,0},{SCHEMA_PARAMETER,1,0,0,0},
        {SCHEMA_NOMINAL,1,VM_SCHEMA_CLOSED,0,0},{SCHEMA_NOMINAL,2,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_NOMINAL,3,VM_SCHEMA_CLOSED,0,0},{SCHEMA_NOMINAL,4,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_NOMINAL,5,VM_SCHEMA_CLOSED,0,0},{SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,0,1},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,1,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,3,2},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,5,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,7,2},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,9,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,11,2},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,13,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,15,2},
        {SCHEMA_CORE,SCHEMA_DURATION,VM_SCHEMA_CLOSED,0,0},{SCHEMA_COLLECTION,SCHEMA_ARRAY,VM_SCHEMA_CLOSED,17,1},
        {SCHEMA_NOMINAL,6,VM_SCHEMA_CLOSED,18,1},{SCHEMA_NOMINAL,7,VM_SCHEMA_CLOSED,0,0},
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,19,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,21,2},
        {SCHEMA_PARAMETER,0,6,0,0}};
    uint32_t args[]={FS_PATH,FS_BYTES,FS_ERROR,FS_UNIT,FS_ERROR,FS_BOOL,FS_ERROR,FS_PATH,FS_ERROR,
        FS_IDENTITY,FS_ERROR,FS_ROOT_READ,FS_ERROR,FS_METADATA,FS_ERROR,FS_PATHS,FS_ERROR,
        FS_STR,FS_BYTES,FS_OPTION_BYTES,FS_ERROR,FS_PROCESS,FS_ERROR};
    uint32_t binders[]={2,0,0,0,0,0,1,0,0,0};
    VMSchemaRecord records[]={
        {SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0, false},
        {SCHEMA_TOOLCHAIN,"","","host.panack","HostError",1,0,3, false},
        {SCHEMA_TOOLCHAIN,"","","package_filesystem.panack","FilesystemRootIdentity",2,3,2, false},
        {SCHEMA_TOOLCHAIN,"","","package_filesystem.panack","FilesystemRootRead",3,5,2, false},
        {SCHEMA_TOOLCHAIN,"","","filesystem.panack","FileKind",4,0,0, false},
        {SCHEMA_TOOLCHAIN,"","","filesystem.panack","FileMetadata",5,7,2, false},
        {SCHEMA_TOOLCHAIN,"","","core.panack","Option",6,0,0, false},
        {SCHEMA_TOOLCHAIN,"","","process/legacy.panack","ProcessOutput",7,9,4, false}};
    VMSchemaField fields[]={{"operation",FS_STR},{"code",FS_STR},{"native_code",FS_NAT},
        {"device",FS_NAT},{"inode",FS_NAT},{"identity",FS_IDENTITY},{"contents",FS_BYTES},
        {"kind",FS_KIND},{"size",FS_NAT},{"exit_code",FS_NAT},{"signal",FS_NAT},{"stdout",FS_BYTES},{"stderr",FS_BYTES}};
    VMSchemaInput input={records,8,types,FS_TYPE_COUNT,args,23,fields,13,binders,10};
    VMSchemaEnum enums[]={{0,0,2},{4,2,4},{6,6,2}};
    VMSchemaVariant variants[]={{"Ok",0,1},{"Error",1,1},{"RegularFile",2,0},{"Directory",2,0},{"SymbolicLink",2,0},{"OtherFile",2,0},{"None",2,0},{"Some",2,1}};
    uint32_t payloads[]={FS_P0,FS_P1,FS_OPTION_P0}; VMSchemaVariants choices={enums,3,variants,8,payloads,3};
    bool async=strstr(operation,"_async")!=NULL;
        int op=typed_host_native(operation);size_t count=op>=34?7:op>=32?3:1;
    uint32_t parameters[]={FS_PATH,FS_STRINGS,FS_BYTES,FS_PATH,FS_STRINGS,FS_DURATION,FS_NAT};
    if(op==30||op==31)parameters[0]=FS_NAT;
    if(op==32||op==33){parameters[0]=FS_STR;parameters[1]=FS_BOOL;parameters[2]=FS_BOOL;}
    VMSchemaFunction contracts[]={{0,8,0,0,FS_BOOL,SCHEMA_PURE},{1,9,0,(uint32_t)count,result,async?SCHEMA_ASYNC:SCHEMA_IMPURE}};
    VMSchemaFunctions functions={contracts,2,parameters,count};
    f->budget=vm_schema_budget_create(limit); if(!f->budget)return false; VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&choices,&status);
    if(!f->program.schema_owner)return false;
    for(size_t i=0;i<FS_TYPE_COUNT;i++)if(i!=FS_P0&&i!=FS_P1&&i!=FS_OPTION_P0&&
        vm_schema_resolve(f->program.schema_owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&f->types[i])!=SCHEMA_OK)return false;
    f->main[0]=(Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=true}}; f->main[1]=(Instruction){.op=OP_RETURN};
    f->functions[0]=(Function){.name="main",.pure=true,.ins=f->main,.ins_count=2};
    static char *names[]={"a","b","c","d","e","f","g"};
    for(size_t i=0;i<count;i++){f->parameters[i]=names[i];f->arguments[i]=parameters[i];f->code[i]=(Instruction){.op=OP_LOAD,.name=names[i]};}
    f->code[count]=(Instruction){.op=OP_TYPED_HOST_CALL,.name=(char *)operation,.arity=(uint8_t)count,.count=count,.type_arguments=f->arguments,.target=result};
    f->code[count+1]=(Instruction){.op=OP_RETURN};
    f->functions[1]=(Function){.name="operation",.is_async=async,.param_count=(uint8_t)count,.params=f->parameters,.ins=f->code,.ins_count=count+2};
    f->program.functions=f->functions;f->program.count=2;f->program.typed_version=10;
    const char *error=NULL;return verify(&f->program,&error);
}
#endif

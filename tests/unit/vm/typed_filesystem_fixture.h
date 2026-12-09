#ifndef PANACKELTY_TYPED_FILESYSTEM_FIXTURE_H
#define PANACKELTY_TYPED_FILESYSTEM_FIXTURE_H
#include "typed_native.h"
#include "verify.h"
#include "root_read.h"
#include <string.h>

enum { FS_BOOL, FS_NAT, FS_STR, FS_BYTES, FS_UNIT, FS_PATH, FS_P0, FS_P1,
    FS_ERROR, FS_IDENTITY, FS_ROOT_READ, FS_KIND, FS_METADATA, FS_PATHS,
    FS_RESULT_BYTES, FS_RESULT_UNIT, FS_RESULT_BOOL, FS_RESULT_PATH, FS_RESULT_IDENTITY,
    FS_RESULT_ROOT_READ, FS_RESULT_METADATA, FS_RESULT_PATHS, FS_TYPE_COUNT };
typedef struct {
    Program program; Function functions[2]; Instruction main[2], code[3]; char *parameter;
    uint32_t argument; VMSchemaBudget *budget; VMSchemaHandle *types[FS_TYPE_COUNT];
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
        {SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,13,2},{SCHEMA_NOMINAL,0,VM_SCHEMA_CLOSED,15,2}};
    uint32_t args[]={FS_PATH,FS_BYTES,FS_ERROR,FS_UNIT,FS_ERROR,FS_BOOL,FS_ERROR,FS_PATH,FS_ERROR,
        FS_IDENTITY,FS_ERROR,FS_ROOT_READ,FS_ERROR,FS_METADATA,FS_ERROR,FS_PATHS,FS_ERROR};
    uint32_t binders[]={2,0,0,0,0,0,0,0};
    VMSchemaRecord records[]={
        {SCHEMA_TOOLCHAIN,"","","core.panack","Result",0,0,0},
        {SCHEMA_TOOLCHAIN,"","","host.panack","HostError",1,0,3},
        {SCHEMA_TOOLCHAIN,"","","package_filesystem.panack","FilesystemRootIdentity",2,3,2},
        {SCHEMA_TOOLCHAIN,"","","package_filesystem.panack","FilesystemRootRead",3,5,2},
        {SCHEMA_TOOLCHAIN,"","","filesystem.panack","FileKind",4,0,0},
        {SCHEMA_TOOLCHAIN,"","","filesystem.panack","FileMetadata",5,7,2}};
    VMSchemaField fields[]={{"operation",FS_STR},{"code",FS_STR},{"native_code",FS_NAT},
        {"device",FS_NAT},{"inode",FS_NAT},{"identity",FS_IDENTITY},{"contents",FS_BYTES},
        {"kind",FS_KIND},{"size",FS_NAT}};
    VMSchemaInput input={records,6,types,FS_TYPE_COUNT,args,17,fields,9,binders,8};
    VMSchemaEnum enums[]={{0,0,2},{4,2,4}};
    VMSchemaVariant variants[]={{"Ok",0,1},{"Error",1,1},{"RegularFile",2,0},{"Directory",2,0},{"SymbolicLink",2,0},{"OtherFile",2,0}};
    uint32_t payloads[]={FS_P0,FS_P1}; VMSchemaVariants choices={enums,2,variants,6,payloads,2};
    bool async=strstr(operation,"_async")!=NULL;
    VMSchemaFunction contracts[]={{0,6,0,0,FS_BOOL,SCHEMA_PURE},{1,7,0,1,result,async?SCHEMA_ASYNC:SCHEMA_IMPURE}};
    uint32_t parameter=FS_PATH; VMSchemaFunctions functions={contracts,2,&parameter,1};
    f->budget=vm_schema_budget_create(limit); if(!f->budget)return false; VMSchemaStatus status;
    f->program.schema_owner=vm_schema_owner_create_full(f->budget,&input,&functions,&choices,&status);
    if(!f->program.schema_owner)return false;
    for(size_t i=0;i<FS_TYPE_COUNT;i++)if(i!=FS_P0&&i!=FS_P1&&
        vm_schema_resolve(f->program.schema_owner,(uint32_t)i,VM_SCHEMA_CLOSED,NULL,0,&f->types[i])!=SCHEMA_OK)return false;
    f->main[0]=(Instruction){.op=OP_CONST,.constant={.tag=2,.boolean=true}}; f->main[1]=(Instruction){.op=OP_RETURN};
    f->functions[0]=(Function){.name="main",.pure=true,.ins=f->main,.ins_count=2};
    f->parameter="path";f->argument=FS_PATH;
    f->code[0]=(Instruction){.op=OP_LOAD,.name="path"};
    f->code[1]=(Instruction){.op=OP_TYPED_HOST_CALL,.name=(char *)operation,.arity=1,.count=1,.type_arguments=&f->argument,.target=result};
    f->code[2]=(Instruction){.op=OP_RETURN};
    f->functions[1]=(Function){.name="operation",.is_async=async,.param_count=1,.params=&f->parameter,.ins=f->code,.ins_count=3};
    f->program.functions=f->functions;f->program.count=2;f->program.typed_version=10;
    const char *error=NULL;return verify(&f->program,&error);
}
#endif

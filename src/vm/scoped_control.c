#include "scoped_control.h"
#include <string.h>
int typed_scoped_native(const char *name)
{
    static const char *const names[]={"scoped_run_async","scoped_spawn","scoped_join_async","scoped_cancel","scoped_stop","scoped_channel","scoped_send_async","scoped_receive_async","scoped_close","scoped_release"};
    if(name) for(size_t i=0;i<10;i++) if(!strcmp(name,names[i])) return (int)i;
    return -1;
}
bool typed_scoped_async(int op) { return op==SCOPED_RUN || op==SCOPED_JOIN || op==SCOPED_SEND || op==SCOPED_RECEIVE; }
void vm_scoped_request_clear(VMScopedRequest *r)
{
    for(size_t i=0;i<4;i++) { release(r->arguments[i]); vm_schema_handle_release(r->types[i]); }
    vm_schema_handle_release(r->result); *r=(VMScopedRequest){0};
}

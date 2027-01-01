#ifndef PANACKELTY_SCOPED_CONTROL_H
#define PANACKELTY_SCOPED_CONTROL_H
#include "vm.h"
/* One retained request per execution. Only an owning adapter completes it,
 * between VM dispatches; completion never executes source code inline. */
typedef enum { SCOPED_RUN, SCOPED_SPAWN, SCOPED_JOIN, SCOPED_CANCEL, SCOPED_STOP, SCOPED_CHANNEL, SCOPED_SEND, SCOPED_RECEIVE, SCOPED_CLOSE, SCOPED_RELEASE } VMScopedOperation;
typedef struct {
    VMScopedOperation operation;
    size_t count;
    Value *arguments[4];
    VMSchemaHandle *types[4], *result;
} VMScopedRequest;
int typed_scoped_native(const char *);
bool typed_scoped_async(int);
bool typed_scoped_schema(const VMSchemaOwner *, int, const uint32_t *, size_t, uint32_t);
bool typed_scoped_contract(int, VMSchemaHandle *const *, size_t, VMSchemaHandle *);
void vm_scoped_request_clear(VMScopedRequest *);
const VMScopedRequest *vm_execution_scoped_request(const VMExecution *);
bool vm_execution_complete_scoped(VMExecution *, Value *, const char *);
#endif

#ifndef PANACKELTY_PROCESS_ASYNC_H
#define PANACKELTY_PROCESS_ASYNC_H
#include "vm.h"
typedef struct VMProcess VMProcess;
/* Internal producer ledger. Each admitted process retains this ledger until
 * its worker, result and process-group cleanup have relinquished ownership.
 * Polling one ledger never waits for or cancels another owner's processes.
 * Release the caller's reference once; pending producers keep it alive. */
typedef struct VMProcessOwner VMProcessOwner;
VMProcessOwner *process_owner_create(void);
size_t process_owner_active(const VMProcessOwner *);
void process_owner_release(VMProcessOwner *);
VMProcess *process_async_start_owned(VM *,Value **,bool,VMProcessOwner *);
VMProcess *process_async_start(VM *vm, Value **arguments, bool isolated);
bool process_async_poll(VMProcess *process);
void process_async_wait(VMProcess *process);
Value *process_async_result(VMProcess *process);
const char *process_async_error(VMProcess *process);
void process_async_destroy(VMProcess *process);
size_t process_async_active_count(void);
void process_async_drain(void);
#endif

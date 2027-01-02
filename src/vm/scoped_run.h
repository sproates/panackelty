#ifndef PANACKELTY_SCOPED_RUN_H
#define PANACKELTY_SCOPED_RUN_H
#include "scoped_control.h"
#include "worker_scope.h"
typedef struct VMScopedRun VMScopedRun;
VMScopedRun *vm_scoped_run_create(VM *, const VMScopedRequest *, const char **);
VMScopedRun *vm_scoped_run_child(VMWorkerScope *,VMScopedTask,const VMScopedRequest *,const char **);
bool vm_scoped_run_ready(const VMScopedRun *);
bool vm_scoped_run_idle(const VMScopedRun *);
bool vm_scoped_run_poll(VMScopedRun *);
Value *vm_scoped_run_result(VMScopedRun *, const char **);
void vm_scoped_run_destroy(VMScopedRun *);
#ifdef PANACK_TEST_INJECT
struct VMWorkerScope *vm_scoped_run_test_owner(VMScopedRun *);
#endif
#endif

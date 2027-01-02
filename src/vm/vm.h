#ifndef PANACKELTY_VM_H
#define PANACKELTY_VM_H

#include "program.h"
#include "fault.h"
#include "coverage.h"
#include "coverage_session.h"
#include "value.h"
#include "schema.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/* Invocation context borrows its program, arguments, and environment snapshot.
 * error points to a static diagnostic; callees never allocate an error string.
 */

typedef struct VMExecution VMExecution;

enum { VM_FAILURE_FRAMES = 32 };
typedef struct {
    size_t function, instruction;
} VMFailureFrame;
/* Optional caller-owned storage. No source text, values or borrowed pointers.
 * Frames are innermost first. If origin_available is false, any recorded frames
 * are callers only, not the failing instruction. nested_depth > 0 identifies a
 * different artifact,
 * whose coordinates MUST NOT be resolved against the enclosing Program.
 * A fresh invocation resets storage; busy/rejected re-entry leaves it intact.
 * Storage must outlive the execution and must not be shared across active VMs. */
typedef struct {
    VMFailureFrame frames[VM_FAILURE_FRAMES];
    size_t count, nested_depth;
    bool captured, truncated, origin_available;
} VMFailure;

typedef struct VM {
    Program *program;
    int argc;
    char **argv;
    size_t env_count;
    char **environment;
    const char *error;
    VMFaultKind fault_kind;
    VMFailure *failure;
    VMExecution *execution;
    struct VMFilesystemStages *filesystem_stages;
    struct VMGzipStreams *gzip_streams;
    struct VMHttpStreams *http_streams;
    struct VMDigests *digests;
    /* Numeric compatibility handles never index an opaque typed table. */
    struct VMFilesystemStages *numeric_stages;
    struct VMGzipStreams *numeric_gzip;
    struct VMDigests *numeric_digests;
    struct VMCrawlPacing *crawl_pacing; /* Borrowed from the enclosing crawl run. */
    struct VMCrawlRegistry *crawl_registries;
    bool crawl_registries_borrowed;
    struct VMCrawlRegistry *crawl_active_registry;
    struct VM *resource_parent; /* Synchronous nested execution only. */
    struct VMHttpRuntime *http_runtime; /* Borrowed from the root invocation. */
    VMCoverageRun *coverage_run; /* Optional registered execution; owned by caller. */
    VMCoverage *coverage; /* Optional, borrowed, single-execution collector. */
} VM;

void vm_numeric_resources_destroy(VM *vm);

/* Borrowed callable descriptor. A host retaining it must retain closure too;
 * the verified program continues to own function. Legacy named calls have no
 * closure. Typed values require a same-owner callable stamp; captured values
 * also retain the instantiated body contract and generic environment. */
typedef struct { Function *function; Value *closure; } VMCallable;
bool vm_callable_valid(const VM *vm, VMCallable callable, size_t arity);
VMCallable vm_resolve_callable(const VM *vm, Value *value, size_t arity);

/* Experimental internal API, not a stable embedder ABI. All calls stay on one
 * thread. VM/program/snapshots/context must outlive the execution. Functions
 * belong to a verified program; argument arrays match their parameter count.
 */
typedef enum { VM_YIELDED, VM_COMPLETED, VM_TRAPPED, VM_EXITED, VM_BUSY, VM_WAITING } VMExecutionStatus;

/* Trusted immediate host adapter for existing effectful services only. Borrow
 * arguments, return an owned result or NULL with a static error. Must not block,
 * destroy the active VM or invoke builtin_call to bypass the embedded profile.
 * No pending I/O is supported. process_exit/nested bytecode are intercepted.
 */
typedef Value *(*VMHostCall)(void *context, const char *name, Value **arguments,
                           size_t arity, const char **error);

/* Create retains arguments. NULL + error on failure; a busy VM is unchanged.
 * error is a required out-parameter. One execution per VM until destroyed.
 */
VMExecution *vm_execution_create(VM *vm, Function *fn, Value **arguments,
                                VMHostCall host_call, void *context, const char **error);
/* Zero budget does no work. Terminal outcomes are sticky. Re-entry returns
 * VM_BUSY without changing the active execution. Budget is not wall-clock time.
 */
VMExecutionStatus vm_execution_advance(VMExecution *execution, size_t budget);
/* Fixed fake pending print service for lifecycle experiments only. The callback
 * borrows the printed value and must retain it if needed while waiting. True
 * registers a wait; false supplies a static error. No synchronous CLI change.
 */
typedef bool (*VMServiceWait)(void *context, Value *value, const char **error);

/* Internal worker operations, separate from legacy fake reads/Void waits.
 * Callback borrows both values; native owner identity is never supplied by source. */
typedef enum { VM_WORKER_NONE, VM_WORKER_SEND, VM_WORKER_RECEIVE } VMWorkerOperation;

typedef bool (*VMWorkerWait)(void *, VMWorkerOperation, Value *, Value *, const char **);
bool vm_execution_unsupported_service(const VMExecution *);
bool vm_execution_enable_worker(VMExecution *, VMWorkerWait, void *);
bool vm_execution_complete_worker(VMExecution *, VMWorkerOperation, Value *);
/* Closed generic environment for native synchronous typed worker entry. Borrowed
 * handles are retained by the checked frame; async/source completion is separate. */
VMExecution *vm_execution_create_typed_pending(VM *, Function *, Value **,
    VMSchemaHandle *const *, size_t, VMServiceWait, void *, const char **);
/* Named async entry retaining the same closed generic environment. */
VMExecution *vm_execution_create_typed_async(VM *, Function *, Value **,
    VMSchemaHandle *const *, size_t, VMServiceWait, void *, const char **);
VMExecution *vm_execution_create_pending(VM *vm, Function *fn, Value **arguments, VMServiceWait wait,
                                         void *context, const char **error);
/* Deliver a Void acknowledgement or static failure on the owning thread, outside
 * advance. Returns false for re-entry/non-waiting state; never resumes inline.
 * Allocation failure becomes a sticky trap. */
bool vm_execution_complete_print(VMExecution *execution, const char *error);
/* Fixed typed fake read. Its callback borrows a Bool input; completion borrows
 * Result[Bytes,Str] and retains it on successful delivery. Wrong schemas trap.
 * Print acknowledgement and read completion APIs cannot complete each other. */
VMExecution *vm_execution_create_async(VM *vm, Function *fn, Value **arguments,
                                       VMServiceWait wait, void *context, const char **error);
VMExecution *vm_execution_create_callable_async(VM *vm, VMCallable callable, Value **arguments,
    size_t arity, VMServiceWait wait, void *context, const char **error);
/* Grant the incremental socket-read service only to a server-owned child. */
bool vm_execution_enable_server_reads(VMExecution *execution);
bool vm_execution_complete_read(VMExecution *execution, Value *result);
/* Native TCP is opt-in for embedded executions. Poll runs bounded socket work
 * on the owner thread, never bytecode. Zero wait interleaves independent VMs.
 * Destroying an execution cancels and closes its pending connection. External
 * read/print completions cannot complete a TCP wait. */
bool vm_execution_enable_tcp(VMExecution *execution);
/* Filesystem permission is independent of network/listener permissions.
 * Poll is nonblocking. Destroy discards completion without joining a host read. */
bool vm_execution_enable_filesystem(VMExecution *execution);
/* Console output and invocation snapshot, independently granted by embedders. */
bool vm_execution_enable_process(VMExecution *execution);
struct VMProcessOwner;
/* Internal scoped admission: the ledger slot outlives this execution. First use
 * creates a ledger; its task and producers retain independent references. */
bool vm_execution_enable_owned_process(VMExecution *, struct VMProcessOwner **);
bool vm_execution_process_grant(const VMExecution *);
bool vm_execution_host_wait(const VMExecution *);
struct VMIOOwner;
enum { VM_IO_FILESYSTEM=1, VM_IO_OUTPUT=2, VM_IO_INPUT=4 };
unsigned vm_execution_io_grants(const VMExecution *);
bool vm_execution_enable_owned_io(VMExecution *,struct VMIOOwner **,unsigned);
bool vm_execution_enable_console(VMExecution *execution);
/* Reading process stdin requires its own explicit embedding permission. */
bool vm_execution_enable_console_input(VMExecution *execution);
bool vm_execution_poll_console_input(VMExecution *execution);
bool vm_execution_poll_console(VMExecution *execution);
bool vm_execution_poll_filesystem(VMExecution *execution);
bool vm_execution_poll_tcp(VMExecution *execution, unsigned max_wait_ms);
bool vm_execution_poll_http(VMExecution *execution, unsigned max_wait_ms);
bool vm_execution_poll_network(VMExecution *execution, unsigned max_wait_ms);
/* Listening is a separate opt-in. Pump dispatches at most budget child steps;
 * stop closes admission then drains. Destroy cancels synchronously. */
/* Explicit non-inherited grant for source crawl invocation. */
bool vm_execution_enable_crawl(VMExecution *execution);
bool vm_execution_enable_server(VMExecution *execution);
bool vm_execution_pump_server(VMExecution *execution, size_t budget, unsigned max_wait_ms);
bool vm_execution_stop_server(VMExecution *execution);
bool vm_fake_read_result_valid(const Value *result);
Value *vm_fake_read_result(bool fail);
/* Borrowed result, valid until destroy; NULL unless completed. */
Value *vm_execution_result(const VMExecution *execution);
/* Valid only after VM_EXITED. */
size_t vm_execution_exit_status(const VMExecution *execution);
/* Release frames/results, including a suspended invocation. Refuses re-entry.
 * On success the pointer is invalid; the VM may then be used again.
 */
bool vm_execution_destroy(VMExecution *execution);

Value *execute(VM *vm, Function *fn, Value **arguments);

#endif

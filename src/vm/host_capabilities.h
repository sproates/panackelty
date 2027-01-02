#ifndef PANACKELTY_HOST_CAPABILITIES_H
#define PANACKELTY_HOST_CAPABILITIES_H

#include "vm.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdatomic.h>

/* Typed POSIX services. Each call owns its descriptors and child-process cleanup. */

Value *host_process_run_cancelable(VM *vm, Value **arguments, bool isolated,
                                   const atomic_bool *cancelled, const char *coverage_ticket);
void host_temporary_discard(const char *operation, const Value *result);
Value *host_capability_call(VM *vm, const char *name, Value **a);

/* A pending timer owns only a monotonic deadline. Poll never blocks. */
bool host_sleep_start(VM *vm, Value *duration, uint64_t *deadline, Value **result);
bool host_sleep_poll(uint64_t deadline, Value **result);
void host_sleep_wait(uint64_t deadline);

#ifndef __wasi__
/* Snapshot before polling host operations, then wait only if still idle.
 * The shared epoch prevents a completion between poll and wait being lost.
 * Notifications carry no result or ownership; callers must poll again. */
uint64_t host_completion_epoch(void);
void host_completion_notify(void);
bool host_completion_wait(uint64_t observed, unsigned max_wait_ms);
#endif

#endif

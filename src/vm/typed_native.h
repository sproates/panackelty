#ifndef PANACKELTY_TYPED_NATIVE_H
#define PANACKELTY_TYPED_NATIVE_H
#include "schema.h"

/* Closed set of synchronous core helpers whose fresh native result may be
 * reconstructed with canonical toolchain identities. No source-value adoption. */
enum { TYPED_NATIVE_RESULT_COUNT = 6 };
int typed_native_result_id(const char *name);
bool typed_native_result_schema(const VMSchemaOwner *owner, int operation, uint32_t expression);
bool typed_native_find_result(const VMSchemaOwner *owner, int operation, uint32_t *expression);
VMSchemaStatus typed_native_result(VMSchemaOwner *owner, int operation, uint32_t expression,
                                  const Value *native, Value **out);
/* Native worker completion wrappers require canonical Result contracts.
 * Live endpoint authority is checked separately by the owning service. */
/* Canonical intrinsic Result[R,E], with no restriction on either payload. */
bool typed_result_contract(VMSchemaHandle *);
bool typed_worker_native(const char *name);
bool typed_state_creator(const char *name);
bool typed_state_access(const char *name);
bool typed_worker_result_schema(const VMSchemaOwner *owner, uint32_t expression, bool send);
bool typed_worker_result_contract(VMSchemaHandle *result, VMSchemaHandle *endpoint, bool send);
VMSchemaStatus typed_worker_result(VMSchemaHandle *result, const Value *native, Value **out);
/* TCP bridges adopt only fresh native wrappers. Their source operands are
 * checked separately against these exact, closed contracts before any I/O. */
int typed_tcp_native(const char *name);
const char *typed_tcp_backend(const char *name);
bool typed_tcp_schema(const VMSchemaOwner *, int operation, const uint32_t *arguments,
                      size_t count, uint32_t result);
bool typed_tcp_contract(int operation, VMSchemaHandle *const *arguments, size_t count,
                        VMSchemaHandle *result);
bool typed_tcp_callback(VMSchemaHandle *callable, bool ready, bool bytes);
VMSchemaStatus typed_tcp_result(VMSchemaHandle *result, const Value *native, Value **out);
struct VM;
int typed_http_native(const char *name);
const char *typed_http_backend(const char *name);
bool typed_http_stream_result_type(VMSchemaHandle *type, bool modern);
bool typed_http_schema(const VMSchemaOwner *, int, const uint32_t *, size_t, uint32_t);
bool typed_http_contract(int, VMSchemaHandle *const *, size_t, VMSchemaHandle *);
bool typed_http_listener(VMSchemaHandle *state, VMSchemaHandle *worker, bool contextual);
bool typed_http_owner(const struct VM *vm, const Value *value);
bool typed_http_selection(const Value *value);
VMSchemaStatus typed_http_result(int operation, VMSchemaHandle *, const Value *, Value **);
bool typed_host_filesystem(int);
bool typed_host_numeric(int);
int typed_host_native(const char *name);
bool typed_host_schema(const VMSchemaOwner *, int, const uint32_t *, size_t, uint32_t);
bool typed_host_contract(int, VMSchemaHandle *const *, size_t, VMSchemaHandle *);
VMSchemaStatus typed_host_result(VMSchemaHandle *, const Value *, Value **);
bool typed_host_resource_result_type(VMSchemaHandle *, VMSchemaHost);
bool typed_crawl_result_schema(const VMSchemaOwner *, uint32_t);
bool typed_crawl_result_contract(VMSchemaHandle *);
bool typed_crawl_arguments(Value **, VMSchemaHandle *);
bool typed_crawl_batch_result_schema(const VMSchemaOwner *, uint32_t);
bool typed_crawl_batch_result_contract(VMSchemaHandle *);
bool typed_crawl_batch_arguments(Value **, VMSchemaHandle *);
bool typed_crawl_schedule_result_schema(const VMSchemaOwner *, uint32_t);
bool typed_crawl_schedule_arguments(Value **, VMSchemaHandle *);
int typed_crawl_registry_operation(const char *);
bool typed_crawl_registry_result_schema(const VMSchemaOwner *, uint32_t, int);
bool typed_crawl_registry_arguments(Value **, VMSchemaHandle *, int);
#endif

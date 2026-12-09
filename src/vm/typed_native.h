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
bool typed_worker_native(const char *name);
bool typed_state_creator(const char *name);
bool typed_state_access(const char *name);
bool typed_worker_result_schema(const VMSchemaOwner *owner, uint32_t expression, bool send);
bool typed_worker_result_contract(VMSchemaHandle *result, VMSchemaHandle *endpoint, bool send);
VMSchemaStatus typed_worker_result(VMSchemaHandle *result, const Value *native, Value **out);
#endif
